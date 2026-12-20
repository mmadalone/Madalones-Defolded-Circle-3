// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// Copyright (c) 2026 madalone. touchDetected signal (idle timer, phantom-wake suppressor); dropPendingKeys();
// setPassThroughKeys() ("Buttons pass through").
// SPDX-License-Identifier: GPL-3.0-or-later

#include "inputController.h"

#include <QQmlContext>

#include "../logging.h"

namespace uc {
namespace ui {

// auto-repeat of a held device key as set by the firmware: first repeat after the delay, then every period
static constexpr int SIMULATOR_REPEAT_DELAY_MS = 600;
static constexpr int SIMULATOR_REPEAT_PERIOD_MS = 150;

static bool isActuallyVisible(QQuickItem* it) {
    if (!it) return false;
    if (!it->window()) return false;
    if (!it->isVisible()) return false;
    if (!it->isEnabled()) return false;

    for (QQuickItem* p = it->parentItem(); p; p = p->parentItem()) {
        if (!p->isVisible()) return false;
        if (!p->isEnabled()) return false;
    }
    return true;
}

// The QML file an input owner comes from, for the log: the owner's own, or for an item created in C++ (the content item
// of a popup) the one of its first child declared in QML.
static QString qmlSourceOf(QObject* owner) {
    if (!owner) return QString();

    if (const QQmlContext* context = qmlContext(owner)) {
        return context->baseUrl().toString();
    }

    if (auto* item = qobject_cast<QQuickItem*>(owner)) {
        for (QQuickItem* child : item->childItems()) {
            if (const QQmlContext* context = qmlContext(child)) {
                return context->baseUrl().toString();
            }
        }
    }

    return QString();
}

InputController* InputController::s_instance = nullptr;

InputController::InputController(hw::HardwareModel::Enum model) : m_model(model) {
    Q_ASSERT(s_instance == nullptr);
    s_instance = this;

    m_source = nullptr;
    m_globalPowerHoldTimer.setInterval(3000);
    m_globalPowerHoldTimer.setSingleShot(true);
    connect(&m_globalPowerHoldTimer, &QTimer::timeout, this, [this]() {
        if (!m_globalPowerPressed || m_globalPowerLongPressTriggered) {
            return;
        }

        m_globalPowerLongPressTriggered = true;
        emit globalPowerLongPressed();
    });

    m_simulatorRepeatTimer.setSingleShot(true);
    connect(&m_simulatorRepeatTimer, &QTimer::timeout, this, [this]() {
        // restart first: a handler of the press may release the key and stop the timer
        m_simulatorRepeatTimer.start(SIMULATOR_REPEAT_PERIOD_MS);
        sendKeyEvent(QEvent::Type::KeyPress, m_simulatorKey, true);
    });
}

InputController::~InputController() {
    s_instance = nullptr;

    if (m_source != nullptr) {
        m_source->removeEventFilter(this);
    }
}

void InputController::setSource(QObject* source) {
    if (m_source == source) {
        return;
    }

    if (m_source != nullptr) {
        m_source->removeEventFilter(this);
    }

    m_source = source;

    if (m_source != nullptr) {
        m_source->installEventFilter(this);
    }

    qCDebug(lcInput()) << "Installed event filter for" << m_source;
}

void InputController::emitKey(Qt::Key key, bool release) {
    sendKeyEvent(release ? QEvent::Type::KeyRelease : QEvent::Type::KeyPress, key, false);
}

// Sends the events of a held device key: one press, auto-repeat presses without releases in between, and one plain
// release in releaseSimulatorKey().
void InputController::pressSimulatorKey(Qt::Key key) {
    // one mouse holds one area at a time, but a key that is still held is released first
    if (m_simulatorKey != Qt::Key_unknown && m_simulatorKey != key) {
        releaseSimulatorKey(m_simulatorKey);
    }

    // the key is held before the press is sent: a handler of the press may release it again
    m_simulatorKey = key;
    m_simulatorRepeatTimer.start(SIMULATOR_REPEAT_DELAY_MS);
    sendKeyEvent(QEvent::Type::KeyPress, key, false);
}

void InputController::releaseSimulatorKey(Qt::Key key) {
    if (m_simulatorKey == Qt::Key_unknown || key != m_simulatorKey) {
        return;
    }

    m_simulatorRepeatTimer.stop();
    m_simulatorKey = Qt::Key_unknown;
    sendKeyEvent(QEvent::Type::KeyRelease, key, false);
}

void InputController::sendKeyEvent(QEvent::Type type, Qt::Key key, bool autoRepeat) {
    QKeyEvent keyEvent = QKeyEvent(type, key, Qt::NoModifier, QKeySequence(key).toString(), autoRepeat);
    QCoreApplication::sendEvent(m_source, &keyEvent);
}

void InputController::blockInput(bool value) {
    m_blockInput = value;

    if (m_blockInput) {
        m_globalPowerHoldTimer.stop();
        m_globalPowerPressed = false;
        m_globalPowerLongPressTriggered = false;
        emit touchInputBlocked();
    }
}

void InputController::setBaseOwner(QObject* obj) {
    bool changed = false;
    {
        QMutexLocker lock(&m_mutex);

        auto* item = qobject_cast<QQuickItem*>(obj);
        if (!item) return;

        m_baseOwner = obj;
        changed = updateActive();
    }
    notifyActiveChanged(changed);
}

void InputController::takeControl(QObject* obj) {
    bool changed = false;
    {
        QMutexLocker lock(&m_mutex);

        if (!obj) return;

        // ensure it's a QQuickItem (or at least something that can be used as a scope)
        auto* item = qobject_cast<QQuickItem*>(obj);
        if (!item) return;

        // remove if already in stack, then push to top
        for (int i = m_stack.size() - 1; i >= 0; --i) {
            if (m_stack[i] == obj) {
                m_stack.removeAt(i);
                break;
                // Invariant: each object appears at most once in the stack
            }
        }
        m_stack.push_back(obj);

        // auto-clean when destroyed.
        // Qt::UniqueConnection only works when connecting to a member function: with a lambda every
        // takeControl() call for the same object would add yet another connection, and scopes like the
        // main container are never destroyed, so those connections piled up for the whole runtime.
        connect(obj, &QObject::destroyed, this, &InputController::onOwnerDestroyed, Qt::UniqueConnection);

        changed = updateActive();
    }
    notifyActiveChanged(changed);
}

void InputController::onOwnerDestroyed(QObject* owner) {
    bool changed = false;
    {
        QMutexLocker lock(&m_mutex);

        for (int i = m_stack.size() - 1; i >= 0; --i) {
            if (m_stack[i].data() == owner) {
                m_stack.removeAt(i);
            }
        }

        changed = updateActive();
    }
    notifyActiveChanged(changed);
}

void InputController::releaseControl(QObject* obj) {
    bool changed = false;
    {
        QMutexLocker lock(&m_mutex);

        if (obj) {
            // remove that specific scope (e.g. notification closing)
            for (int i = m_stack.size() - 1; i >= 0; --i) {
                if (m_stack[i] == obj) {
                    m_stack.removeAt(i);
                    break;
                }
            }
        } else {
            // "release myself": pop top
            if (!m_stack.isEmpty()) m_stack.removeLast();
        }

        changed = updateActive();
    }
    notifyActiveChanged(changed);
}

// madalone (v1.6.5): see the header. m_keyOwner is used on the UI thread only and without m_mutex, as in eventFilter().
// The mark of a key goes away the way every entry does: emitKeyRelease() takes it, a new press overwrites it.
void InputController::dropPendingKeys(QObject* owner) {
    if (!owner || owner == this) {
        return;
    }

    QStringList dropped;
    for (auto it = m_keyOwner.begin(); it != m_keyOwner.end(); ++it) {
        if (it.value().data() == owner) {
            it.value() = this;
            dropped.append(m_keyCodeMapping.value(it.key()));
        }
    }

    if (!dropped.isEmpty()) {
        dropped.sort();
        qCInfo(lcInput()).nospace() << "Key(s) still down when their owner closed: "
                                    << qUtf8Printable(dropped.join(", "))
                                    << "; the rest of each press is ignored (owner " << owner << ")";
    }
}

// madalone (v1.7.0): see the header. Used on the UI thread only, like dropPendingKeys().
void InputController::setPassThroughKeys(QObject* scope, const QStringList& keys, const QVariantList& targets) {
    if (keys.isEmpty() || !scope) {
        // only that scope's registration: a late call of an old screensaver leaves a newer one's
        if (!scope || scope == m_passScope.data()) {
            m_passScope.clear();
            m_passKeys.clear();
            m_passTargets.clear();
        }
        return;
    }

    m_passScope = scope;
    m_passKeys.clear();
    QStringList names;
    for (auto it = m_keyCodeMapping.cbegin(); it != m_keyCodeMapping.cend(); ++it) {
        if (keys.contains(it.value())) {
            m_passKeys.insert(it.key());
            names.append(it.value());
        }
    }
    m_passTargets.clear();
    for (const QVariant& target : targets) {
        if (auto* item = qobject_cast<QQuickItem*>(target.value<QObject*>())) {
            m_passTargets.append(item);
        }
    }

    // the screensaver registers at every opening: logged when the list changes
    names.sort();
    if (names != m_passKeysLogged) {
        m_passKeysLogged = names;
        qCInfo(lcInput()).nospace() << "Keys that pass through the screensaver: " << qUtf8Printable(names.join(", "));
    }
}

// madalone (v1.7.0): one of setPassThroughKeys()'s targets itself, the screens: an item nested in one (a menu that
// took the input, the help tips) is not
bool InputController::isPassTarget(QObject* owner) const {
    for (const QPointer<QQuickItem>& target : m_passTargets) {
        if (owner && target.data() == owner) {
            return true;
        }
    }
    return false;
}

// madalone (v1.7.0): see setPassThroughKeys() in the header. For a press that is not an auto-repeat, before its owner
// is chosen: hands the press past the registered scope when the item behind it is a screen.
void InputController::passKeyThrough(int key, const QString& mappedKey) {
    QPointer<QObject> scope = m_passScope;
    if (scope.isNull() || m_activeItem.data() != scope.data() || !m_passKeys.contains(key)) {
        return;
    }

    bool changed = false;
    bool passed = false;
    {
        QMutexLocker lock(&m_mutex);

        const int index = m_stack.lastIndexOf(scope);
        if (index < 0) {
            return;
        }
        m_stack.removeAt(index);
        changed = updateActive();

        // upstream's rule (updateActive()) picked the item that has the input without the scope. The press goes there
        // only if it is a screen; otherwise the scope goes back on top and keeps the press, as with the switch off.
        passed = !m_activeItem.isNull() && m_activeItem.data() != scope.data() && isPassTarget(m_activeItem.data());
        if (!passed) {
            m_stack.append(scope);
            updateActive();
            changed = m_activeItem.data() != scope.data();  // false unless the scope can't hold the input any more
        }
    }

    // after the lock: a handler of activeItemChanged or keyPassedThrough may well call takeControl() or
    // releaseControl() (see updateActive())
    notifyActiveChanged(changed);
    // not passed: the item behind is no screen, a handler of activeItemChanged gave the input back to the scope, or the
    // scope is gone
    if (!passed || scope.isNull() || m_activeItem.isNull() || m_activeItem.data() == scope.data()) {
        return;
    }
    qCInfo(lcInput()) << "Key" << mappedKey << "passed through" << scope.data() << "to" << m_activeItem.data();
    emit keyPassedThrough(scope.data(), mappedKey);
}

QObject* InputController::qmlInstance(QQmlEngine* engine, QJSEngine* scriptEngine) {
    Q_UNUSED(scriptEngine);

    QObject* obj = s_instance;
    engine->setObjectOwnership(obj, QQmlEngine::CppOwnership);
    return obj;
}

void InputController::onPowerModeChanged(core::PowerEnums::PowerMode powerMode) {
    if (m_model == hw::HardwareModel::DEV) {
        return;
    }

    switch (powerMode) {
        case core::PowerEnums::PowerMode::NORMAL:
            m_blockTouchInput = false;
            break;
        case core::PowerEnums::PowerMode::LOW_POWER:
            m_blockTouchInput = true;
            break;
        default:
            break;
    }

    // low power discards touch input, and a suspend can come without it: a touch that is still held never ends
    if (powerMode == core::PowerEnums::PowerMode::LOW_POWER || powerMode == core::PowerEnums::PowerMode::SUSPEND) {
        emit touchInputBlocked();
    }
}

bool InputController::eventFilter(QObject* obj, QEvent* event) {
    QKeyEvent* keyEvent;

    if (m_blockInput) {
        switch (event->type()) {
            case QEvent::KeyPress:
            case QEvent::KeyRelease:
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::TouchBegin:
            case QEvent::TouchUpdate:
            case QEvent::TouchEnd:
            case QEvent::TouchCancel:
                event->accept();
                return true;
            default:
                break;
        }
    }

    // desktop simulator: Escape of the computer keyboard is the BACK button on both input paths
    if (m_model == hw::HardwareModel::DEV &&
        (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress ||
         event->type() == QEvent::KeyRelease) &&
        static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
        if (event->type() != QEvent::ShortcutOverride) {
            sendKeyEvent(event->type(), Qt::Key_Exit, static_cast<QKeyEvent*>(event)->isAutoRepeat());
        }
        // an accepted ShortcutOverride keeps the Escape shortcut of a popup from firing
        event->accept();
        return true;
    }

    switch (event->type()) {
        case QEvent::KeyPress: {
            keyEvent = static_cast<QKeyEvent*>(event);
            int           key = keyEvent->key();
            const QString mappedKey = m_keyCodeMapping.value(key);

            if (mappedKey.isEmpty()) {
                break;
            }

            cancelDeferredRelease(key);

            // madalone (v1.6.5): the auto-repeat of a key that dropPendingKeys() took from its owner. It counts as
            // user activity (keyPressed), and the KeyPress reaches nothing else: no handler, not the keypad state,
            // and not the QML focus chain, where the focused control of the screen in front would take it for a
            // press. The ShortcutOverride that Qt sends before a platform key press is not held back (nothing in
            // src/qml acts on one for these keys). The release goes through emitKeyRelease() with the controller as
            // its owner.
            if (keyEvent->isAutoRepeat() && m_keyOwner.value(key).data() == this) {
                emit keyPressed(mappedKey);
                qCDebug(lcInput()) << "Key repeat dropped:" << mappedKey;
                event->accept();
                return true;
            }

            const bool activated = !m_keypadActive;
            setKeypadActive(true);

            if (key == Qt::Key_PowerOff && !keyEvent->isAutoRepeat() && !m_globalPowerPressed) {
                m_globalPowerPressed = true;
                m_globalPowerLongPressTriggered = false;
                m_globalPowerHoldTimer.start();
            }

            QPointer<QObject> owner;

            if (keyEvent->isAutoRepeat()) {
                owner = m_keyOwner.value(key);
                if (owner.isNull()) {
                    owner = m_activeItem.isNull() ? m_baseOwner : m_activeItem;
                }
            } else {
                // madalone (v1.7.0): "Buttons pass through": a registered key of the screensaver goes to the screen
                // behind it, which becomes the active item here (setPassThroughKeys())
                passKeyThrough(key, mappedKey);
                owner = m_activeItem.isNull() ? m_baseOwner : m_activeItem;
                m_keyOwner[key] = owner;
            }

            // BACK and HOME change the screen: logged at info, ahead of the owner changes they cause
            const bool navigationKey = (key == Qt::Key_Exit || key == Qt::Key_Home) && !keyEvent->isAutoRepeat();
            if (navigationKey) {
                qCInfo(lcInput()) << "Key pressed:" << mappedKey << owner.data() << qUtf8Printable(qmlSourceOf(owner));
            }

            m_pressActivatedKeypad = activated;
            emit keyPressed(mappedKey);
            emit keyPressedFor(owner.data(), mappedKey);
            m_pressActivatedKeypad = false;
            if (!navigationKey) {
                qCDebug(lcInput()) << "Key pressed:" << mappedKey << owner.data();
            }
            break;
        }
        case QEvent::KeyRelease: {
            keyEvent = static_cast<QKeyEvent*>(event);
            int           key = keyEvent->key();
            const QString mappedKey = m_keyCodeMapping.value(key);

            if (mappedKey.isEmpty()) {
                break;
            }

            if (keyEvent->isAutoRepeat()) {
                // An auto-repeat flagged release is either a synthetic mid-hold release
                // (followed by another press within the repeat period) or the terminal
                // release of a held key. Defer it: a follow-up press cancels the timer,
                // otherwise the release is delivered so stop handlers still fire.
                QTimer* timer = m_deferredRelease.value(key, nullptr);
                if (!timer) {
                    timer = new QTimer(this);
                    timer->setSingleShot(true);
                    timer->setInterval(150);
                    connect(timer, &QTimer::timeout, this,
                            [this, key] { emitKeyRelease(key, m_keyCodeMapping.value(key)); });
                    m_deferredRelease.insert(key, timer);
                }
                timer->start();
                break;
            }

            cancelDeferredRelease(key);
            emitKeyRelease(key, mappedKey);
            break;
        }
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd:
        case QEvent::TouchCancel: {
            if (m_blockTouchInput) {
                event->ignore();
                return true;
            }

            if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::TouchBegin) {
                setKeypadActive(false);
                emit touchDetected();  // madalone: idle-screensaver timer reset + Mod 6 grace cancel
            }
            break;
        }
        default:  // do nothing
            break;
    }

    return QQuickItem::eventFilter(obj, event);
}

void InputController::emitKeyRelease(int key, const QString& mappedKey) {
    if (key == Qt::Key_PowerOff) {
        m_globalPowerHoldTimer.stop();
        m_globalPowerPressed = false;
        m_globalPowerLongPressTriggered = false;
    }

    QPointer<QObject> owner = m_keyOwner.take(key);
    if (owner.isNull()) {
        owner = m_activeItem.isNull() ? m_baseOwner : m_activeItem;
    }

    emit keyReleased(mappedKey);
    emit keyReleasedFor(owner.data(), mappedKey);
    qCDebug(lcInput()) << "Key released:" << mappedKey << owner.data();
}

void InputController::setKeypadActive(bool active) {
    if (m_keypadActive == active) {
        return;
    }

    m_keypadActive = active;
    emit keypadActiveChanged();
}

void InputController::cancelDeferredRelease(int key) {
    QTimer* timer = m_deferredRelease.value(key, nullptr);
    if (timer) {
        timer->stop();
    }
}

void InputController::cleanupStack() {
    // remove null/dead or not-visible items from the top until we find a valid one
    // (or clean all invalid entries)
    for (int i = m_stack.size() - 1; i >= 0; --i) {
        auto* item = qobject_cast<QQuickItem*>(m_stack[i].data());
        if (!item || !isActuallyVisible(item)) m_stack.removeAt(i);
    }
}

// Called with m_mutex held. Only records the new owner; the change is announced by
// notifyActiveChanged() once the lock is released, because a QML handler of activeItemChanged may
// well call takeControl() / releaseControl() again - with the lock still held that deadlocked the
// ui thread (help overlay taking the input back after the main container).
bool InputController::updateActive() {
    cleanupStack();

    QObject* newActive = m_stack.isEmpty() ? nullptr : m_stack.last().data();

    if (!newActive) newActive = m_baseOwner.data();

    if (newActive == m_activeItem.data()) return false;

    m_activeItem = newActive;
    return true;
}

void InputController::notifyActiveChanged(bool changed) {
    if (!changed) return;

    qCInfo(lcInput()) << "ACTIVE CONTROL ->" << m_activeItem.data() << qUtf8Printable(qmlSourceOf(m_activeItem));
    emit activeItemChanged();
}

}  // namespace ui
}  // namespace uc

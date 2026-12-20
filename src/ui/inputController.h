// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// Copyright (c) 2026 madalone. touchDetected signal (idle timer, phantom-wake suppressor); dropPendingKeys();
// setPassThroughKeys() ("Buttons pass through").
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QKeyEvent>
#include <QMutex>
#include <QPointer>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QSet>
#include <QTimer>
#include <QVector>

#include "../core/enums.h"
#include "../hardware/hardwareModel.h"

namespace uc {
namespace ui {

class InputController : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QObject* activeItem READ activeItem NOTIFY activeItemChanged)
    // True from the first physical key press until the screen is touched again. Pages use it to
    // show their keypad selection only while the keypad is actually in use: a screen opened by
    // touch shows no selection, and touching resets it.
    Q_PROPERTY(bool keypadActive READ keypadActive NOTIFY keypadActiveChanged)

 public:
    explicit InputController(hw::HardwareModel::Enum model);
    ~InputController();

    enum Buttons {
        BACK = Qt::Key::Key_Exit,
        HOME = Qt::Key::Key_Home,
        VOICE = Qt::Key::Key_F3,
        VOLUME_UP = Qt::Key::Key_VolumeUp,
        VOLUME_DOWN = Qt::Key::Key_VolumeDown,
        GREEN = Qt::Key::Key_Green,
        DPAD_UP = Qt::Key::Key_Up,
        YELLOW = Qt::Key::Key_Yellow,
        DPAD_LEFT = Qt::Key::Key_Left,
        DPAD_MIDDLE = Qt::Key::Key_Return,
        DPAD_RIGHT = Qt::Key::Key_Right,
        RED = Qt::Key::Key_Red,
        DPAD_DOWN = Qt::Key::Key_Down,
        BLUE = Qt::Key::Key_Blue,
        CHANNEL_UP = Qt::Key::Key_ChannelUp,
        CHANNEL_DOWN = Qt::Key::Key_ChannelDown,
        MUTE = Qt::Key::Key_VolumeMute,
        PREV = Qt::Key::Key_AudioRewind,
        PLAY = Qt::Key::Key_MediaTogglePlayPause,
        NEXT = Qt::Key::Key_AudioForward,
        POWER = Qt::Key::Key_PowerOff,
        STOP = Qt::Key::Key_Stop,
        RECORD = Qt::Key::Key_MediaRecord,
        MENU = Qt::Key::Key_F4
    };
    Q_ENUM(Buttons)

    QObject* activeItem() const { return m_activeItem.data(); }
    bool     keypadActive() const { return m_keypadActive; }
    // True only while the handlers of the key press run that made the keypad active, the first press after a touch
    // or after the start. A list that keeps a current row while the keypad is not active shows that row on this
    // press instead of moving past it.
    Q_INVOKABLE bool pressActivatedKeypad() const { return m_pressActivatedKeypad; }

    Q_INVOKABLE void setSource(QObject* source);
    Q_INVOKABLE void emitKey(Qt::Key key, bool release = false);
    // Button simulator: a held key auto-repeats like a held device key until it is released.
    Q_INVOKABLE void pressSimulatorKey(Qt::Key key);
    Q_INVOKABLE void releaseSimulatorKey(Qt::Key key);
    Q_INVOKABLE void blockInput(bool value);

    Q_INVOKABLE void setBaseOwner(QObject* obj);

    Q_INVOKABLE void takeControl(QObject* item);
    Q_INVOKABLE void releaseControl(QObject* item = nullptr);
    // madalone (v1.6.5): for an owner that goes away while keys whose press it got are still down (the screensaver,
    // closed by a wake, a lift or a tap under a held key). Those keys become the controller's own: it is the scope of
    // no ButtonNavigation, so the rest of each key's sequence reaches no scope. Their auto-repeat presses only count
    // as activity (the keyPressed signal: idle timer, phantom-wake check, screen-off sync) and reach no key handler
    // and not the focus chain (eventFilter()). Their release is announced with the controller as its owner, so of the
    // key handlers only those that listen to every owner (overrideActive) run, as the VOICE handler has to see the
    // release of a press it saw; its Qt event still goes to the focused control. Without this call the repeats and
    // the release of a destroyed owner's keys go to the item in front.
    Q_INVOKABLE void dropPendingKeys(QObject* owner);
    // madalone (v1.7.1): "Buttons pass through". The screensaver registers its scope, the keys that pass
    // (src/ui/screensaverInputPolicy.h decides which) and the targets, the screens that may get them (main.qml: the
    // home screen and an entity's own screen), when it opens, and again when the targets change; an empty list clears
    // that scope's registration, and so does the scope going away. A press of such a key (not an auto-repeat) while the
    // scope is the active item is handed to the item behind it before any handler sees it: the scope leaves the stack,
    // updateActive() picks the new active item, keyPassedThrough(scope, key) tells the scope to close, and the press
    // goes out once (keyPressed, keyPressedFor) with the new active item as its owner, which then also gets the repeats
    // and the release. Every handler sees an ordinary press of the screen behind. The press stays with the scope, as
    // before, when that item is none or is not itself one of the targets: a dialog, a menu or a sheet left open under
    // the screensaver never gets it.
    Q_INVOKABLE void setPassThroughKeys(QObject* scope, const QStringList& keys, const QVariantList& targets);

    static QObject* qmlInstance(QQmlEngine* engine, QJSEngine* scriptEngine);

 signals:
    void globalPowerLongPressed();
    void keyPressed(QString key);
    void keyPressedFor(QObject* owner, QString key);
    void keyReleased(QString key);
    void touchDetected();  // madalone: press on the touch screen
    void keyReleasedFor(QObject* owner, QString key);
    // madalone (v1.7.1): a press of a registered key was handed past scope (setPassThroughKeys()); emitted after the
    // active item changed and before the press goes out
    void keyPassedThrough(QObject* scope, QString key);
    void activeItemChanged();
    void keypadActiveChanged();
    // touch input is discarded from now on, its releases included (low power, suspend, blocked input): a touch that
    // is still held never ends
    void touchInputBlocked();

 public slots:
    void onPowerModeChanged(core::PowerEnums::PowerMode powerMode);

 protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

 private slots:
    void onOwnerDestroyed(QObject* owner);

 private:
    static InputController* s_instance;

    void sendKeyEvent(QEvent::Type type, Qt::Key key, bool autoRepeat);
    void cleanupStack();
    bool updateActive();
    void notifyActiveChanged(bool changed);
    void emitKeyRelease(int key, const QString& mappedKey);
    void cancelDeferredRelease(int key);
    void setKeypadActive(bool active);
    void passKeyThrough(int key, const QString& mappedKey);
    bool isPassTarget(QObject* owner) const;

    QMutex m_mutex;

    hw::HardwareModel::Enum m_model;

    QPointer<QObject> m_source;

    QPointer<QObject>             m_activeItem;
    QPointer<QObject>             m_baseOwner;
    QVector<QPointer<QObject>>    m_stack;
    QHash<int, QPointer<QObject>> m_keyOwner;
    QHash<int, QTimer*>           m_deferredRelease;
    QPointer<QObject>             m_passScope;  // madalone (v1.7.1): setPassThroughKeys()
    QSet<int>                     m_passKeys;
    QVector<QPointer<QQuickItem>> m_passTargets;
    QStringList                   m_passKeysLogged;  // the last key list logged, to log only a change

    bool m_blockInput = false;
    bool m_keypadActive = false;
    bool m_pressActivatedKeypad = false;
    bool m_blockTouchInput = false;

    QHash<int, QString> m_keyCodeMapping{
        {Qt::Key::Key_Exit, "BACK"},
        {Qt::Key::Key_Home, "HOME"},
        {Qt::Key::Key_F3, "VOICE"},
        {Qt::Key::Key_VolumeUp, "VOLUME_UP"},
        {Qt::Key::Key_VolumeDown, "VOLUME_DOWN"},
        {Qt::Key::Key_Green, "GREEN"},
        {Qt::Key::Key_Up, "DPAD_UP"},
        {Qt::Key::Key_Yellow, "YELLOW"},
        {Qt::Key::Key_Left, "DPAD_LEFT"},
        {Qt::Key::Key_Return, "DPAD_MIDDLE"},
        {Qt::Key::Key_Right, "DPAD_RIGHT"},
        {Qt::Key::Key_Red, "RED"},
        {Qt::Key::Key_Down, "DPAD_DOWN"},
        {Qt::Key::Key_Blue, "BLUE"},
        {Qt::Key::Key_ChannelUp, "CHANNEL_UP"},
        {Qt::Key::Key_ChannelDown, "CHANNEL_DOWN"},
        {Qt::Key::Key_VolumeMute, "MUTE"},
        {Qt::Key::Key_AudioRewind, "PREV"},
        {Qt::Key::Key_MediaTogglePlayPause, "PLAY"},
        {Qt::Key::Key_AudioForward, "NEXT"},
        {Qt::Key::Key_PowerOff, "POWER"},
        {Qt::Key::Key_Stop, "STOP"},
        {Qt::Key::Key_MediaRecord, "RECORD"},
        {Qt::Key::Key_F4, "MENU"},
    };

    QTimer m_globalPowerHoldTimer;
    bool   m_globalPowerPressed = false;
    bool   m_globalPowerLongPressTriggered = false;

    QTimer  m_simulatorRepeatTimer;
    Qt::Key m_simulatorKey = Qt::Key_unknown;
};

}  // namespace ui
}  // namespace uc

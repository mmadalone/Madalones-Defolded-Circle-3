// Copyright (c) 2026 madalone. The context-property mocks of the QML test programs: fonts, colors, ui (with the real
// InputController and a recording notification), keyboard and resource, as src/ui/uiController.cpp sets them up.
// Moved here unchanged from tst_qml_main.cpp in v1.6.6, so that test/screensaver_real uses the same ones.
// Q_OBJECT classes: every program that includes this header lists it under HEADERS (moc).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QFont>
#include <QJSValue>
#include <QKeyEvent>
#include <QMetaEnum>
#include <QObject>
#include <QString>

#include "ui/inputController.h"

// ── Mock C++ object for fonts context property ────────────────────
// Mirrors uc::ui::Fonts — Q_INVOKABLE methods returning QFont
class MockFonts : public QObject {
    Q_OBJECT
 public:
    explicit MockFonts(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE QFont primaryFont(int size = 30, const QString &style = "Normal") {
        Q_UNUSED(style);
        QFont f("Helvetica");
        f.setPixelSize(size);
        return f;
    }
    Q_INVOKABLE QFont secondaryFont(int size = 24, const QString &style = "Normal") {
        Q_UNUSED(style);
        QFont f("Courier");
        f.setPixelSize(size);
        return f;
    }
    Q_INVOKABLE QFont primaryFontCapitalized(int size = 30, const QString &style = "Normal") {
        QFont f = primaryFont(size, style);
        f.setCapitalization(QFont::AllUppercase);
        return f;
    }
    Q_INVOKABLE QFont primaryFontCapitalizedFirst(int size = 30, const QString &style = "Normal") {
        QFont f = primaryFont(size, style);
        f.setCapitalization(QFont::Capitalize);
        return f;
    }
    Q_INVOKABLE QFont secondaryFontCapitalized(int size = 30, const QString &style = "Normal") {
        QFont f = secondaryFont(size, style);
        f.setCapitalization(QFont::AllUppercase);
        return f;
    }
    Q_INVOKABLE QFont secondaryFontCapitalizedFirst(int size = 30, const QString &style = "Normal") {
        QFont f = secondaryFont(size, style);
        f.setCapitalization(QFont::Capitalize);
        return f;
    }

    // type roles (docs/design-system.md section 4), sizes as in src/ui/fonts.h
    Q_PROPERTY(qreal proseLineHeight READ proseLineHeight CONSTANT)
    // the family of the icon font (Components.Icon), as src/ui/fonts.h
    Q_PROPERTY(QString iconFamily READ iconFamily CONSTANT)
    QString iconFamily() const { return QStringLiteral("UC Icons"); }
    qreal proseLineHeight() const { return 1.3; }
    Q_INVOKABLE QFont title() { return primaryFont(28, "Medium"); }
    Q_INVOKABLE QFont heading() { return primaryFont(26, "Medium"); }
    Q_INVOKABLE QFont label() { return primaryFont(30); }
    Q_INVOKABLE QFont menuRow() { return primaryFont(28); }
    Q_INVOKABLE QFont prose() { return primaryFont(26); }
    Q_INVOKABLE QFont help() { return primaryFont(26); }
    Q_INVOKABLE QFont caption() { return primaryFont(22); }
    Q_INVOKABLE QFont value() { return secondaryFont(26); }
    Q_INVOKABLE QFont button() { return primaryFont(26, "Medium"); }
    Q_INVOKABLE QFont display(int size = 90) { return primaryFont(qMax(size, 56), "Light"); }
};

// ── Mock C++ object for colors context property ───────────────────
// Mirrors uc::ui::Colors — all are constant QColor members
class MockColors : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor white MEMBER white CONSTANT)
    Q_PROPERTY(QColor offwhite MEMBER offwhite CONSTANT)
    Q_PROPERTY(QColor black MEMBER black CONSTANT)
    Q_PROPERTY(QColor transparent MEMBER transparent CONSTANT)
    Q_PROPERTY(QColor light MEMBER light CONSTANT)
    Q_PROPERTY(QColor medium MEMBER medium CONSTANT)
    Q_PROPERTY(QColor dark MEMBER dark CONSTANT)
    Q_PROPERTY(QColor highlight MEMBER highlight CONSTANT)
    Q_PROPERTY(QColor red MEMBER red CONSTANT)
    Q_PROPERTY(QColor green MEMBER green CONSTANT)
    Q_PROPERTY(QColor orange MEMBER orange CONSTANT)
    Q_PROPERTY(QColor yellow MEMBER yellow CONSTANT)
    Q_PROPERTY(QColor blue MEMBER blue CONSTANT)
    Q_PROPERTY(QColor primaryButton MEMBER primaryButton CONSTANT)
    Q_PROPERTY(QColor secondaryButton MEMBER secondaryButton CONSTANT)
    // tokens (docs/design-system.md section 3)
    Q_PROPERTY(QColor bg MEMBER bg CONSTANT)
    Q_PROPERTY(QColor textPrimary MEMBER textPrimary CONSTANT)
    Q_PROPERTY(QColor textSecondary MEMBER textSecondary CONSTANT)
    Q_PROPERTY(QColor textDisabled MEMBER textDisabled CONSTANT)
    Q_PROPERTY(QColor textOnButton MEMBER textOnButton CONSTANT)
    Q_PROPERTY(QColor surface MEMBER surface CONSTANT)
    Q_PROPERTY(QColor surfaceRaised MEMBER surfaceRaised CONSTANT)
    Q_PROPERTY(QColor surfaceSelected MEMBER surfaceSelected CONSTANT)
    Q_PROPERTY(QColor divider MEMBER divider CONSTANT)
    Q_PROPERTY(QColor focusRing MEMBER focusRing CONSTANT)
    Q_PROPERTY(QColor buttonPrimary MEMBER buttonPrimary CONSTANT)
    Q_PROPERTY(QColor redPressed MEMBER redPressed CONSTANT)
    // "Selection background" (src/ui/colors.h): the number of levels, and the fill of one
    Q_PROPERTY(int selectionFillMaxLevel READ selectionFillMaxLevel CONSTANT)

 public:
    explicit MockColors(QObject *parent = nullptr) : QObject(parent) {}

    int                selectionFillMaxLevel() const { return 4; }
    Q_INVOKABLE QColor selectionFillAt(int level) const { return QColor(level * 20, level * 20, level * 20); }

    QColor white{QColor("#FFFFFF")};
    QColor offwhite{QColor("#d0d0d0")};
    QColor black{QColor("#000000")};
    QColor transparent{QColor(Qt::transparent)};
    QColor light{QColor("#888888")};
    QColor medium{QColor("#444444")};
    QColor dark{QColor("#222222")};
    QColor highlight{QColor("#00aaff")};
    QColor red{QColor("#ff3e54")};
    QColor green{QColor("#769990")};
    QColor orange{QColor("#FF7241")};
    QColor yellow{QColor("#ffe78a")};
    QColor blue{QColor("#335266")};
    QColor primaryButton{QColor("#555555")};
    QColor secondaryButton{QColor("#333333")};
    QColor bg{QColor("#000000")};
    QColor textPrimary{QColor("#D0D0D0")};
    QColor textSecondary{QColor("#A0A0A0")};
    QColor textDisabled{QColor("#7A7A7A")};
    QColor textOnButton{QColor("#FFFFFF")};
    QColor surface{QColor("#1E1E1E")};
    QColor surfaceRaised{QColor("#2C2C2C")};
    QColor surfaceSelected{QColor("#595959")};
    QColor divider{QColor("#3A3A3A")};
    QColor focusRing{QColor("#D0D0D0")};
    QColor buttonPrimary{QColor("#5A5A5A")};
    QColor redPressed{QColor("#FF0D2A")};
};

// ── Input controller (the real uc::ui::InputController) ───────────────
// src/ui/inputController.cpp is compiled into this binary, so the QML under test calls the controller the app has:
// takeControl() / releaseControl() from ButtonNavigation.qml, dropPendingKeys() from ChargingScreen.qml's onClosed,
// and the keys are routed by the real eventFilter() and emitKeyRelease(). Up to the first v1.6.5 build this was a
// mock with a copy of that routing.
// A test sends a key with pressKey() / releaseKey(): they build the key event the keypad makes (a plain press, a
// press flagged as auto-repeat, a plain release) and send it to the object the controller filters, which stands for
// the application window. One controller per test file: MockUi, its parent, lives as long as that file's engine.
class TestInputController : public uc::ui::InputController {
    Q_OBJECT

 public:
    TestInputController() : uc::ui::InputController(uc::hw::HardwareModel::UCR3) { setSource(&m_window); }
    // m_window goes before the controller's own destructor runs: take the filter off it first
    ~TestInputController() override { setSource(nullptr); }

    Q_INVOKABLE void pressKey(const QString &key, bool autoRepeat = false) { send(QEvent::KeyPress, key, autoRepeat); }
    Q_INVOKABLE void releaseKey(const QString &key) { send(QEvent::KeyRelease, key, false); }

 private:
    void send(QEvent::Type type, const QString &key, bool autoRepeat) {
        // the button names are the names of the controller's Buttons enum
        const int code = QMetaEnum::fromType<uc::ui::InputController::Buttons>().keyToValue(key.toLatin1().constData());
        if (code < 0) {
            qWarning("TestInputController: no button is called %s", qPrintable(key));
            return;
        }
        QKeyEvent event(type, code, Qt::NoModifier, QString(), autoRepeat);
        QCoreApplication::sendEvent(&m_window, &event);
    }

    QObject m_window;
};

// ── Mock notification (ui.notification, uc::ui::Notification) ─────
// What the banner (components/Notification.qml), the touch sliders and the tiles (components/entities/Base.qml) use
// of src/ui/notification.h: the two banner signals and the QML entry points bannerInsteadOfPopUp() and
// showUnavailableBanner(). The tests emit the signals through emitNotificationCreated() / emitErrorBannerCreated(),
// as Notification::createNotification() and createErrorBanner() do in production. bannerInsteadOfPopUp() records the
// call and answers like production from the mock-only popUpsOn switch (false while the pop-ups are on); whether
// production then emits errorBannerCreated is driven by a test directly. showUnavailableBanner() only records the
// call: production decides in C++ whether it becomes a banner (notificationCreated, only while "Show offline banners"
// is on), so a test that wants the banner emits notificationCreated itself.
class MockNotification : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool popUpsOn READ popUpsOn WRITE setPopUpsOn NOTIFY popUpsOnChanged)
    Q_PROPERTY(int bannerInsteadCalls READ bannerInsteadCalls NOTIFY bannerInsteadCalled)
    Q_PROPERTY(QString lastBannerInsteadMessage READ lastBannerInsteadMessage NOTIFY bannerInsteadCalled)
    Q_PROPERTY(bool lastBannerInsteadWarning READ lastBannerInsteadWarning NOTIFY bannerInsteadCalled)
    Q_PROPERTY(int unavailableBannerCalls READ unavailableBannerCalls NOTIFY unavailableBannerCalled)
    Q_PROPERTY(QString lastUnavailableBannerMessage READ lastUnavailableBannerMessage NOTIFY unavailableBannerCalled)
    Q_PROPERTY(bool lastUnavailableBannerWarning READ lastUnavailableBannerWarning NOTIFY unavailableBannerCalled)

 public:
    explicit MockNotification(QObject *parent = nullptr) : QObject(parent) {}

    // mock only: production answers from the "Show error pop-ups" switch that main.cpp pushes
    bool popUpsOn() const { return m_popUpsOn; }
    void setPopUpsOn(bool v) {
        if (m_popUpsOn == v) return;
        m_popUpsOn = v;
        emit popUpsOnChanged();
    }

    int     bannerInsteadCalls() const { return m_bannerInsteadCalls; }
    QString lastBannerInsteadMessage() const { return m_lastBannerInsteadMessage; }
    bool    lastBannerInsteadWarning() const { return m_lastBannerInsteadWarning; }

    // production: false while the error pop-ups are on, otherwise Notification::createErrorBanner() and true
    Q_INVOKABLE bool bannerInsteadOfPopUp(const QString &message, bool warning) {
        m_bannerInsteadCalls++;
        m_lastBannerInsteadMessage = message;
        m_lastBannerInsteadWarning = warning;
        emit bannerInsteadCalled();
        return !m_popUpsOn;
    }

    int     unavailableBannerCalls() const { return m_unavailableBannerCalls; }
    QString lastUnavailableBannerMessage() const { return m_lastUnavailableBannerMessage; }
    bool    lastUnavailableBannerWarning() const { return m_lastUnavailableBannerWarning; }

    // production: Notification::createUnavailableBanner(), the banner of a tile or button pressed for an unavailable
    // device, shown only while "Show offline banners" is on. Recorded here, see the class comment.
    Q_INVOKABLE void showUnavailableBanner(const QString &message, bool warning) {
        m_unavailableBannerCalls++;
        m_lastUnavailableBannerMessage = message;
        m_lastUnavailableBannerWarning = warning;
        emit unavailableBannerCalled();
    }

    // test drivers for the banner's two signals
    Q_INVOKABLE void emitNotificationCreated(const QString &message, bool warning) {
        emit notificationCreated(message, warning);
    }
    Q_INVOKABLE void emitErrorBannerCreated(const QString &message, bool warning) {
        emit errorBannerCreated(message, warning);
    }

    Q_INVOKABLE void resetDefaults() {
        setPopUpsOn(true);
        m_bannerInsteadCalls = 0;
        m_lastBannerInsteadMessage.clear();
        m_lastBannerInsteadWarning = false;
        emit bannerInsteadCalled();
        m_unavailableBannerCalls = 0;
        m_lastUnavailableBannerMessage.clear();
        m_lastUnavailableBannerWarning = false;
        emit unavailableBannerCalled();
    }

 signals:
    void notificationCreated(QString message, bool warning);
    void errorBannerCreated(QString message, bool warning);
    // mock only
    void popUpsOnChanged();
    void bannerInsteadCalled();
    void unavailableBannerCalled();

 private:
    bool    m_popUpsOn = true;
    int     m_bannerInsteadCalls = 0;
    QString m_lastBannerInsteadMessage;
    bool    m_lastBannerInsteadWarning = false;
    int     m_unavailableBannerCalls = 0;
    QString m_lastUnavailableBannerMessage;
    bool    m_lastUnavailableBannerWarning = false;
};

// ── Mock C++ object for ui context property ───────────────────────
// Mirrors uc::ui::UiController — the subset referenced by settings components
class MockUi : public QObject {
    Q_OBJECT
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)
    Q_PROPERTY(bool keyNavigationEnabled READ keyNavigationEnabled CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadiusSmall CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ cornerRadiusLarge CONSTANT)
    Q_PROPERTY(double ratio READ ratio CONSTANT)
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    // UC v0.84: the selection is shown while the keypad is in use. True here, like keyNavigationEnabled before.
    Q_PROPERTY(bool keyNavigationActive READ keyNavigationActive WRITE setKeyNavigationActive
                   NOTIFY keyNavigationActiveChanged)
    Q_PROPERTY(int warningNotifications READ warningNotifications NOTIFY warningNotificationsChanged)
    Q_PROPERTY(int actionableNotifications READ actionableNotifications NOTIFY actionableNotificationsChanged)
    // the banner's signals and the QML entry points of uc::ui::Notification
    Q_PROPERTY(QObject *notification READ notification CONSTANT)
    // the screensaver's clock overlay reads ui.time
    Q_PROPERTY(QDateTime time READ time CONSTANT)

 public:
    explicit MockUi(QObject *parent = nullptr)
        : QObject(parent), m_inputController(new TestInputController), m_notification(new MockNotification(this)) {
        m_inputController->setParent(this);
    }

    int width() const { return 480; }
    int height() const { return 850; }
    bool keyNavigationEnabled() const { return true; }
    int cornerRadiusSmall() const { return 4; }
    int cornerRadiusLarge() const { return 8; }
    double ratio() const { return 1.0; }
    QObject* inputController() const { return m_inputController; }
    bool keyNavigationActive() const { return m_keyNavigationActive; }
    void setKeyNavigationActive(bool v) {
        if (m_keyNavigationActive == v) return;
        m_keyNavigationActive = v;
        emit keyNavigationActiveChanged();
    }
    int warningNotifications() const { return m_warningNotifications; }
    int actionableNotifications() const { return m_actionableNotifications; }
    // records the call (the touch slider overlays' pop-up for an unavailable device); the action is not run
    Q_INVOKABLE void createActionableNotification(const QString &, const QString &, const QString & = QString(),
                                                  const QJSValue & = QJSValue(), const QString & = QString()) {
        m_actionableNotifications++;
        emit actionableNotificationsChanged();
    }
    // records the call; the action is not run (nothing confirms it in a test)
    Q_INVOKABLE void createActionableWarningNotification(const QString &, const QString &, const QString &,
                                                         const QJSValue &, const QString & = QString()) {
        m_warningNotifications++;
        emit warningNotificationsChanged();
    }
    QObject *notification() const { return m_notification; }
    QDateTime time() const { return QDateTime::currentDateTime(); }

 signals:
    void keyNavigationActiveChanged();
    void warningNotificationsChanged();
    void actionableNotificationsChanged();

 private:
    QObject *m_inputController;
    QObject *m_notification;
    bool     m_keyNavigationActive = true;
    int      m_warningNotifications = 0;
    int      m_actionableNotifications = 0;
};

// ── Mock keyboard (keyboard / keyboardInputField context properties) ─
// InputField.qml connects to the on-screen keyboard's closed() signal.
class MockKeyboard : public QObject {
    Q_OBJECT
 public:
    explicit MockKeyboard(QObject *parent = nullptr) : QObject(parent) {}
 signals:
    void closed();
};

// ── Mock C++ object for resource context property ─────────────────
class MockResource : public QObject {
    Q_OBJECT
 public:
    explicit MockResource(QObject *parent = nullptr) : QObject(parent) {}
    Q_INVOKABLE QString getIcon(const QString &, const QString & = QString()) { return ""; }
};

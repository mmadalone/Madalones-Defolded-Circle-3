// Copyright (c) 2026 madalone. The on-screen keyboard on Settings > Screensaver > Hidden messages (v1.7.0).
// SPDX-License-Identifier: GPL-3.0-or-later

// The real Screensaver page (qrc:/settings/settings/ChargingScreen.qml) under upstream's copy of main.qml's keyboard
// controller (qml/KeyboardHost.qml), with the real Qt Virtual Keyboard input context and the real InputController, as
// in test_webview_keyboard.cpp, which holds the same regressions for upstream's own page.
//
// Regression: from v1.6.0 to v1.6.6 a tap on the messages field made the keyboard open and close about twice a
// second until BACK, and nothing could be typed. The field used InputField's default moveInput, as upstream's web view
// test page once did.
//
// KeyboardHost.qml names upstream's page; this test puts ours in its place in the text, so there is no second copy of
// the controller to keep in step with main.qml.

#include <QFile>
#include <QJSValue>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTimer>
#include <QtTest>

#include "hardware/hardwareModel.h"
#include "test/ui/forkMainQmlStubs.h"
#include "ui/colors.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::InputController;

namespace {

// The `ui` context property as far as the page uses it (uiController.h)
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadius CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ cornerRadius CONSTANT)
    Q_PROPERTY(bool keyNavigationActive MEMBER keyNavigationActive NOTIFY keyNavigationActiveChanged)
    Q_PROPERTY(double globalBrightness READ one CONSTANT)
    Q_PROPERTY(double disabledOpacity READ one CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)

 public:
    explicit UiStub(QObject* parent = nullptr) : QObject(parent), m_input(uc::hw::HardwareModel::DEV) {}

    QObject* inputController() { return &m_input; }
    int      cornerRadius() const { return 10; }
    double   one() const { return 1.0; }
    int      width() const { return 480; }
    int      height() const { return 850; }

    Q_INVOKABLE void setTimeOut(int msec, QJSValue callback) {
        QTimer::singleShot(msec, this, [callback]() mutable {
            if (callback.isCallable()) {
                callback.call();
            }
        });
    }

    InputController* input() { return &m_input; }

    bool keyNavigationActive = false;

 signals:
    void keyNavigationActiveChanged();

 private:
    InputController m_input;
};

class HapticStub : public QObject {
    Q_OBJECT

 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}

    static QObject* qmlInstance(QQmlEngine*, QJSEngine*) { return new HapticStub; }
};

class ResourceStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE QString getIcon(const QString&, const QString& = QString()) { return QString(); }
    Q_INVOKABLE QSize   getIconSize(const QString&, int, int) { return QSize(-1, -1); }
    Q_INVOKABLE QString getIconPlaceholder() { return QString(); }
};

}  // namespace

class testHiddenMessagesKeyboard : public QObject {
    Q_OBJECT

 private slots:
    void init();
    void cleanup();

    void aTapOpensTheKeyboardOnceAndItStays();
    void theFieldIsAboveTheKeyboardAndStaysThere();
    void theTextIsSavedWhileItIsTyped();
    void theKeyboardClosesAndStaysClosed_data();
    void theKeyboardClosesAndStaysClosed();
    void backAndHomeCloseTheKeyboardFirst_data();
    void backAndHomeCloseTheKeyboardFirst();
    void backAndHomeWorkAfterAThemeChangeWhileTyping_data();
    void backAndHomeWorkAfterAThemeChangeWhileTyping();
    void theKeypadPassesTheFieldWithoutTheKeyboard();

 private:
    bool keyboardUp() const { return keyboard->property("active").toBool(); }
    void tapTheField();
    void type(const QString& text);
    void pressRemoteButton(Qt::Key key);
    // the field's frame in the window, and the line the keyboard covers from
    QRectF frameInWindow() const { return frame->mapRectToScene(QRectF(0, 0, frame->width(), frame->height())); }

    QQuickView*  view = nullptr;
    UiStub*      ui = nullptr;
    ResourceStub resource;
    Colors       colors;
    Fonts        fonts;
    QQuickItem*  page = nullptr;
    QQuickItem*  frame = nullptr;  // the InputField
    QQuickItem*  field = nullptr;  // the text in it
    QQuickItem*  flickable = nullptr;
    QObject*     keyboard = nullptr;
    QObject*     overlay = nullptr;
    QObject*     profileRoot = nullptr;
    QSignalSpy*  opened = nullptr;
    QSignalSpy*  closed = nullptr;
};

void testHiddenMessagesKeyboard::init() {
    QFile hostFile(QStringLiteral(":/test/KeyboardHost.qml"));
    QVERIFY(hostFile.open(QIODevice::ReadOnly));
    QByteArray       host = hostFile.readAll();
    const QByteArray theirs =
        "    SettingsPages.WebViewTest {\n        id: page\n        objectName: \"page\"\n"
        "        onDone: profileRoot.goBack()\n    }\n";
    QVERIFY2(host.count(theirs) == 1, "KeyboardHost.qml no longer holds its page as this test expects");
    host.replace(theirs, "    SettingsPages.ChargingScreen { id: page; objectName: \"page\" }\n");
    const QByteArray goHome = "function goHome() {}";
    QVERIFY(host.count(goHome) == 1);
    host.replace(goHome, "property int homeCalls: 0; function goHome() { homeCalls++; }");

    ui = new UiStub(this);
    view = new QQuickView;
    view->rootContext()->setContextProperty("ui", ui);
    view->rootContext()->setContextProperty("colors", &colors);
    view->rootContext()->setContextProperty("fonts", &fonts);
    view->rootContext()->setContextProperty("resource", &resource);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->resize(480, 850);
    auto* component = new QQmlComponent(view->engine(), view);
    component->setData(host, QUrl(QStringLiteral("qrc:/test/HiddenMessagesHost.qml")));
    QVERIFY2(!component->isError(), qPrintable(component->errorString()));
    QObject* root = component->create();
    QVERIFY2(root, qPrintable(component->errorString()));
    view->setContent(component->url(), component, root);
    view->show();
    QVERIFY(QTest::qWaitForWindowExposed(view));

    page = root->findChild<QQuickItem*>("page");
    keyboard = root->findChild<QObject*>("keyboard");
    overlay = root->findChild<QObject*>("keyboardInputField");
    profileRoot = root->findChild<QObject*>("profileRoot");
    QVERIFY(page && keyboard && overlay && profileRoot);
    flickable = page->property("scrollTarget").value<QQuickItem*>();
    QVERIFY(flickable);

    ui->input()->setSource(view);
    opened = new QSignalSpy(keyboard, SIGNAL(opened()));
    closed = new QSignalSpy(keyboard, SIGNAL(closed()));
    ui->input()->takeControl(page);

    // the theme's sections load asynchronously; the field is in the Matrix ones
    QTRY_VERIFY_WITH_TIMEOUT((frame = page->findChild<QQuickItem*>("messagesInput")), 10000);
    field = frame->property("inputField").value<QQuickItem*>();
    QVERIFY(field);
    // scrolled to by touch, into the lower half of the screen, which the keyboard covers
    QTRY_VERIFY(frame->mapToItem(flickable, QPointF()).y() > flickable->height());
    QTest::qWait(100);
    const double top = frame->mapRectToItem(flickable->property("contentItem").value<QQuickItem*>(), QRectF()).y();
    flickable->setProperty("contentY", top - 600);
    QTRY_VERIFY(frameInWindow().bottom() < 850 && frameInWindow().top() > 500);
}

void testHiddenMessagesKeyboard::cleanup() {
    delete opened;
    delete closed;
    opened = closed = nullptr;
    delete view;
    view = nullptr;
    delete ui;
    ui = nullptr;
    frame = field = page = flickable = nullptr;
}

void testHiddenMessagesKeyboard::tapTheField() {
    QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, frameInWindow().center().toPoint());
}

// the keyboard's keys reach the text as committed input
void testHiddenMessagesKeyboard::type(const QString& text) {
    QInputMethodEvent event;
    event.setCommitString(text);
    QCoreApplication::sendEvent(field, &event);
}

// as the device delivers a button: both the input controller (a filter on the window) and the focused item get it
void testHiddenMessagesKeyboard::pressRemoteButton(Qt::Key key) {
    for (QEvent::Type type : {QEvent::KeyPress, QEvent::KeyRelease}) {
        QKeyEvent event(type, key, Qt::NoModifier);
        QCoreApplication::sendEvent(view, &event);
    }
}

void testHiddenMessagesKeyboard::aTapOpensTheKeyboardOnceAndItStays() {
    tapTheField();
    QTRY_VERIFY(keyboardUp());
    QVERIFY(field->hasActiveFocus());

    // a round of the loop took about 600 ms
    QTest::qWait(2000);
    QCOMPARE(closed->count(), 0);
    QVERIFY(keyboardUp());
    QVERIFY(field->hasActiveFocus());
    QCOMPARE(overlay->property("state").toString(), QStringLiteral("hidden"));
    QCOMPARE(ui->input()->activeItem(), page);
}

void testHiddenMessagesKeyboard::theFieldIsAboveTheKeyboardAndStaysThere() {
    tapTheField();
    QTRY_VERIFY(keyboardUp());
    const auto shown = [this]() {
        // the app's keyboard style takes 60 % of the screen (remotestyle/style.qml); this test has Qt's smaller one
        const double covered = 850 * 0.4;
        const double pageTop = flickable->mapToScene(QPointF()).y();
        return frameInWindow().top() >= pageTop && frameInWindow().bottom() <= covered;
    };
    QTRY_VERIFY(shown());

    // the first letter brings "Subliminal messages" up above the field, the last one deleted takes it away
    const double before = flickable->property("contentY").toDouble();
    type(QStringLiteral("W"));
    QTRY_VERIFY(!qFuzzyCompare(flickable->property("contentY").toDouble(), before));
    QTRY_VERIFY(shown());
    field->setProperty("text", QString());
    QTRY_VERIFY(qFuzzyCompare(flickable->property("contentY").toDouble(), before));
    QVERIFY(shown());
    QVERIFY(keyboardUp());
}

void testHiddenMessagesKeyboard::theTextIsSavedWhileItIsTyped() {
    tapTheField();
    QTRY_VERIFY(keyboardUp());
    auto* config = forkMainQmlStubs::screensaverConfig();
    QVERIFY(config);
    type(QStringLiteral("WAKE"));
    QCOMPARE(config->property("messages").toString(), QStringLiteral("WAKE"));
    type(QStringLiteral(" UP"));
    QCOMPARE(config->property("messages").toString(), QStringLiteral("WAKE UP"));
    QCOMPARE(field->property("text").toString(), QStringLiteral("WAKE UP"));
}

void testHiddenMessagesKeyboard::theKeyboardClosesAndStaysClosed_data() {
    QTest::addColumn<QString>("how");
    QTest::addColumn<bool>("keypadUsed");

    for (bool keypad : {false, true}) {
        for (const char* how : {"hide key", "return", "back", "home"}) {
            QTest::addRow("%s%s", how, keypad ? ", the keypad was in use" : "") << how << keypad;
        }
    }
}

void testHiddenMessagesKeyboard::theKeyboardClosesAndStaysClosed() {
    QFETCH(QString, how);
    QFETCH(bool, keypadUsed);

    if (keypadUsed) {
        // the page then remembers a control of its own and hands the focus back to it
        ui->setProperty("keyNavigationActive", true);
        pressRemoteButton(Qt::Key_Down);
        pressRemoteButton(Qt::Key_Down);
        const double top = frame->mapRectToItem(flickable->property("contentItem").value<QQuickItem*>(), QRectF()).y();
        flickable->setProperty("contentY", top - 600);
    }
    tapTheField();
    QTRY_VERIFY(keyboardUp());
    type(QStringLiteral("WAKE UP"));

    if (how == QStringLiteral("hide key")) {
        QGuiApplication::inputMethod()->hide();  // HideKeyboardKey of the layouts, see test_webview_keyboard.cpp
        QVERIFY(QMetaObject::invokeMethod(keyboard, "hide"));
    } else if (how == QStringLiteral("return")) {
        QTest::keyClick(view, Qt::Key_Return);
    } else {
        pressRemoteButton(how == QStringLiteral("back") ? Qt::Key_Exit : Qt::Key_Home);
    }

    QTRY_VERIFY(!keyboardUp());
    const int times = opened->count();
    QTest::qWait(1000);
    QCOMPARE(opened->count(), times);
    QVERIFY(!keyboardUp());
    QCOMPARE(forkMainQmlStubs::screensaverConfig()->property("messages").toString(), QStringLiteral("WAKE UP"));
    QCOMPARE(ui->input()->activeItem(), page);

    // and a tap opens it again
    tapTheField();
    QTRY_VERIFY(keyboardUp());
}

void testHiddenMessagesKeyboard::backAndHomeCloseTheKeyboardFirst_data() {
    QTest::addColumn<int>("key");
    QTest::addColumn<QString>("calls");

    QTest::newRow("back") << int(Qt::Key_Exit) << "backCalls";
    QTest::newRow("home") << int(Qt::Key_Home) << "homeCalls";
}

void testHiddenMessagesKeyboard::backAndHomeCloseTheKeyboardFirst() {
    QFETCH(int, key);
    QFETCH(QString, calls);
    const QByteArray counter = calls.toLatin1();

    tapTheField();
    QTRY_VERIFY(keyboardUp());
    pressRemoteButton(static_cast<Qt::Key>(key));
    QTRY_VERIFY(!keyboardUp());
    QCOMPARE(profileRoot->property(counter.constData()).toInt(), 0);

    pressRemoteButton(static_cast<Qt::Key>(key));
    QCOMPARE(profileRoot->property(counter.constData()).toInt(), 1);
}

void testHiddenMessagesKeyboard::backAndHomeWorkAfterAThemeChangeWhileTyping_data() {
    backAndHomeCloseTheKeyboardFirst_data();
}

// A theme chip tapped while the keyboard is up takes the section away with the field in it, and the page stays: its BACK
// and HOME must not be left with the section's handlers
void testHiddenMessagesKeyboard::backAndHomeWorkAfterAThemeChangeWhileTyping() {
    QFETCH(int, key);
    QFETCH(QString, calls);
    const QByteArray counter = calls.toLatin1();

    tapTheField();
    QTRY_VERIFY(keyboardUp());
    QVERIFY(forkMainQmlStubs::screensaverConfig()->setProperty("theme", QStringLiteral("starfield")));
    QTRY_VERIFY(!page->findChild<QQuickItem*>("messagesInput"));
    QTest::qWait(500);
    QVERIFY(!keyboardUp());

    pressRemoteButton(static_cast<Qt::Key>(key));
    QCOMPARE(profileRoot->property(counter.constData()).toInt(), 1);
}

void testHiddenMessagesKeyboard::theKeypadPassesTheFieldWithoutTheKeyboard() {
    ui->setProperty("keyNavigationActive", true);
    QQuickItem* above = page->findChild<QQuickItem*>("messagesEnabledSwitch");
    QVERIFY(above);
    above->forceActiveFocus();
    QTest::keyClick(view, Qt::Key_Down);
    QTRY_VERIFY(frame->hasActiveFocus());
    QTest::qWait(500);
    QVERIFY(!keyboardUp());
    QCOMPARE(opened->count(), 0);
    QTest::keyClick(view, Qt::Key_Up);
    QTRY_VERIFY(above->hasActiveFocus());
}

int main(int argc, char* argv[]) {
    // as test_webview_keyboard.cpp: the app's input method, offscreen, without OpenGL
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    }
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    QGuiApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi, true);

    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &HapticStub::qmlInstance);
    forkMainQmlStubs::registerTypes();

    testHiddenMessagesKeyboard test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "test_hidden_messages_keyboard.moc"

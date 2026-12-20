// Copyright (c) 2026 madalone. Our settings in upstream's page widgets.
// SPDX-License-Identifier: GPL-3.0-or-later

// The real widgets of an activity page, with real entities and stubs for the rest, where our settings change what
// upstream's files do:
// - a widget touched for an unavailable device raises its banner through ui.notification.showUnavailableBanner(), which
//   asks "Show offline banners" (v1.6.3), and never through the plain ui.createNotification();
// - a drag on the slider or the color wheel ends when the screensaver opens over it: the value reached is sent once,
//   and the finger moves nothing behind the screensaver;
// - a button of the media widget's controls row shows only if the player has the feature (upstream, v0.89.0) and our
//   switch for it is on (v1.4.8); the row gives its height to the artwork when no button shows (v1.4.9) and when the
//   widget's show_controls is off (upstream).
// - the touch slider of the activity bar (Page.qml) starts with a placeholder that is no entity and gets the activity's
//   player a moment later. Since v0.89.0 it stays on there for an activity without a touch slider setup, so the late
//   player has to reach it, also when the player's features arrive later still.
// tools/check_unavailable_banner.py finds a new file with the plain call; this program runs the four widgets that have
// ours (not the tiles, entities/Base.qml).

#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "ui/colors.h"
#include "ui/entity/climate.h"
#include "ui/entity/colorWheel.h"
#include "ui/entity/cover.h"
#include "ui/entity/entity.h"
#include "ui/entity/light.h"
#include "ui/entity/mediaPlayer.h"
#include "ui/entity/number.h"
#include "ui/entity/sliderStyle.h"
#include "ui/entity/toggleFeature.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::entity::Base;
using uc::ui::entity::ColorWheel;
using uc::ui::entity::ColorWheelDisc;
using uc::ui::entity::Light;
using uc::ui::entity::MediaPlayer;
using uc::ui::entity::Number;
using uc::ui::entity::SliderStyle;
using uc::ui::entity::ToggleFeature;

namespace {

// ui.notification (src/ui/notification.h): records the calls of our entry point
class NotificationStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE void showUnavailableBanner(const QString& message, bool warning) {
        banners.append(message + (warning ? QStringLiteral(" (warning)") : QString()));
    }

    QStringList banners;
};

// The `ui` context property as far as the widgets use it (uiController.h)
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* notification READ notification CONSTANT)
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ size CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ size CONSTANT)
    Q_PROPERTY(int sliderIconSize READ size CONSTANT)
    Q_PROPERTY(int unavailableMarkSize READ size CONSTANT)
    Q_PROPERTY(double disabledOpacity READ opacity CONSTANT)
    Q_PROPERTY(double unavailableOpacity READ opacity CONSTANT)
    Q_PROPERTY(double unavailableLabelOpacity READ opacity CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)

 public:
    QObject* notification() { return &notificationStub; }
    QObject* inputController() { return &input; }
    int      size() const { return 30; }
    double   opacity() const { return 0.5; }
    int      width() const { return 480; }
    int      height() const { return 850; }

    Q_INVOKABLE void createNotification(const QString& message, bool warning = false) {
        Q_UNUSED(warning)
        plain.append(message);
    }

    NotificationStub        notificationStub;
    uc::ui::InputController input{uc::hw::HardwareModel::DEV};
    QStringList             plain;
};

// main.qml's `applicationWindow`, as far as the widgets ask it
class ApplicationWindowStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool screensaverActive MEMBER screensaverActive NOTIFY screensaverActiveChanged)

 public:
    bool screensaverActive = false;

 signals:
    void screensaverActiveChanged();
};

// `keyboard`, for the search field of the media browser that the media widget holds
class KeyboardStub : public QObject {
    Q_OBJECT

 signals:
    void closed();
};

// `resource` (resources.h): no icon files
class ResourceStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE QString getIcon(const QString&, const QString& = QString()) { return QString(); }
    Q_INVOKABLE QSize   getIconSize(const QString&, int, int) { return QSize(-1, -1); }
    Q_INVOKABLE QString getIconPlaceholder() { return QString(); }
};

class HapticStub : public QObject {
    Q_OBJECT

 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}
};

// Config, the switches the media widget reads
class ConfigStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool showShuffleButton MEMBER shuffle NOTIFY changed)
    Q_PROPERTY(bool showRepeatButton MEMBER repeat NOTIFY changed)
    Q_PROPERTY(bool showMediaBrowserButton MEMBER browse NOTIFY changed)
    Q_PROPERTY(bool showMediaSourceButton MEMBER sources NOTIFY changed)
    Q_PROPERTY(bool shrinkPausedArtwork MEMBER shrink NOTIFY changed)
    Q_PROPERTY(bool mediaCoverflowDefault MEMBER coverflow NOTIFY changed)
    Q_PROPERTY(bool touchSliderEnabled MEMBER slider NOTIFY touchSliderEnabledChanged)

 public:
    bool shuffle = true;
    bool repeat = true;
    bool browse = true;
    bool sources = true;
    bool shrink = true;
    bool coverflow = false;
    bool slider = true;

 signals:
    void changed();
    void touchSliderEnabledChanged();
};

// HwInfo: the touch slider exists on a Remote 3 only
class HwInfoStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString modelNumber READ modelNumber CONSTANT)

 public:
    QString modelNumber() const { return QStringLiteral("UCR3"); }
};

// Entity.Controller: the widgets get their entity and ask whether they may command it
class EntityControllerStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE QObject* get(const QString& id) { return s_entities.value(id); }
    Q_INVOKABLE void     refreshEntity(const QString& id) { s_refreshed.append(id); }
    Q_INVOKABLE void     onEntityCommand(const QString&, const QString& command, const QVariantMap&) {
        s_commands.append(command);
    }
    Q_INVOKABLE bool mayCommandEntity(bool entityAvailable) const { return entityAvailable; }

    // the entities of the current test, owned by the test, and the commands sent
    static QHash<QString, QObject*> s_entities;
    static QStringList              s_commands;
    static QStringList              s_refreshed;

 signals:
    void entityLoaded(bool success, QString entityId);
};

QHash<QString, QObject*> EntityControllerStub::s_entities;
QStringList              EntityControllerStub::s_commands;
QStringList              EntityControllerStub::s_refreshed;

// the types of a module that a loaded file imports, but that these cases don't use
class EmptyStub : public QObject {
    Q_OBJECT
};

ConfigStub* s_config = nullptr;

QObject* config(QQmlEngine*, QJSEngine*) {
    s_config = new ConfigStub;  // one per engine, which owns it
    return s_config;
}

template <typename T>
QObject* singleton(QQmlEngine*, QJSEngine*) {
    return new T;
}

const QVariantMap kName{{QStringLiteral("en"), QStringLiteral("Lamp")}};

}  // namespace

class testForkPageWidgets : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void unavailable_asksForTheBannerSetting_data();
    void unavailable_asksForTheBannerSetting();

    void drag_endsWhenTheScreensaverOpens_data();
    void drag_endsWhenTheScreensaverOpens();

    void mediaButtons_needTheFeatureAndOurSwitch_data();
    void mediaButtons_needTheFeatureAndOurSwitch();
    void mediaButtons_hideOneByOne();
    void mediaRow_givesItsHeightToTheArtwork();

    void touchSlider_takesThePlayerThatComesLate();

 private:
    QQuickItem* create(const QString& file, const QVariantMap& properties);
    QObject*    addEntity(QObject* entity);
    QObject*    addPlayer(const QStringList& features, const QVariantMap& attributes);
    Light*      addLight();

    QQmlEngine*            engine = nullptr;
    QQuickWindow*          window = nullptr;
    UiStub                 ui;
    ResourceStub           resource;
    KeyboardStub           keyboard;
    ApplicationWindowStub* applicationWindow = nullptr;
    Colors                 colors;
    Fonts                  fonts;
};

void testForkPageWidgets::initTestCase() {
    using namespace uc::ui::entity;  // NOLINT(build/namespaces)

    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &singleton<HapticStub>);
    qmlRegisterSingletonType<ConfigStub>("Config", 1, 0, "Config", &config);
    qmlRegisterSingletonType<EntityControllerStub>("Entity.Controller", 1, 0, "EntityController",
                                                   &singleton<EntityControllerStub>);
    qmlRegisterUncreatableType<Base>("Entity.Controller", 1, 0, "EntityTypes", "Enum is not a type");
    qmlRegisterSingletonType<ToggleFeature>("ToggleFeature", 1, 0, "ToggleFeature", &singleton<ToggleFeature>);
    qmlRegisterSingletonType<ColorWheel>("ColorWheel", 1, 0, "ColorWheel", &singleton<ColorWheel>);
    qmlRegisterType<ColorWheelDisc>("ColorWheel", 1, 0, "ColorWheelDisc");
    // as entityController.cpp registers them
    qmlRegisterUncreatableType<MediaPlayerStates>("Entity.MediaPlayer", 1, 0, "MediaPlayerStates", "Enum");
    qmlRegisterUncreatableType<MediaPlayerFeatures>("Entity.MediaPlayer", 1, 0, "MediaPlayerFeatures", "Enum");
    qmlRegisterUncreatableType<MediaPlayerRepeatMode>("Entity.MediaPlayer", 1, 0, "MediaPlayerRepeatMode", "Enum");
    qmlRegisterUncreatableType<LightFeatures>("Entity.Light", 1, 0, "LightFeatures", "Enum");
    qmlRegisterUncreatableType<CoverFeatures>("Entity.Cover", 1, 0, "CoverFeatures", "Enum");
    qmlRegisterSingletonType<HwInfoStub>("HwInfo", 1, 0, "HwInfo", &singleton<HwInfoStub>);
    // what the slider overlay itself reads (TouchSliderVolume.qml); tested in test/qml/tst_touch_slider_screensaver.qml
    qmlRegisterSingletonType<EmptyStub>("TouchSlider", 1, 0, "TouchSliderProcessor", &singleton<EmptyStub>);
    qmlRegisterSingletonType<SliderStyle>("SliderStyle", 1, 0, "SliderStyle", &singleton<SliderStyle>);
    qmlRegisterUncreatableType<ClimateFeatures>("Entity.Climate", 1, 0, "ClimateFeatures", "Enum");
}

void testForkPageWidgets::init() {
    ui.plain.clear();
    ui.notificationStub.banners.clear();
    EntityControllerStub::s_commands.clear();
    EntityControllerStub::s_refreshed.clear();

    engine = new QQmlEngine;
    applicationWindow = new ApplicationWindowStub;
    applicationWindow->setParent(engine);
    engine->rootContext()->setContextProperty("applicationWindow", applicationWindow);
    engine->rootContext()->setContextProperty("ui", &ui);
    engine->rootContext()->setContextProperty("colors", &colors);
    engine->rootContext()->setContextProperty("fonts", &fonts);
    engine->rootContext()->setContextProperty("resource", &resource);
    engine->rootContext()->setContextProperty("keyboard", &keyboard);

    window = new QQuickWindow;
    window->resize(480, 800);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
}

void testForkPageWidgets::cleanup() {
    delete window;
    window = nullptr;
    delete engine;
    engine = nullptr;
    qDeleteAll(EntityControllerStub::s_entities);
    EntityControllerStub::s_entities.clear();
}

QQuickItem* testForkPageWidgets::create(const QString& file, const QVariantMap& properties) {
    QQmlComponent component(engine, QUrl(QStringLiteral("qrc:/components/") + file));
    if (component.isError()) {
        qWarning() << component.errors();
        return nullptr;
    }
    // the window owns the widget
    auto* widget = qobject_cast<QQuickItem*>(component.createWithInitialProperties(properties));
    if (widget) {
        widget->setParent(window->contentItem());
        widget->setParentItem(window->contentItem());
    }
    return widget;
}

QObject* testForkPageWidgets::addEntity(QObject* entity) {
    QQmlEngine::setObjectOwnership(entity, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(static_cast<Base*>(entity)->getId(), entity);
    return entity;
}

QObject* testForkPageWidgets::addPlayer(const QStringList& features, const QVariantMap& attributes) {
    return addEntity(new MediaPlayer(QStringLiteral("player"), kName, QStringLiteral("en"), QString(), QString(),
                                     QString(), features, true, attributes, QVariantMap(),
                                     QStringLiteral("integration-1"), nullptr));
}

Light* testForkPageWidgets::addLight() {
    auto* light = new Light(QStringLiteral("entity"), kName, QStringLiteral("en"), QString(), QString(), QString(),
                            {QStringLiteral("on_off"), QStringLiteral("toggle"), QStringLiteral("dim"),
                             QStringLiteral("color")},
                            true, QVariantMap{{QStringLiteral("state"), QStringLiteral("ON")},
                                              {QStringLiteral("brightness"), 0}},
                            QVariantMap(), QStringLiteral("integration-1"), nullptr);
    addEntity(light);
    return light;
}

void testForkPageWidgets::unavailable_asksForTheBannerSetting_data() {
    QTest::addColumn<QString>("file");
    QTest::addColumn<QPoint>("at");
    QTest::addColumn<bool>("available");

    for (bool available : {false, true}) {
        const char* state = available ? "available" : "unavailable";
        QTest::addRow("toggle, %s", state) << "ToggleWidget.qml" << QPoint(150, 60) << available;
        QTest::addRow("color wheel, %s", state) << "ColorWheelWidget.qml" << QPoint(150, 120) << available;
        QTest::addRow("slider, %s", state) << "SliderWidget.qml" << QPoint(200, 60) << available;
        QTest::addRow("number stepper, %s", state) << "NumberWidget.qml" << QPoint(270, 60) << available;
    }
}

void testForkPageWidgets::unavailable_asksForTheBannerSetting() {
    QFETCH(QString, file);
    QFETCH(QPoint, at);
    QFETCH(bool, available);

    Base* entity = nullptr;
    if (file == QStringLiteral("NumberWidget.qml")) {
        auto* number = new Number(
            QStringLiteral("entity"), kName, QStringLiteral("en"), QString(), QString(), QString(), true,
            QVariantMap{{QStringLiteral("value"), 50}},
            QVariantMap{{QStringLiteral("min"), 0}, {QStringLiteral("max"), 100}, {QStringLiteral("step"), 1}},
            QStringLiteral("integration-1"), nullptr);
        addEntity(number);
        entity = number;
    } else {
        entity = addLight();
    }
    // the number and the light's slider send through the entity, the others through the controller
    connect(entity, &Base::command, this, [](const QString&, const QString& command, const QVariantMap&) {
        EntityControllerStub::s_commands.append(command);
    });
    if (!available) {
        entity->setState(0);  // Unavailable in every entity type
    }
    QCOMPARE(entity->isEnabled(), available);

    QVariantMap properties{{QStringLiteral("entityId"), QStringLiteral("entity")}, {QStringLiteral("width"), 300},
                           {QStringLiteral("height"), file == QStringLiteral("ColorWheelWidget.qml") ? 240 : 120}};
    if (file == QStringLiteral("NumberWidget.qml")) {
        properties.insert(QStringLiteral("displayMode"), QStringLiteral("stepper"));
    }
    QVERIFY(create(file, properties));
    QTest::qWait(50);  // the layouts place the buttons on the next polish

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, at);

    QCOMPARE(ui.plain, QStringList());
    if (available) {
        // the touch did reach the control, so the unavailable case below means something
        QCOMPARE(EntityControllerStub::s_commands.size(), 1);
        QCOMPARE(ui.notificationStub.banners, QStringList());
    } else {
        QCOMPARE(ui.notificationStub.banners, QStringList{QStringLiteral("Lamp is unavailable (warning)")});
        QCOMPARE(EntityControllerStub::s_commands, QStringList());
    }
}

void testForkPageWidgets::drag_endsWhenTheScreensaverOpens_data() {
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("updateMode");

    for (const char* mode : {"live", "on_release"}) {
        QTest::addRow("color wheel, %s", mode) << "ColorWheelWidget.qml" << mode;
        QTest::addRow("slider, %s", mode) << "SliderWidget.qml" << mode;
    }
}

void testForkPageWidgets::drag_endsWhenTheScreensaverOpens() {
    QFETCH(QString, file);
    QFETCH(QString, updateMode);

    Light* light = addLight();
    connect(light, &Base::command, this, [](const QString&, const QString& command, const QVariantMap&) {
        EntityControllerStub::s_commands.append(command);
    });
    QQuickItem* widget = create(file, {{QStringLiteral("entityId"), QStringLiteral("entity")},
                                       {QStringLiteral("width"), 300},
                                       {QStringLiteral("height"), 240},
                                       {QStringLiteral("updateMode"), updateMode}});
    QVERIFY(widget);
    QTest::qWait(50);
    const QStringList& commands = EntityControllerStub::s_commands;

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(150, 120));
    QTest::mouseMove(window, QPoint(190, 120));
    QCOMPARE(widget->property("dragging").toBool(), true);

    applicationWindow->setProperty("screensaverActive", true);
    QCOMPARE(widget->property("dragging").toBool(), false);
    const int sent = commands.size();
    QVERIFY(sent >= 1);  // the value the finger had reached
    const char* shown = file == QStringLiteral("SliderWidget.qml") ? "displayValue" : "shownHue";
    const QVariant reached = widget->property(shown);

    // the finger is still down, moves on and lifts, all of it under the screensaver
    QTest::mouseMove(window, QPoint(210, 140));
    QTest::qWait(300);  // longer than the 200 ms of the live updates
    QTest::mouseMove(window, QPoint(160, 100));
    QCOMPARE(widget->property(shown), reached);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(160, 100));
    QCOMPARE(commands.size(), sent);

    // and the widget works again once the screensaver has gone
    applicationWindow->setProperty("screensaverActive", false);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(120, 120));
    QVERIFY(commands.size() > sent);
}

void testForkPageWidgets::mediaButtons_needTheFeatureAndOurSwitch_data() {
    QTest::addColumn<QString>("button");
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<bool>("on");
    QTest::addColumn<bool>("shown");

    const QVector<QPair<QString, QStringList>> buttons{
        {QStringLiteral("shuffle"), {QStringLiteral("shuffle")}},
        {QStringLiteral("repeat"), {QStringLiteral("repeat")}},
        {QStringLiteral("browse"), {QStringLiteral("browse_media")}},
        {QStringLiteral("browse"), {QStringLiteral("search_media")}},
        {QStringLiteral("sources"), {QStringLiteral("select_source")}},
    };
    for (const auto& button : buttons) {
        const QByteArray name = (button.first + QStringLiteral(" by ") + button.second.first()).toLatin1();
        QTest::addRow("%s: feature and switch", name.constData()) << button.first << button.second << true << true;
        QTest::addRow("%s: switch off", name.constData()) << button.first << button.second << false << false;
        QTest::addRow("%s: no feature", name.constData())
            << button.first << QStringList{QStringLiteral("play_pause")} << true << false;
    }
}

void testForkPageWidgets::mediaButtons_needTheFeatureAndOurSwitch() {
    QFETCH(QString, button);
    QFETCH(QStringList, features);
    QFETCH(bool, on);
    QFETCH(bool, shown);

    addPlayer(features, QVariantMap{{QStringLiteral("source_list"), QStringList{QStringLiteral("HDMI 1")}}});
    QQuickItem* widget = create(QStringLiteral("entities/activity/MediaComponent.qml"),
                                {{QStringLiteral("entityId"), QStringLiteral("player")},
                                 {QStringLiteral("width"), 480},
                                 {QStringLiteral("height"), 600}});
    QVERIFY(widget);
    QVERIFY(s_config);

    const QHash<QString, QPair<const char*, const char*>> names{
        {QStringLiteral("shuffle"), {"showShuffleButton", "hasShuffle"}},
        {QStringLiteral("repeat"), {"showRepeatButton", "hasRepeat"}},
        {QStringLiteral("browse"), {"showMediaBrowserButton", "hasBrowse"}},
        {QStringLiteral("sources"), {"showMediaSourceButton", "hasSources"}},
    };
    // switched while the widget is open, as on the remote: the widget follows
    s_config->setProperty(names.value(button).first, on);
    for (const auto& name : names) {
        QCOMPARE(widget->property(name.second).toBool(), shown && name == names.value(button));
    }
    // the only button that can show decides about the row
    QCOMPARE(widget->property("controlsContainerHeight").toInt(), shown ? 80 : 0);
}

// The icons themselves, not only the properties behind them: a player with every feature keeps the row open, so a
// button whose `visible` no longer asks our switch would stay.
void testForkPageWidgets::mediaButtons_hideOneByOne() {
    addPlayer({QStringLiteral("shuffle"), QStringLiteral("repeat"), QStringLiteral("browse_media"),
               QStringLiteral("select_source")},
              QVariantMap{{QStringLiteral("source_list"), QStringList{QStringLiteral("HDMI 1")}}});
    QQuickItem* widget = create(QStringLiteral("entities/activity/MediaComponent.qml"),
                                {{QStringLiteral("entityId"), QStringLiteral("player")},
                                 {QStringLiteral("width"), 480},
                                 {QStringLiteral("height"), 600}});
    QVERIFY(widget);

    const QHash<QString, const char*> switches{{QStringLiteral("uc:shuffle"), "showShuffleButton"},
                                               {QStringLiteral("uc:repeat"), "showRepeatButton"},
                                               {QStringLiteral("uc:album-collection"), "showMediaBrowserButton"},
                                               {QStringLiteral("uc:grid-2"), "showMediaSourceButton"}};
    QHash<QString, QQuickItem*> icons;
    QList<QQuickItem*>          items = widget->childItems();
    while (!items.isEmpty()) {
        QQuickItem* item = items.takeFirst();
        items.append(item->childItems());
        const QString icon = item->property("icon").toString();
        if (switches.contains(icon)) {
            icons.insert(icon, item);
        }
    }
    QCOMPARE(icons.size(), switches.size());

    for (auto off = switches.cbegin(); off != switches.cend(); ++off) {
        s_config->setProperty(off.value(), false);
        for (auto icon = icons.cbegin(); icon != icons.cend(); ++icon) {
            QVERIFY2(icon.value()->isVisible() == (icon.key() != off.key()),
                     qPrintable(off.key() + QStringLiteral(" off: ") + icon.key()));
        }
        s_config->setProperty(off.value(), true);
        QCOMPARE(icons.value(off.key())->isVisible(), true);
    }
}

void testForkPageWidgets::mediaRow_givesItsHeightToTheArtwork() {
    addPlayer({QStringLiteral("shuffle"), QStringLiteral("repeat")}, QVariantMap());
    QQuickItem* widget = create(QStringLiteral("entities/activity/MediaComponent.qml"),
                                {{QStringLiteral("entityId"), QStringLiteral("player")},
                                 {QStringLiteral("width"), 480},
                                 {QStringLiteral("height"), 600}});
    QVERIFY(widget);
    const auto row = [widget]() { return widget->property("controlsContainerHeight").toInt(); };
    const double withRow = widget->property("mediaInfoHeight").toDouble();
    QCOMPARE(row(), 80);

    s_config->setProperty("showShuffleButton", false);
    QCOMPARE(row(), 80);  // repeat is still there
    s_config->setProperty("showRepeatButton", false);
    QCOMPARE(row(), 0);
    QCOMPARE(widget->property("mediaInfoHeight").toDouble(), withRow - 80);

    s_config->setProperty("showShuffleButton", true);
    QCOMPARE(row(), 80);
    widget->setProperty("showControls", false);  // the widget's own setting in the web configurator
    QCOMPARE(row(), 0);
    widget->setProperty("showControls", true);
    widget->setHeight(300);  // too low for the row
    QCOMPARE(row(), 0);
}

void testForkPageWidgets::touchSlider_takesThePlayerThatComesLate() {
    // as Page.qml's activity bar: the same placeholder, the same bindings
    QQmlComponent component(engine);
    component.setData("import QtQuick 2.15\n"
                      "import \"qrc:/components\" as Components\n"
                      "Item {\n"
                      "    id: bar\n"
                      "    property QtObject player: QtObject\n"
                      "    property var overlay: slider.contentItem\n"
                      "    onPlayerChanged: slider.entityObj = player\n"
                      "    Components.TouchSlider { id: slider; entityObj: bar.player; active: true }\n"
                      "}\n",
                      QUrl(QStringLiteral("qrc:/test/ActivityBar.qml")));
    QVERIFY2(!component.isError(), qPrintable(component.errorString()));
    auto* bar = qobject_cast<QQuickItem*>(component.create());
    QVERIFY(bar);
    bar->setParent(window->contentItem());
    bar->setParentItem(window->contentItem());

    auto* overlay = bar->property("overlay").value<QQuickItem*>();
    QVERIFY(overlay);
    QQuickItem* loader = nullptr;
    for (QQuickItem* child : overlay->childItems()) {
        if (QString::fromLatin1(child->metaObject()->className()) == QLatin1String("QQuickLoader")) {
            loader = child;
        }
    }
    QVERIFY(loader);
    const auto source = [loader]() { return loader->property("source").toUrl().fileName(); };
    QCOMPARE(source(), QString());  // the placeholder has no slider

    // a player from the entity list of the start, which comes without its features: they are asked for once
    auto* player = static_cast<MediaPlayer*>(addPlayer({}, QVariantMap()));
    bar->setProperty("player", QVariant::fromValue<QObject*>(player));
    QCOMPARE(source(), QString());
    QCOMPARE(EntityControllerStub::s_refreshed, QStringList{QStringLiteral("player")});

    player->updateFeatures<uc::ui::entity::MediaPlayerFeatures::Enum>({QStringLiteral("volume")});
    QCOMPARE(source(), QStringLiteral("TouchSliderVolume.qml"));
}

int main(int argc, char* argv[]) {
    // a build host has no OpenGL context for the offscreen platform
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    QGuiApplication     app(argc, argv);
    testForkPageWidgets test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_fork_page_widgets.moc"

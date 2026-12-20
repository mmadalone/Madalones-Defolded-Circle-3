// Copyright (c) 2026 madalone. Which voice assistant and which profile the Voice button starts.
// SPDX-License-Identifier: GPL-3.0-or-later

// The real voice screen (qrc:/components/VoiceOverlay.qml) with the app's real Activity and VoiceAssistant classes.
// What is checked is the voice_start command the assistant would send to the core: its entity and its profile_id.
//
// Regression (upstream's, up to their v0.89.0): an activity without a voice assistant of its own hands over an empty
// assistant. The overlay took the assistant from the voice settings and kept the profile handed over: none, so that Home
// Assistant answered with its preferred assistant and not with the profile chosen on the remote, or the one left over
// from an assistant the activity once had.
//
// The rule (VoiceOverlay.qml, start()): a profile only counts together with its assistant. No assistant handed over:
// both from the voice settings. One handed over: that one, with the profile handed over, also when that is none.
//
// The two places that start a question, Activity.qml (inside an activity) and main.qml (everywhere else), need much
// more of the app than this. Their start lines are run as text and looked up in the files: if a merge changes one, this
// test says so.

#include <QFile>
#include <QHash>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "hardware/hardwareModel.h"
#include "ui/colors.h"
#include "ui/entity/activity.h"
#include "ui/entity/voiceAssistant.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::InputController;
using uc::ui::entity::Activity;
using uc::ui::entity::VoiceAssistant;

namespace {

const QString kChosen = QStringLiteral("hass.main.assist");
const QString kOther = QStringLiteral("other.main.assist");
const QString kActivityLine =
    QStringLiteral("voice.start(entityObj.voiceAssistantEntityId, entityObj.voiceAssistantProfileId);");
const QString kMainLine = QStringLiteral("voice.start(Config.voiceAssistantId, Config.voiceAssistantProfileId);");

class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(bool keyNavigationActive READ no CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ ten CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ ten CONSTANT)

 public:
    UiStub() : m_input(uc::hw::HardwareModel::DEV) {}
    QObject* inputController() { return &m_input; }
    bool     no() const { return false; }
    int      ten() const { return 10; }

    Q_INVOKABLE void setTimeOut(int, const QJSValue&) {}

 private:
    InputController m_input;
};

// the voice settings of the remote (src/config/config.h)
class ConfigStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString voiceAssistantId MEMBER assistant NOTIFY changed)
    Q_PROPERTY(QString voiceAssistantProfileId MEMBER profile NOTIFY changed)
    Q_PROPERTY(bool voiceAssistantSpeechResponse MEMBER speech NOTIFY changed)
    Q_PROPERTY(bool micEnabled MEMBER mic NOTIFY changed)

 public:
    QString assistant;
    QString profile;
    bool    speech = false;
    bool    mic = true;

 signals:
    void changed();
};

class VoiceStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE int  getSessionId() { return 7; }
    Q_INVOKABLE void playSpeechResponse(const QString&, const QString&) {}
    Q_INVOKABLE void stopSpeechResponse() {}
};

class EntityControllerStub : public QObject {
    Q_OBJECT

 public:
    static QHash<QString, QObject*> s_entities;

    Q_INVOKABLE QObject* get(const QString& id) { return s_entities.value(id); }
    Q_INVOKABLE void     cancelPendingVoiceStart(const QString&, int) {}
};
QHash<QString, QObject*> EntityControllerStub::s_entities;

class SoundEffectsStub : public QObject {
    Q_OBJECT

 public:
    enum SoundEffect { Click, Confirm, Error };
    Q_ENUM(SoundEffect)
    Q_INVOKABLE void play(int) {}
};

class HapticStub : public QObject {
    Q_OBJECT

 public:
    enum Effects { Click, Buzz, Error, Bump };
    Q_ENUM(Effects)
    Q_INVOKABLE void play(int) {}
};

template <typename T>
QObject* singleton(QQmlEngine*, QJSEngine*) {
    return new T;
}

ConfigStub* config = nullptr;

QObject* configInstance(QQmlEngine*, QJSEngine*) {
    QQmlEngine::setObjectOwnership(config, QQmlEngine::CppOwnership);
    return config;
}

QVariantMap profile(const QString& id, const QString& name) {
    return {{QStringLiteral("id"), id},
            {QStringLiteral("name"), name},
            {QStringLiteral("language"), QStringLiteral("en")},
            {QStringLiteral("features"), QStringList()}};
}

// the options of an activity as the core sends them; an empty assistant: no target, as for the owner's activities
QVariantMap activityOptions(const QString& assistant, const QString& profileId) {
    QVariantMap voice;
    if (!assistant.isEmpty()) {
        QVariantMap target{{QStringLiteral("entity_id"), assistant}};
        if (!profileId.isEmpty()) {
            target.insert(QStringLiteral("profile_id"), profileId);
        }
        voice.insert(QStringLiteral("target"), target);
    }
    return {{QStringLiteral("voice_assistant"), voice}};
}

}  // namespace

class testVoiceProfile : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void insideAnActivity_data();
    void insideAnActivity();
    void anActivityThatLostItsAssistant();
    void anActivityWithoutVoiceOptions();
    void outsideAnActivity_data();
    void outsideAnActivity();
    void twoQuestionsInARow();
    void nothingStarts_data();
    void nothingStarts();

 private:
    Activity*       activity(const QVariantMap& options);
    VoiceAssistant* assistant(const QString& id, const QVariantList& profiles);
    void            press(const char* where, QObject* entity = nullptr);
    QStringList     shownTexts() const;

    QQmlEngine*       engine = nullptr;
    QQuickWindow*     window = nullptr;
    QQuickItem*       host = nullptr;
    QObject*          entities = nullptr;  // the parent of a test's entities
    UiStub*           ui = nullptr;
    Colors            colors;
    Fonts             fonts;
    QString           startedEntity;  // of the one voice_start command
    QVariantMap       startedWith;
    int               starts = 0;
};

void testVoiceProfile::initTestCase() {
    qmlRegisterSingletonType<ConfigStub>("Config", 1, 0, "Config", &configInstance);
    qmlRegisterSingletonType<VoiceStub>("Voice", 1, 0, "Voice", &singleton<VoiceStub>);
    qmlRegisterSingletonType<EntityControllerStub>("Entity.Controller", 1, 0, "EntityController",
                                                   &singleton<EntityControllerStub>);
    qmlRegisterSingletonType<SoundEffectsStub>("SoundEffects", 1, 0, "SoundEffects", &singleton<SoundEffectsStub>);
    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &singleton<HapticStub>);
}

void testVoiceProfile::init() {
    // the file's only start of the voice assistant, a live line of its own
    const auto line = [](const QString& file, const QString& call) {
        QFile source(file);
        if (!source.open(QIODevice::ReadOnly)) {
            return false;
        }
        QStringList starts;
        for (const QString& text : QString::fromUtf8(source.readAll()).split(QLatin1Char('\n'))) {
            if (text.contains(QStringLiteral("voice.start("))) {
                starts.append(text.trimmed());
            }
        }
        return starts == QStringList{call};
    };
    QVERIFY2(line(QStringLiteral(":/components/entities/activity/deviceclass/Activity.qml"), kActivityLine),
             "Activity.qml no longer starts the voice assistant with the line this test runs");
    QVERIFY2(line(QStringLiteral(":/main.qml"), kMainLine),
             "main.qml no longer starts the voice assistant with the line this test runs");

    config = new ConfigStub;
    config->assistant = kChosen;
    config->profile = QStringLiteral("uc3");
    starts = 0;
    startedEntity.clear();
    startedWith.clear();
    entities = new QObject;
    assistant(kChosen, {profile(QStringLiteral("rick"), QStringLiteral("Rick")),
                        profile(QStringLiteral("uc3"), QStringLiteral("Rick - UC3"))});
    assistant(kOther, {profile(QStringLiteral("butler"), QStringLiteral("Butler"))});

    engine = new QQmlEngine;
    ui = new UiStub;
    engine->rootContext()->setContextProperty("ui", ui);
    engine->rootContext()->setContextProperty("colors", &colors);
    engine->rootContext()->setContextProperty("fonts", &fonts);
    window = new QQuickWindow;
    window->resize(480, 850);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));

    const QString qml = QStringLiteral(
                            "import QtQuick 2.15\n"
                            "import Config 1.0\n"
                            "import \"qrc:/components\" as Components\n"
                            "Item {\n"
                            "    width: 480; height: 850\n"
                            "    property QtObject overlay: voice\n"
                            "    Components.VoiceOverlay { id: voice; anchors.centerIn: parent }\n"
                            "    function inside(entityObj) { %1 }\n"
                            "    function outside(entityObj) { %2 }\n"
                            "}\n")
                            .arg(kActivityLine, kMainLine);
    QQmlComponent component(engine);
    component.setData(qml.toUtf8(), QUrl(QStringLiteral("qrc:/test/VoiceHost.qml")));
    host = qobject_cast<QQuickItem*>(component.create());
    QVERIFY2(host, qPrintable(component.errorString()));
    host->setParentItem(window->contentItem());
}

void testVoiceProfile::cleanup() {
    delete host;
    delete window;
    delete engine;
    delete ui;
    delete entities;
    delete config;
    host = nullptr;
    window = nullptr;
    engine = nullptr;
    ui = nullptr;
    entities = nullptr;
    config = nullptr;
    EntityControllerStub::s_entities.clear();
}

Activity* testVoiceProfile::activity(const QVariantMap& options) {
    return new Activity(QStringLiteral("uc.main.kodi"), {{QStringLiteral("en"), QStringLiteral("Kodi")}},
                        QStringLiteral("en"), QString(), QString(), QString(), {QStringLiteral("on_off")}, true,
                        {{QStringLiteral("state"), QStringLiteral("ON")}}, options, QStringLiteral("uc.main"),
                        entities);
}

VoiceAssistant* testVoiceProfile::assistant(const QString& id, const QVariantList& profiles) {
    auto* entity = new VoiceAssistant(id, {{QStringLiteral("en"), QStringLiteral("Assist")}}, QStringLiteral("en"),
                                      QString(), QString(), QString(), {}, true, {},
                                      {{QStringLiteral("profiles"), profiles}}, QStringLiteral("hass.main"), entities);
    connect(entity, &VoiceAssistant::command, this,
            [this](const QString& entityId, const QString& command, const QVariantMap& params) {
                if (command == QStringLiteral("voice_start")) {
                    starts++;
                    startedEntity = entityId;
                    startedWith = params;
                }
            });
    EntityControllerStub::s_entities.insert(id, entity);
    return entity;
}

void testVoiceProfile::press(const char* where, QObject* entity) {
    QVERIFY(QMetaObject::invokeMethod(host, where, Q_ARG(QVariant, QVariant::fromValue(entity))));
}

// every text on the voice screen
QStringList testVoiceProfile::shownTexts() const {
    QStringList texts;
    auto*       overlay = host->property("overlay").value<QObject*>();
    QList<QQuickItem*> items{overlay->property("contentItem").value<QQuickItem*>()};
    while (!items.isEmpty()) {
        QQuickItem* item = items.takeFirst();
        const QString text = item->property("text").toString();
        if (!text.isEmpty()) {
            texts.append(text);
        }
        items.append(item->childItems());
    }
    return texts;
}

void testVoiceProfile::insideAnActivity_data() {
    QTest::addColumn<QString>("ownAssistant");
    QTest::addColumn<QString>("ownProfile");
    QTest::addColumn<QString>("chosenProfile");
    QTest::addColumn<QString>("entity");
    QTest::addColumn<QString>("profileId");
    QTest::addColumn<QString>("shown");

    QTest::newRow("no assistant of its own: the chosen one with the chosen profile")
        << "" << "" << "uc3" << kChosen << "uc3" << "Rick - UC3";
    QTest::newRow("no assistant of its own, no profile chosen")
        << "" << "" << "" << kChosen << "" << "";
    QTest::newRow("its own assistant and profile") << kOther << "butler" << "uc3" << kOther << "butler" << "Butler";
    QTest::newRow("the chosen assistant with another profile")
        << kChosen << "rick" << "uc3" << kChosen << "rick" << "Rick";
    QTest::newRow("another assistant without a profile: not the chosen one's")
        << kOther << "" << "uc3" << kOther << "" << "";
    QTest::newRow("the chosen assistant without a profile: as the activity says")
        << kChosen << "" << "uc3" << kChosen << "" << "";
}

void testVoiceProfile::insideAnActivity() {
    QFETCH(QString, ownAssistant);
    QFETCH(QString, ownProfile);
    QFETCH(QString, chosenProfile);
    QFETCH(QString, entity);
    QFETCH(QString, profileId);
    QFETCH(QString, shown);
    config->profile = chosenProfile;

    press("inside", activity(activityOptions(ownAssistant, ownProfile)));

    QCOMPARE(starts, 1);
    QCOMPARE(startedEntity, entity);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), profileId);
    QCOMPARE(startedWith.contains(QStringLiteral("profile_id")), !profileId.isEmpty());
    QCOMPARE(startedWith.value(QStringLiteral("session_id")).toInt(), 7);

    // the voice screen names the assistant and, below it, the profile
    const QStringList texts = shownTexts();
    QVERIFY2(texts.contains(QStringLiteral("Assist")), qPrintable(texts.join(QLatin1Char('|'))));
    for (const QString& name : {QStringLiteral("Rick"), QStringLiteral("Rick - UC3"), QStringLiteral("Butler")}) {
        QVERIFY2(texts.contains(name) == (name == shown), qPrintable(texts.join(QLatin1Char('|'))));
    }
}

// Activity::updateVoiceAssistantConfig() clears the assistant and keeps the profile when the target is taken out of the
// activity (upstream's, left as it is): that left-over profile doesn't count
void testVoiceProfile::anActivityThatLostItsAssistant() {
    Activity* kodi = activity(activityOptions(kOther, QStringLiteral("butler")));
    QVERIFY(kodi->updateOptions(activityOptions(QString(), QString())));
    QCOMPARE(kodi->getVoiceAssistantEntityId(), QString());
    QCOMPARE(kodi->getVoiceAssistantProfileId(), QStringLiteral("butler"));  // the left-over this case is about

    press("inside", kodi);

    QCOMPARE(starts, 1);
    QCOMPARE(startedEntity, kChosen);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), QStringLiteral("uc3"));
}

// the core may leave the voice options out altogether
void testVoiceProfile::anActivityWithoutVoiceOptions() {
    press("inside", activity(QVariantMap()));

    QCOMPARE(starts, 1);
    QCOMPARE(startedEntity, kChosen);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), QStringLiteral("uc3"));
}

void testVoiceProfile::outsideAnActivity_data() {
    QTest::addColumn<QString>("chosenProfile");
    QTest::newRow("a profile chosen") << "uc3";
    QTest::newRow("no profile chosen") << "";
}

void testVoiceProfile::outsideAnActivity() {
    QFETCH(QString, chosenProfile);
    config->profile = chosenProfile;

    press("outside");

    QCOMPARE(starts, 1);
    QCOMPARE(startedEntity, kChosen);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), chosenProfile);
    QCOMPARE(startedWith.contains(QStringLiteral("profile_id")), !chosenProfile.isEmpty());
}

// the same voice screen, first for an activity with its own assistant, then for one without
void testVoiceProfile::twoQuestionsInARow() {
    press("inside", activity(activityOptions(kOther, QStringLiteral("butler"))));
    QCOMPARE(startedEntity, kOther);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), QStringLiteral("butler"));

    auto* overlay = host->property("overlay").value<QObject*>();
    QTRY_VERIFY(overlay->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(overlay, "close"));
    QTRY_VERIFY(!overlay->property("visible").toBool());

    press("inside", activity(activityOptions(QString(), QString())));
    QCOMPARE(starts, 2);
    QCOMPARE(startedEntity, kChosen);
    QCOMPARE(startedWith.value(QStringLiteral("profile_id")).toString(), QStringLiteral("uc3"));
}

void testVoiceProfile::nothingStarts_data() {
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<bool>("microphone");
    QTest::newRow("no assistant chosen") << "" << true;
    QTest::newRow("the microphone is off") << kChosen << false;
}

void testVoiceProfile::nothingStarts() {
    QFETCH(QString, chosen);
    QFETCH(bool, microphone);
    config->assistant = chosen;
    config->mic = microphone;

    press("inside", activity(activityOptions(QString(), QString())));
    press("outside");

    QCOMPARE(starts, 0);
    QCOMPARE(host->property("overlay").value<QObject*>()->property("visible").toBool(), false);
}

int main(int argc, char* argv[]) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    }
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    QGuiApplication  app(argc, argv);
    testVoiceProfile test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "test_voice_profile.moc"

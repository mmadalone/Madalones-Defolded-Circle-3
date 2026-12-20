// Copyright (c) 2026 madalone. Unit tests for the sounds inside the app (v1.7.0).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Up to v1.6.6 the sounds were files in the install bundle's config/ folder; releases v1.4.41 to v1.5.3 were published
// without them, and nothing noticed. Now they are in the app's resources, and SoundEffects gets ":/sounds" as its
// folder (uiController.cpp). Tested with the real class and the real resource file:
// - the four interface sounds and all twelve dock chimes are there, WAV files in stereo (the Remote 3's sound driver
//   refuses mono: "snd_pcm_hw_params_set_channels: err = -22");
// - each effect gets the qrc: address of its file: QUrl::fromLocalFile(":/sounds/...") would name a file on disk, which
//   does not exist;
// - a folder on disk (UC_SOUND_EFFECTS_PATH) still works as before.
// That Qt 5.15.19 plays a sound from a qrc: address is not tested here (a build host has no sound output).

#include <QFile>
#include <QSignalSpy>
#include <QSoundEffect>
#include <QTemporaryDir>
#include <QtTest>

#include "ui/soundEffects.h"

using uc::hw::HardwareModel;
using uc::ui::SoundEffects;

class testSounds : public QObject {
    Q_OBJECT

 private slots:
    void everyFileIsAStereoWave_data();
    void everyFileIsAStereoWave();
    void effectsUseTheSoundsInsideTheApp();
    void everyChimeVariantLoads();
    void aFolderOnDiskStaysAFile();

 private:
    static QStringList sources(const SoundEffects& effects);
};

QStringList testSounds::sources(const SoundEffects& effects) {
    QStringList urls;
    for (const QSoundEffect* effect : effects.findChildren<QSoundEffect*>()) {
        urls.append(effect->source().toString());
    }
    urls.sort();
    return urls;
}

void testSounds::everyFileIsAStereoWave_data() {
    QTest::addColumn<QString>("file");

    for (const char* name : {"click.wav", "click_lo.wav", "confirm.wav", "error.wav"}) {
        QTest::newRow(name) << QString::fromLatin1(name);
    }
    for (int variant = 1; variant <= 12; variant++) {
        const QString name = SoundEffects::chimeFileName(variant);
        QTest::addRow("chime %d, %s", variant, qPrintable(name)) << name;
    }
}

void testSounds::everyFileIsAStereoWave() {
    QFETCH(QString, file);

    QFile sound(QStringLiteral(":/sounds/") + file);
    QVERIFY2(sound.open(QIODevice::ReadOnly), "not in resources/qrc/fork-assets.qrc");
    const QByteArray header = sound.read(24);
    QCOMPARE(header.left(4), QByteArray("RIFF"));
    QCOMPARE(header.mid(8, 4), QByteArray("WAVE"));
    QCOMPARE(int(header.at(22)), 2);  // channels, little endian
}

void testSounds::effectsUseTheSoundsInsideTheApp() {
    SoundEffects effects(50, true, QStringLiteral(":/sounds"), HardwareModel::UCR3, nullptr, 3);
    effects.initialize();

    QVERIFY(effects.isAvailable());
    QCOMPARE(sources(effects),
             QStringList({QStringLiteral("qrc:/sounds/click.wav"), QStringLiteral("qrc:/sounds/click_lo.wav"),
                          QStringLiteral("qrc:/sounds/confirm.wav"), QStringLiteral("qrc:/sounds/error.wav"),
                          QStringLiteral("qrc:/sounds/zap_bell.wav")}));
}

void testSounds::everyChimeVariantLoads() {
    // off, so that choosing a chime does not preview it
    SoundEffects effects(50, false, QStringLiteral(":/sounds"), HardwareModel::UCR3, nullptr, 12);
    effects.initialize();

    for (int variant = 1; variant <= 12; variant++) {
        effects.setDockChimeVariant(variant);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);  // the chime before it
        const QString chime = QStringLiteral("qrc:/sounds/") + SoundEffects::chimeFileName(variant);
        const QStringList urls = sources(effects);
        QVERIFY2(urls.contains(chime), qPrintable(chime));
        QCOMPARE(urls.size(), 5);
    }
}

void testSounds::aFolderOnDiskStaysAFile() {
    QTemporaryDir dir;
    QVERIFY(QFile::copy(QStringLiteral(":/sounds/click.wav"), dir.filePath(QStringLiteral("click.wav"))));

    SoundEffects effects(50, true, dir.path(), HardwareModel::UCR3);
    effects.initialize();
    QCOMPARE(sources(effects), QStringList{QUrl::fromLocalFile(dir.filePath(QStringLiteral("click.wav"))).toString()});
}

QTEST_MAIN(testSounds)

#include "test_sounds.moc"

// Copyright (c) 2026 madalone. WiFi Diagnostics' counters on the REAL uc::hw::Wifi (src/system/wifi.cpp), built as
// upstream's test/hardware/test_wifi.cpp builds it: what "Reset counters" resets, and what it leaves alone (v1.6.6).
// It lives in this folder because this is the fork's own CMake test folder; upstream's test file stays as it is.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QSignalSpy>
#include <QtTest>

#include "core/core.h"
#include "system/wifi.h"
#include "ui/notification.h"

// an unreachable address: the socket connection attempt is asynchronous and never completes during a test
static const QString kTestUrl = QStringLiteral("ws://127.0.0.1:1/ws");

using uc::core::WifiEvent;
using uc::hw::Wifi;

class testWifiDiagnostics : public QObject {
    Q_OBJECT

 private slots:
    void atStartup_nothingCounted();
    void drops_areCounted();
    void reset_zeroesTheCountAndEmptiesTheHistory();
    void reset_keepsTheLastDrop();
    void reset_keepsTheSessionClock();
    void reset_isSaidOnThePage();
    void dropsAfterAReset_countFromOne();
};

void testWifiDiagnostics::atStartup_nothingCounted() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    QCOMPARE(wifi.getDisconnectCount(), 0);
    QCOMPARE(wifi.getDisconnectCountReset(), false);
    QCOMPARE(wifi.getSecondsSinceLastDisconnect(), qint64(-1));  // the page's "None since start-up"
    QCOMPARE(wifi.getRssiHistory().size(), 0);
}

void testWifiDiagnostics::drops_areCounted() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    QSignalSpy           counted(&wifi, &Wifi::disconnectCountChanged);
    emit api.wifiEventChanged(WifiEvent::Enum::CONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::CONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    QCOMPARE(wifi.getDisconnectCount(), 2);
    QCOMPARE(counted.count(), 2);
    QVERIFY(wifi.getSecondsSinceLastDisconnect() >= 0);
    QCOMPARE(wifi.getDisconnectCountReset(), false);
}

void testWifiDiagnostics::reset_zeroesTheCountAndEmptiesTheHistory() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::CONNECTED);
    QCOMPARE(wifi.getDisconnectCount(), 1);
    QSignalSpy counted(&wifi, &Wifi::disconnectCountChanged);
    QSignalSpy history(&wifi, &Wifi::rssiHistoryChanged);
    wifi.resetDiagnosticCounters();
    QCOMPARE(wifi.getDisconnectCount(), 0);
    QCOMPARE(wifi.getRssiHistory().size(), 0);
    QCOMPARE(counted.count(), 1);  // the page re-reads the count and its label
    QCOMPARE(history.count(), 1);  // the page redraws the graph
}

// Up to v1.6.5 a reset forgot the last drop: the page then read "None since start-up" although there had been one
void testWifiDiagnostics::reset_keepsTheLastDrop() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::CONNECTED);
    QVERIFY(wifi.getSecondsSinceLastDisconnect() >= 0);
    wifi.resetDiagnosticCounters();
    QVERIFY2(wifi.getSecondsSinceLastDisconnect() >= 0,
             "the reset forgot the last drop: the page would read \"None since start-up\"");
}

// Up to v1.6.5 a reset restarted "Current session" at 00:00:00 although the connection had not restarted. The
// session's length is waited for and compared on the clock the class itself reads; no duration is measured here.
void testWifiDiagnostics::reset_keepsTheSessionClock() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    emit api.wifiEventChanged(WifiEvent::Enum::CONNECTED);
    QTRY_VERIFY_WITH_TIMEOUT(wifi.getCurrentSessionDurationSec() >= 2, 30000);
    QSignalSpy stats(&wifi, &Wifi::connectionStatsChanged);
    wifi.resetDiagnosticCounters();
    QVERIFY2(wifi.getCurrentSessionDurationSec() >= 2,
             qPrintable(QStringLiteral("the reset restarted the session's clock: %1 s")
                            .arg(wifi.getCurrentSessionDurationSec())));
    QCOMPARE(stats.count(), 0);  // nothing about the connection changed
}

// The page's row reads "Drops since reset" once the count no longer covers the time since start-up
void testWifiDiagnostics::reset_isSaidOnThePage() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    const QMetaObject*   mo = wifi.metaObject();
    const QMetaProperty  p = mo->property(mo->indexOfProperty("disconnectCountReset"));
    QVERIFY2(p.isValid(), "QML reads Wifi.disconnectCountReset");
    QVERIFY(p.hasNotifySignal());
    QCOMPARE(p.notifySignal().name(), QByteArray("disconnectCountChanged"));
    QCOMPARE(p.read(&wifi).toBool(), false);
    wifi.resetDiagnosticCounters();
    QCOMPARE(p.read(&wifi).toBool(), true);
    // it stays so: later drops are drops since the reset
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    QCOMPARE(p.read(&wifi).toBool(), true);
}

void testWifiDiagnostics::dropsAfterAReset_countFromOne() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    wifi.resetDiagnosticCounters();
    emit api.wifiEventChanged(WifiEvent::Enum::DISCONNECTED);
    QCOMPARE(wifi.getDisconnectCount(), 1);
}

QTEST_GUILESS_MAIN(testWifiDiagnostics)

#include "test_wifi_diagnostics.moc"

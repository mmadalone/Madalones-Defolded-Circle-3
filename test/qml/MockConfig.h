// Copyright (c) 2026 madalone. Mock Config singleton for QML tests.
// Production Config (src/config/config.h) has 100+ Q_PROPERTYs. Mock has exactly the
// minimum the tested components read: the chips, Settings → User interface → Messages
// (MessagesSection.qml, Notification.qml), the touch slider gains (TouchSlider*.qml) and the global "Touch slider"
// switch (ChargingScreen.qml).
// Expand only when a future test needs more —
// pre-mirroring the full surface buys nothing.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <algorithm>

class MockConfig : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool showBatteryPercentage READ getShowBatteryPercentage WRITE setShowBatteryPercentage NOTIFY showBatteryPercentageChanged)

    // Settings → User interface → Messages (v1.6.3). Mirrors src/config/config.h: the NOTIFY signals carry the
    // value, the setters emit only on a change, and the two durations clamp to 1..30 s like production.
    Q_PROPERTY(bool showErrorPopups READ getShowErrorPopups WRITE setShowErrorPopups NOTIFY showErrorPopupsChanged)
    Q_PROPERTY(bool showErrorBanner READ getShowErrorBanner WRITE setShowErrorBanner NOTIFY showErrorBannerChanged)
    Q_PROPERTY(int errorBannerSec READ getErrorBannerSec WRITE setErrorBannerSec NOTIFY errorBannerSecChanged)
    Q_PROPERTY(bool showUnavailableBanners READ getShowUnavailableBanners WRITE setShowUnavailableBanners NOTIFY
                   showUnavailableBannersChanged)
    Q_PROPERTY(int otherBannerSec READ getOtherBannerSec WRITE setOtherBannerSec NOTIFY otherBannerSecChanged)

    // the touch slider overlays (TouchSlider*.qml) read how much of the range a full swipe covers;
    // constant here, at the production defaults (src/config/config.cpp)
    Q_PROPERTY(double touchSliderGainVolume READ touchSliderGainVolume CONSTANT)
    Q_PROPERTY(double touchSliderGainBrightness READ touchSliderGainBrightness CONSTANT)
    Q_PROPERTY(double touchSliderGainPosition READ touchSliderGainPosition CONSTANT)
    Q_PROPERTY(double touchSliderGainSeek READ touchSliderGainSeek CONSTANT)
    // Settings → Touch Slider → "Touch slider" (production default on)
    Q_PROPERTY(bool touchSliderEnabled READ getTouchSliderEnabled WRITE setTouchSliderEnabled NOTIFY
                   touchSliderEnabledChanged)

    // the other rows of Settings → User interface (tst_user_interface_page.qml loads the real Ui.qml); one NOTIFY
    // signal for all of them, where production has one each
    Q_PROPERTY(bool entityButtonFuncInverted MEMBER m_entityButtonFuncInverted NOTIFY uiRowChanged)
    Q_PROPERTY(bool showBatteryEveryWhere MEMBER m_showBatteryEveryWhere NOTIFY uiRowChanged)
    Q_PROPERTY(bool showWifiEveryWhere MEMBER m_showWifiEveryWhere NOTIFY uiRowChanged)
    Q_PROPERTY(bool enableActivityBar MEMBER m_enableActivityBar NOTIFY uiRowChanged)
    Q_PROPERTY(bool openActivityOnApiStart MEMBER m_openActivityOnApiStart NOTIFY uiRowChanged)
    Q_PROPERTY(bool fillMediaArtwork MEMBER m_fillMediaArtwork NOTIFY uiRowChanged)
    Q_PROPERTY(bool mediaCoverflowDefault MEMBER m_mediaCoverflowDefault NOTIFY uiRowChanged)
    Q_PROPERTY(bool shrinkPausedArtwork MEMBER m_shrinkPausedArtwork NOTIFY uiRowChanged)
    Q_PROPERTY(bool dimOffIcons MEMBER m_dimOffIcons NOTIFY uiRowChanged)
    Q_PROPERTY(bool showVolumeOverlay MEMBER m_showVolumeOverlay NOTIFY uiRowChanged)
    Q_PROPERTY(bool showShuffleButton MEMBER m_showShuffleButton NOTIFY uiRowChanged)
    Q_PROPERTY(bool showRepeatButton MEMBER m_showRepeatButton NOTIFY uiRowChanged)
    Q_PROPERTY(bool showMediaBrowserButton MEMBER m_showMediaBrowserButton NOTIFY uiRowChanged)
    Q_PROPERTY(bool showMediaSourceButton MEMBER m_showMediaSourceButton NOTIFY uiRowChanged)
    Q_PROPERTY(int selectionFillLevel MEMBER m_selectionFillLevel NOTIFY uiRowChanged)

 public:
    explicit MockConfig(QObject *parent = nullptr) : QObject(parent) {}

    double touchSliderGainVolume() const { return 0.4; }
    double touchSliderGainBrightness() const { return 1.2; }
    double touchSliderGainPosition() const { return 1.2; }
    double touchSliderGainSeek() const { return 1.0; }

    bool getTouchSliderEnabled() const { return m_touchSliderEnabled; }
    void setTouchSliderEnabled(bool v) {
        if (m_touchSliderEnabled == v) return;
        m_touchSliderEnabled = v;
        emit touchSliderEnabledChanged();
    }

    static constexpr int kBannerSecMin = 1;
    static constexpr int kBannerSecMax = 30;

    bool getShowBatteryPercentage() const { return m_showBatteryPercentage; }

    void setShowBatteryPercentage(bool v) {
        if (m_showBatteryPercentage == v) return;
        m_showBatteryPercentage = v;
        emit showBatteryPercentageChanged();
    }

    bool getShowErrorPopups() const { return m_showErrorPopups; }
    void setShowErrorPopups(bool v) {
        if (m_showErrorPopups == v) return;
        m_showErrorPopups = v;
        emit showErrorPopupsChanged(v);
    }

    bool getShowErrorBanner() const { return m_showErrorBanner; }
    void setShowErrorBanner(bool v) {
        if (m_showErrorBanner == v) return;
        m_showErrorBanner = v;
        emit showErrorBannerChanged(v);
    }

    int  getErrorBannerSec() const { return m_errorBannerSec; }
    void setErrorBannerSec(int seconds) {
        seconds = std::clamp(seconds, kBannerSecMin, kBannerSecMax);
        if (m_errorBannerSec == seconds) return;
        m_errorBannerSec = seconds;
        emit errorBannerSecChanged(seconds);
    }

    bool getShowUnavailableBanners() const { return m_showUnavailableBanners; }
    void setShowUnavailableBanners(bool v) {
        if (m_showUnavailableBanners == v) return;
        m_showUnavailableBanners = v;
        emit showUnavailableBannersChanged(v);
    }

    int  getOtherBannerSec() const { return m_otherBannerSec; }
    void setOtherBannerSec(int seconds) {
        seconds = std::clamp(seconds, kBannerSecMin, kBannerSecMax);
        if (m_otherBannerSec == seconds) return;
        m_otherBannerSec = seconds;
        emit otherBannerSecChanged(seconds);
    }

    // production defaults (src/config/config.cpp)
    Q_INVOKABLE void resetDefaults() {
        setShowBatteryPercentage(false);
        setShowErrorPopups(true);
        setShowErrorBanner(true);
        setErrorBannerSec(5);
        setShowUnavailableBanners(true);
        setOtherBannerSec(4);
        setTouchSliderEnabled(true);
        m_entityButtonFuncInverted = false;
        m_showBatteryEveryWhere = false;
        m_showWifiEveryWhere = true;
        m_enableActivityBar = true;
        m_openActivityOnApiStart = false;
        m_fillMediaArtwork = false;
        m_mediaCoverflowDefault = false;
        m_shrinkPausedArtwork = true;
        m_dimOffIcons = true;
        m_showVolumeOverlay = true;
        m_showShuffleButton = true;
        m_showRepeatButton = true;
        m_showMediaBrowserButton = true;
        m_showMediaSourceButton = true;
        m_selectionFillLevel = 3;
        emit uiRowChanged();
    }

 signals:
    void showBatteryPercentageChanged();
    void showErrorPopupsChanged(bool value);
    void showErrorBannerChanged(bool value);
    void errorBannerSecChanged(int seconds);
    void showUnavailableBannersChanged(bool value);
    void otherBannerSecChanged(int seconds);
    void touchSliderEnabledChanged();
    void uiRowChanged();

 private:
    bool m_showBatteryPercentage{false};
    bool m_showErrorPopups{true};
    bool m_showErrorBanner{true};
    int  m_errorBannerSec{5};
    bool m_showUnavailableBanners{true};
    int  m_otherBannerSec{4};
    bool m_touchSliderEnabled{true};
    bool m_entityButtonFuncInverted{false};
    bool m_showBatteryEveryWhere{false};
    bool m_showWifiEveryWhere{true};
    bool m_enableActivityBar{true};
    bool m_openActivityOnApiStart{false};
    bool m_fillMediaArtwork{false};
    bool m_mediaCoverflowDefault{false};
    bool m_shrinkPausedArtwork{true};
    bool m_dimOffIcons{true};
    bool m_showVolumeOverlay{true};
    bool m_showShuffleButton{true};
    bool m_showRepeatButton{true};
    bool m_showMediaBrowserButton{true};
    bool m_showMediaSourceButton{true};
    int  m_selectionFillLevel{3};
};

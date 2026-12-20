// Copyright (c) 2026 madalone. One-time corrections of stored screensaver settings.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>

namespace uc {
namespace ui {

/**
 * Stored screensaver settings are corrected once, when a release changes what a stored value means. ScreensaverConfig
 * runs migrateScreensaverSettings() on its settings file before it reads anything. madalone (v1.6.6).
 *
 * The revision the file is at is stored outside the "charging/" group: ScreensaverConfig::resetDefaults() removes that
 * whole group, and a reset must not make a correction run again (the values a user picks after a reset are his).
 */
constexpr int kScreensaverSettingsRevision = 2;

inline QString screensaverSettingsRevisionKey() {
    return QStringLiteral("screensaverMeta/settingsRevision");
}

/**
 * Brings the settings in @p settings up to kScreensaverSettingsRevision and stores that revision. Returns one line per
 * corrected value, for the log; an empty list when nothing had to change or the file was already at the revision.
 *
 * Revision 1 (v1.6.6): Matrix "Rotation speed" and "Trail bend".
 * Up to v1.6.5 MatrixRainItem skipped a value that equalled its own starting value, 50, which was also the default.
 * The rotation then ran at the rate of 30 %, and the bend of the rain without Rain layers at about the rate of 13 %;
 * Rain layers took the stored bend every tick, and every other stored value was applied. v1.6.6 applies every value,
 * and its defaults are 30 and 13. So that nobody's rain changes with that:
 *   - a stored speed of 50 becomes 30;
 *   - without Rain layers, a stored bend of 50 becomes 13;
 *   - with Rain layers, a bend that is not stored is written as 50 (what the layers showed with the old default).
 * Values that are not stored need nothing else: they follow the new defaults.
 *
 * Revision 2 (v1.7.1): Matrix "Touchbar speed".
 * Up to v1.7.0 the touch slider changed the Matrix speed only with "DPAD interactive" on as well, and the switch was
 * hidden while that was off. v1.7.1 asks "Touchbar speed" alone. So that a slide does not begin to change (and store)
 * the speed for a user who has DPAD interactive off, Touchbar speed is stored as off; they can switch it on.
 */
inline QStringList migrateScreensaverSettings(QSettings& settings) {
    QStringList corrected;
    const QString revisionKey = screensaverSettingsRevisionKey();
    const int     revision = settings.value(revisionKey, 0).toInt();
    if (revision >= kScreensaverSettingsRevision) {
        return corrected;
    }

    if (revision < 1) {
        const QString speedKey = QStringLiteral("charging/matrixAutoRotateSpeed");
        const QString bendKey = QStringLiteral("charging/matrixAutoRotateBend");
        const bool    layers = settings.value(QStringLiteral("charging/matrixLayersEnabled"), false).toBool();

        if (settings.contains(speedKey) && settings.value(speedKey).toInt() == 50) {
            settings.setValue(speedKey, 30);
            corrected << QStringLiteral("Rotation speed 50 -> 30 (the rate the rotation ran at)");
        }
        if (layers) {
            if (!settings.contains(bendKey)) {
                settings.setValue(bendKey, 50);
                corrected << QStringLiteral("Trail bend stored as 50 (what Rain layers showed)");
            }
        } else if (settings.contains(bendKey) && settings.value(bendKey).toInt() == 50) {
            settings.setValue(bendKey, 13);
            corrected << QStringLiteral("Trail bend 50 -> 13 (the rate the trails bent at)");
        }
    }

    if (revision < 2) {
        // both switches are on when nothing is stored (ScreensaverConfig's defaults)
        const QString touchbarKey = QStringLiteral("charging/matrixDpadTouchbarSpeed");
        const bool    dpad = settings.value(QStringLiteral("charging/matrixDpadEnabled"), true).toBool();

        if (!dpad && settings.value(touchbarKey, true).toBool()) {
            settings.setValue(touchbarKey, false);
            corrected << QStringLiteral("Touchbar speed stored as off (it did nothing with DPAD interactive off)");
        }
    }

    settings.setValue(revisionKey, kScreensaverSettingsRevision);
    return corrected;
}

}  // namespace ui
}  // namespace uc

// SPDX-License-Identifier: MIT
#pragma once

#include <windows.h>

#include "battery_info.h"

namespace binfo {

struct ThemePalette {
    bool isDark = false;

    COLORREF background = 0;
    COLORREF cardBg = 0;
    COLORREF subtleBg = 0;
    COLORREF border = 0;
    COLORREF divider = 0;

    COLORREF textPrimary = 0;
    COLORREF textSecondary = 0;
    COLORREF textMuted = 0;

    COLORREF buttonBg = 0;
    COLORREF buttonHover = 0;
    COLORREF buttonActive = 0;
    COLORREF buttonBorder = 0;

    COLORREF trackBg = 0;

    COLORREF accentBlue = 0;
    COLORREF accentBlueBg = 0;
    COLORREF goodGreen = 0;
    COLORREF goodGreenBg = 0;
    COLORREF fairAmber = 0;
    COLORREF fairAmberBg = 0;
    COLORREF poorOrange = 0;
    COLORREF poorOrangeBg = 0;
    COLORREF dangerRed = 0;
    COLORREF dangerRedBg = 0;
    COLORREF pausedTeal = 0;
    COLORREF pausedTealBg = 0;
};

inline bool IsSystemDarkMode() {
    DWORD value = 1; // 1 = Light, 0 = Dark
    DWORD size = sizeof(value);
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            0,
            KEY_READ,
            &hKey) == ERROR_SUCCESS) {
        RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, nullptr, reinterpret_cast<LPBYTE>(&value), &size);
        RegCloseKey(hKey);
    }
    return value == 0;
}

inline ThemePalette GetThemePalette(bool isDark) {
    ThemePalette p{};
    p.isDark = isDark;

    if (isDark) {
        p.background   = RGB(22, 24, 29);
        p.cardBg       = RGB(32, 36, 44);
        p.subtleBg     = RGB(40, 45, 56);
        p.border       = RGB(49, 55, 68);
        p.divider      = RGB(45, 51, 63);

        p.textPrimary   = RGB(243, 245, 248);
        p.textSecondary = RGB(158, 168, 185);
        p.textMuted     = RGB(112, 122, 140);

        p.buttonBg     = RGB(38, 43, 53);
        p.buttonHover  = RGB(50, 57, 71);
        p.buttonActive = RGB(62, 70, 86);
        p.buttonBorder = RGB(58, 65, 80);

        p.trackBg      = RGB(48, 54, 68);

        p.accentBlue   = RGB(96, 165, 250);
        p.accentBlueBg = RGB(30, 52, 84);
        p.goodGreen    = RGB(52, 211, 153);
        p.goodGreenBg  = RGB(21, 61, 49);
        p.fairAmber    = RGB(251, 191, 36);
        p.fairAmberBg  = RGB(68, 52, 20);
        p.poorOrange   = RGB(251, 146, 60);
        p.poorOrangeBg = RGB(72, 41, 22);
        p.dangerRed    = RGB(248, 113, 113);
        p.dangerRedBg  = RGB(74, 30, 34);
        p.pausedTeal   = RGB(45, 212, 191);
        p.pausedTealBg = RGB(20, 59, 58);
    } else {
        p.background   = RGB(243, 245, 249);
        p.cardBg       = RGB(255, 255, 255);
        p.subtleBg     = RGB(237, 241, 247);
        p.border       = RGB(220, 226, 236);
        p.divider      = RGB(232, 236, 243);

        p.textPrimary   = RGB(20, 25, 35);
        p.textSecondary = RGB(86, 97, 117);
        p.textMuted     = RGB(131, 143, 163);

        p.buttonBg     = RGB(255, 255, 255);
        p.buttonHover  = RGB(233, 239, 248);
        p.buttonActive = RGB(219, 228, 242);
        p.buttonBorder = RGB(208, 216, 230);

        p.trackBg      = RGB(227, 232, 240);

        p.accentBlue   = RGB(37, 99, 235);
        p.accentBlueBg = RGB(219, 234, 254);
        p.goodGreen    = RGB(5, 150, 105);
        p.goodGreenBg  = RGB(209, 250, 229);
        p.fairAmber    = RGB(217, 119, 6);
        p.fairAmberBg  = RGB(254, 243, 199);
        p.poorOrange   = RGB(234, 88, 12);
        p.poorOrangeBg = RGB(255, 237, 213);
        p.dangerRed    = RGB(220, 38, 38);
        p.dangerRedBg  = RGB(254, 226, 226);
        p.pausedTeal   = RGB(13, 148, 136);
        p.pausedTealBg = RGB(204, 251, 241);
    }

    return p;
}

inline COLORREF HealthColor(const ThemePalette& t, HealthGrade g) {
    switch (g) {
        case HealthGrade::Excellent:
        case HealthGrade::Good:    return t.goodGreen;
        case HealthGrade::Fair:    return t.fairAmber;
        case HealthGrade::Poor:    return t.poorOrange;
        case HealthGrade::Replace: return t.dangerRed;
        default:                   return t.textSecondary;
    }
}

inline COLORREF HealthBgColor(const ThemePalette& t, HealthGrade g) {
    switch (g) {
        case HealthGrade::Excellent:
        case HealthGrade::Good:    return t.goodGreenBg;
        case HealthGrade::Fair:    return t.fairAmberBg;
        case HealthGrade::Poor:    return t.poorOrangeBg;
        case HealthGrade::Replace: return t.dangerRedBg;
        default:                   return t.subtleBg;
    }
}

inline COLORREF StateColor(const ThemePalette& t, PowerStateKind kind) {
    switch (kind) {
        case PowerStateKind::Charging:    return t.accentBlue;
        case PowerStateKind::FullOnAc:    return t.goodGreen;
        case PowerStateKind::PausedOnAc:  return t.pausedTeal;
        case PowerStateKind::Critical:    return t.dangerRed;
        case PowerStateKind::Discharging: return t.textPrimary;
        default:                          return t.textSecondary;
    }
}

} // namespace binfo

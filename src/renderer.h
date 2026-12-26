// SPDX-License-Identifier: MIT
#pragma once

#include <windows.h>
#include <string>
#include <vector>

#include "battery_info.h"
#include "i18n.h"
#include "theme.h"

namespace binfo {

enum class UiControlId {
    None = 0,
    BtnRefresh,
    BtnCopy,
    BtnAutoToggle,
    BtnLanguage,
    BtnToggleDetails,
    TabBatteryBase = 100 // 100 + index
};

struct HitArea {
    UiControlId id = UiControlId::None;
    int param = 0;
    RECT rect{}; // Client physical pixels
};

struct UiState {
    SystemPowerSnapshot snapshot;
    Language language = Language::English;
    size_t selectedBattery = 0;
    bool autoRefresh = true;
    bool showDetails = true;
    bool copiedFeedback = false;

    UiControlId hoveredId = UiControlId::None;
    int hoveredParam = 0;
    UiControlId pressedId = UiControlId::None;
    int pressedParam = 0;
};

class UiRenderer {
public:
    static constexpr float LogicalWidth = 560.0f;

    UiRenderer() = default;
    ~UiRenderer();

    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;

    float CalculateLogicalHeight(const UiState& state) const;
    void Render(HDC targetDc, int clientW, int clientH, float dpiScale, const UiState& state, const ThemePalette& theme);
    bool HitTest(int x, int y, UiControlId& outId, int& outParam) const;
    bool GetControlRect(UiControlId id, int param, RECT& outRect) const;

private:
    struct FontSet {
        float dpiScale = 0.0f;
        std::wstring fontFace;
        HFONT title = nullptr;
        HFONT section = nullptr;
        HFONT label = nullptr;
        HFONT value = nullptr;
        HFONT smallText = nullptr;
        HFONT button = nullptr;
        HFONT heroNum = nullptr;
        HFONT cardNum = nullptr;
        HFONT powerNum = nullptr;

        void Release();
        void Ensure(float scale, const wchar_t* uiFontName);
    };

    FontSet fonts_;
    std::vector<HitArea> hitAreas_;
};

} // namespace binfo

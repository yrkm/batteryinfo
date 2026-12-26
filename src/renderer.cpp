// SPDX-License-Identifier: MIT
#include "renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace binfo {

namespace {

inline uint32_t ColorRefToBgrx(COLORREF c) {
    return ((c & 0x000000FFu) << 16) | (c & 0x0000FF00u) | ((c & 0x00FF0000u) >> 16);
}

inline void BlendBgrx(uint32_t& dst, uint32_t src, float alpha) {
    if (alpha <= 0.004f) return;
    if (alpha >= 0.996f) {
        dst = src;
        return;
    }
    const uint32_t a = static_cast<uint32_t>(alpha * 255.0f + 0.5f);
    const uint32_t inv = 255u - a;
    const uint32_t dr = (dst >> 16) & 0xFFu;
    const uint32_t dg = (dst >> 8) & 0xFFu;
    const uint32_t db = dst & 0xFFu;
    const uint32_t sr = (src >> 16) & 0xFFu;
    const uint32_t sg = (src >> 8) & 0xFFu;
    const uint32_t sb = src & 0xFFu;
    const uint32_t r = (sr * a + dr * inv + 127u) / 255u;
    const uint32_t g = (sg * a + dg * inv + 127u) / 255u;
    const uint32_t b = (sb * a + db * inv + 127u) / 255u;
    dst = (r << 16) | (g << 8) | b;
}

inline float Clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

struct Surface {
    HDC hdc = nullptr;
    uint32_t* pixels = nullptr;
    int width = 0;
    int height = 0;
    float scale = 1.0f;
    bool gdiDirty = false;

    void SyncBeforePixels() {
        if (gdiDirty) {
            GdiFlush();
            gdiDirty = false;
        }
    }

    void Clear(COLORREF color) {
        SyncBeforePixels();
        uint32_t c = ColorRefToBgrx(color);
        std::fill_n(pixels, static_cast<size_t>(width) * static_cast<size_t>(height), c);
    }

    void FillRectLogical(float lx, float ly, float lw, float lh, COLORREF color) {
        SyncBeforePixels();
        int x0 = std::max(0, static_cast<int>(std::lround(lx * scale)));
        int y0 = std::max(0, static_cast<int>(std::lround(ly * scale)));
        int x1 = std::min(width, static_cast<int>(std::lround((lx + lw) * scale)));
        int y1 = std::min(height, static_cast<int>(std::lround((ly + lh) * scale)));
        if (x0 >= x1 || y0 >= y1) return;
        uint32_t c = ColorRefToBgrx(color);
        for (int y = y0; y < y1; ++y) {
            std::fill_n(pixels + static_cast<size_t>(y) * width + x0, x1 - x0, c);
        }
    }

    void DrawHLineLogical(float lx1, float ly, float lx2, COLORREF color) {
        FillRectLogical(lx1, ly, lx2 - lx1, 1.0f / scale, color);
    }

    void DrawRoundedRectLogical(
        float lx, float ly, float lw, float lh, float lr,
        COLORREF fillColor, bool hasBorder, COLORREF borderColor, float logicalStrokeW = 1.0f) {
        SyncBeforePixels();
        const float x = lx * scale;
        const float y = ly * scale;
        const float w = lw * scale;
        const float h = lh * scale;
        const float r = std::min(lr * scale, std::min(w, h) * 0.5f);
        const float sw = hasBorder ? std::max(1.0f, logicalStrokeW * scale) : 0.0f;

        const int x0 = std::max(0, static_cast<int>(std::floor(x - 1.0f)));
        const int y0 = std::max(0, static_cast<int>(std::floor(y - 1.0f)));
        const int x1 = std::min(width, static_cast<int>(std::ceil(x + w + 1.0f)));
        const int y1 = std::min(height, static_cast<int>(std::ceil(y + h + 1.0f)));
        if (x0 >= x1 || y0 >= y1) return;

        const float cx = x + w * 0.5f;
        const float cy = y + h * 0.5f;
        const float hx = w * 0.5f;
        const float hy = h * 0.5f;
        const float bx = hx - r;
        const float by = hy - r;

        const uint32_t fillBgrx = ColorRefToBgrx(fillColor);
        const uint32_t borderBgrx = ColorRefToBgrx(borderColor);

        const int fastY0 = static_cast<int>(std::ceil(y + r + sw + 1.0f));
        const int fastY1 = static_cast<int>(std::floor(y + h - r - sw - 1.0f));
        const int fastX0 = std::max(x0, static_cast<int>(std::ceil(x + sw + 1.5f)));
        const int fastX1 = std::min(x1, static_cast<int>(std::floor(x + w - sw - 1.5f)));
        const bool canFastFill = (fastX0 < fastX1);

        auto shadePixel = [&](uint32_t& dst, float px, float py) {
            const float qx = std::fabs(px - cx) - bx;
            const float qy = std::fabs(py - cy) - by;
            const float ox = qx > 0.0f ? qx : 0.0f;
            const float oy = qy > 0.0f ? qy : 0.0f;
            const float inside = std::min(std::max(qx, qy), 0.0f);
            const float dist = std::sqrt(ox * ox + oy * oy) + inside - r;

            const float outerA = Clamp01(0.5f - dist);
            if (outerA <= 0.004f) return;

            if (!hasBorder) {
                BlendBgrx(dst, fillBgrx, outerA);
                return;
            }

            const float innerA = Clamp01(0.5f - (dist + sw));
            if (innerA >= 0.996f) {
                dst = fillBgrx;
            } else if (innerA <= 0.004f) {
                BlendBgrx(dst, borderBgrx, outerA);
            } else {
                const float borderA = outerA - innerA;
                const uint32_t fillR = (fillBgrx >> 16) & 0xFFu;
                const uint32_t fillG = (fillBgrx >> 8) & 0xFFu;
                const uint32_t fillB = fillBgrx & 0xFFu;
                const uint32_t brdR  = (borderBgrx >> 16) & 0xFFu;
                const uint32_t brdG  = (borderBgrx >> 8) & 0xFFu;
                const uint32_t brdB  = borderBgrx & 0xFFu;
                const float invOuter = 1.0f / outerA;
                const float wf = innerA * invOuter;
                const float wb = borderA * invOuter;
                const uint32_t mixR = static_cast<uint32_t>(fillR * wf + brdR * wb + 0.5f);
                const uint32_t mixG = static_cast<uint32_t>(fillG * wf + brdG * wb + 0.5f);
                const uint32_t mixB = static_cast<uint32_t>(fillB * wf + brdB * wb + 0.5f);
                BlendBgrx(dst, (mixR << 16) | (mixG << 8) | mixB, outerA);
            }
        };

        for (int py = y0; py < y1; ++py) {
            uint32_t* row = pixels + static_cast<size_t>(py) * width;
            const float fpy = static_cast<float>(py) + 0.5f;
            if (canFastFill && py >= fastY0 && py <= fastY1) {
                for (int px = x0; px < fastX0; ++px) {
                    shadePixel(row[px], static_cast<float>(px) + 0.5f, fpy);
                }
                std::fill_n(row + fastX0, fastX1 - fastX0, fillBgrx);
                for (int px = fastX1; px < x1; ++px) {
                    shadePixel(row[px], static_cast<float>(px) + 0.5f, fpy);
                }
            } else {
                for (int px = x0; px < x1; ++px) {
                    shadePixel(row[px], static_cast<float>(px) + 0.5f, fpy);
                }
            }
        }
    }

    void FillRoundedRect(float lx, float ly, float lw, float lh, float lr, COLORREF fill) {
        DrawRoundedRectLogical(lx, ly, lw, lh, lr, fill, false, 0, 0.0f);
    }

    void DrawCard(float lx, float ly, float lw, float lh, float lr, COLORREF fill, COLORREF border, float strokeW = 1.0f) {
        DrawRoundedRectLogical(lx, ly, lw, lh, lr, fill, true, border, strokeW);
    }

    void FillCircleLogical(float lx, float ly, float diameter, COLORREF fill) {
        DrawRoundedRectLogical(lx, ly, diameter, diameter, diameter * 0.5f, fill, false, 0, 0.0f);
    }

    void DrawProgressBar(float lx, float ly, float lw, float lh, double percent, COLORREF trackColor, COLORREF fillColor) {
        const float r = lh * 0.5f;
        FillRoundedRect(lx, ly, lw, lh, r, trackColor);
        const double clamped = std::clamp(percent, 0.0, 100.0);
        if (clamped > 0.5) {
            float fillW = std::max(lh, static_cast<float>(lw * (clamped / 100.0)));
            if (fillW > lw) fillW = lw;
            FillRoundedRect(lx, ly, fillW, lh, r, fillColor);
        }
    }

    float MeasureTextLogical(const std::wstring& text, HFONT font) {
        if (text.empty()) return 0.0f;
        HGDIOBJ oldFont = SelectObject(hdc, font);
        SIZE sz{};
        GetTextExtentPoint32W(hdc, text.c_str(), static_cast<int>(text.size()), &sz);
        SelectObject(hdc, oldFont);
        return static_cast<float>(sz.cx) / scale;
    }

    void DrawTextLogical(
        const std::wstring& text,
        HFONT font,
        COLORREF color,
        float lx, float ly, float lw, float lh,
        UINT alignFlags = DT_LEFT | DT_TOP) {
        if (text.empty()) return;
        HGDIOBJ oldFont = SelectObject(hdc, font);
        SetTextColor(hdc, color);
        RECT rc{
            static_cast<LONG>(std::lround(lx * scale)),
            static_cast<LONG>(std::lround(ly * scale)),
            static_cast<LONG>(std::lround((lx + lw) * scale)),
            static_cast<LONG>(std::lround((ly + lh) * scale))
        };
        DrawTextW(hdc, text.c_str(), static_cast<int>(text.size()), &rc,
            alignFlags | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(hdc, oldFont);
        gdiDirty = true;
    }

    void DrawPillBadge(
        const std::wstring& text,
        HFONT font,
        COLORREF textColor,
        COLORREF bgColor,
        float lx, float ly, float padX, float lh,
        float* outWidth = nullptr) {
        float tw = MeasureTextLogical(text, font);
        float w = tw + padX * 2.0f;
        FillRoundedRect(lx, ly, w, lh, lh * 0.5f, bgColor);
        DrawTextLogical(text, font, textColor, lx, ly, w, lh, DT_CENTER | DT_VCENTER);
        if (outWidth) *outWidth = w;
    }
};

HFONT CreateScaledFont(const wchar_t* faceName, float logicalPx, int weight, float dpiScale) {
    int height = -static_cast<int>(std::lround(logicalPx * dpiScale));
    return CreateFontW(
        height, 0, 0, 0,
        weight,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        faceName);
}

std::wstring FormatFixed1(double v) {
    wchar_t buf[32]{};
    _snwprintf_s(buf, _countof(buf), _TRUNCATE, L"%.1f", v);
    return buf;
}

std::wstring FormatFixed2(double v) {
    wchar_t buf[32]{};
    _snwprintf_s(buf, _countof(buf), _TRUNCATE, L"%.2f", v);
    return buf;
}

std::wstring FormatIntWithCommas(uint32_t value) {
    wchar_t raw[16]{};
    _snwprintf_s(raw, _countof(raw), _TRUNCATE, L"%u", value);
    std::wstring s(raw);
    std::wstring out;
    out.reserve(s.size() + 4);
    int count = 0;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        if (count > 0 && count % 3 == 0) out.push_back(L',');
        out.push_back(*it);
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

} // namespace

void UiRenderer::FontSet::Release() {
    auto del = [](HFONT& f) {
        if (f) {
            DeleteObject(f);
            f = nullptr;
        }
    };
    del(title);
    del(section);
    del(label);
    del(value);
    del(smallText);
    del(button);
    del(heroNum);
    del(cardNum);
    del(powerNum);
    dpiScale = 0.0f;
    fontFace.clear();
}

void UiRenderer::FontSet::Ensure(float scale, const wchar_t* uiFontName) {
    if (std::fabs(dpiScale - scale) < 0.001f && fontFace == uiFontName && title != nullptr) {
        return;
    }
    Release();
    dpiScale = scale;
    fontFace = uiFontName;
    const wchar_t* numFace = L"Segoe UI";

    title     = CreateScaledFont(uiFontName, 16.5f, FW_BOLD,     scale);
    section   = CreateScaledFont(uiFontName, 13.0f, FW_SEMIBOLD, scale);
    label     = CreateScaledFont(uiFontName, 12.0f, FW_NORMAL,   scale);
    value     = CreateScaledFont(uiFontName, 13.0f, FW_SEMIBOLD, scale);
    smallText = CreateScaledFont(uiFontName, 11.5f, FW_NORMAL,   scale);
    button    = CreateScaledFont(uiFontName, 12.0f, FW_SEMIBOLD, scale);
    heroNum   = CreateScaledFont(numFace,    38.0f, FW_BOLD,     scale);
    cardNum   = CreateScaledFont(numFace,    24.0f, FW_BOLD,     scale);
    powerNum  = CreateScaledFont(numFace,    21.0f, FW_BOLD,     scale);
}

UiRenderer::~UiRenderer() {
    fonts_.Release();
}

float UiRenderer::CalculateLogicalHeight(const UiState& state) const {
    constexpr float topPad = 16.0f;
    constexpr float headerH = 38.0f;
    constexpr float gap = 12.0f;
    constexpr float bottomPad = 18.0f;

    float y = topPad + headerH + gap;

    if (state.snapshot.batteries.empty()) {
        y += 168.0f + bottomPad;
        return y;
    }

    if (state.snapshot.batteries.size() > 1) {
        y += 32.0f + gap;
    }

    y += 154.0f + gap;
    y += 126.0f + gap;

    if (state.showDetails) {
        size_t idx = state.selectedBattery < state.snapshot.batteries.size() ? state.selectedBattery : 0;
        const auto& b = state.snapshot.batteries[idx];
        bool hasSpecialFlags = (!b.isRechargeable || b.isShortTerm || b.isRelativeCapacity);
        y += (hasSpecialFlags ? 186.0f : 158.0f) + bottomPad;
    } else {
        y += 42.0f + bottomPad;
    }

    return y;
}

void UiRenderer::Render(HDC targetDc, int clientW, int clientH, float dpiScale, const UiState& state, const ThemePalette& t) {
    hitAreas_.clear();
    if (clientW <= 0 || clientH <= 0 || clientW > 8192 || clientH > 8192) return;

    const auto& tr = GetStrings(state.language);
    fonts_.Ensure(dpiScale, tr.uiFontName);

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = clientW;
    bmi.bmiHeader.biHeight = -clientH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* rawBits = nullptr;
    HDC memDc = CreateCompatibleDC(targetDc);
    HBITMAP dib = CreateDIBSection(memDc, &bmi, DIB_RGB_COLORS, &rawBits, nullptr, 0);
    if (!dib || !rawBits) {
        if (dib) DeleteObject(dib);
        DeleteDC(memDc);
        return;
    }

    HGDIOBJ oldBmp = SelectObject(memDc, dib);
    SetBkMode(memDc, TRANSPARENT);

    Surface s{};
    s.hdc = memDc;
    s.pixels = static_cast<uint32_t*>(rawBits);
    s.width = clientW;
    s.height = clientH;
    s.scale = dpiScale;

    const float W = static_cast<float>(clientW) / dpiScale;
    const float padX = 20.0f;
    const float contentW = W - padX * 2.0f;

    auto registerHit = [&](UiControlId id, int param, float lx, float ly, float lw, float lh) {
        HitArea area{};
        area.id = id;
        area.param = param;
        area.rect.left   = static_cast<LONG>(std::floor(lx * dpiScale));
        area.rect.top    = static_cast<LONG>(std::floor(ly * dpiScale));
        area.rect.right  = static_cast<LONG>(std::ceil((lx + lw) * dpiScale));
        area.rect.bottom = static_cast<LONG>(std::ceil((ly + lh) * dpiScale));
        hitAreas_.push_back(area);
    };

    auto isHovered = [&](UiControlId id, int param = 0) {
        return state.hoveredId == id && state.hoveredParam == param;
    };
    auto isPressed = [&](UiControlId id, int param = 0) {
        return state.pressedId == id && state.pressedParam == param;
    };

    s.Clear(t.background);

    float y = 16.0f;
    wchar_t fmtBuf[160]{};

    // ============================================================
    // 1. Header bar
    // ============================================================
    {
        s.DrawCard(padX, y + 6.0f, 20.0f, 12.0f, 3.0f, t.goodGreenBg, t.goodGreen, 1.4f);
        s.FillRectLogical(padX + 3.0f, y + 9.0f, 11.0f, 6.0f, t.goodGreen);
        s.FillRectLogical(padX + 21.0f, y + 9.5f, 2.2f, 5.0f, t.goodGreen);

        s.DrawTextLogical(L"BatteryInfo", fonts_.title, t.textPrimary, padX + 30.0f, y + 0.0f, 140.0f, 22.0f);
        s.DrawTextLogical(std::wstring(tr.updatedPrefix) + state.snapshot.updatedTimeText, fonts_.smallText, t.textMuted, padX + 30.0f, y + 21.0f, 160.0f, 16.0f);

        auto drawHeaderButton = [&](UiControlId id, const std::wstring& label, float rightEdge, float minW, bool highlighted, COLORREF hiText, COLORREF hiBg) -> float {
            float btnW = std::max(minW, s.MeasureTextLogical(label, fonts_.button) + 20.0f);
            float bx = rightEdge - btnW;
            float by = y + 4.0f;
            float bh = 28.0f;

            COLORREF fill = highlighted ? hiBg : t.buttonBg;
            COLORREF border = highlighted ? hiText : t.buttonBorder;
            COLORREF textC = highlighted ? hiText : t.textPrimary;

            if (isPressed(id)) {
                fill = t.buttonActive;
            } else if (isHovered(id)) {
                fill = highlighted ? hiBg : t.buttonHover;
            }

            s.DrawCard(bx, by, btnW, bh, 7.0f, fill, border, 1.0f);
            s.DrawTextLogical(label, fonts_.button, textC, bx, by, btnW, bh, DT_CENTER | DT_VCENTER);
            registerHit(id, 0, bx, by, btnW, bh);
            return bx - 7.0f;
        };

        float rx = padX + contentW;
        rx = drawHeaderButton(UiControlId::BtnRefresh, tr.btnRefresh, rx, 58.0f, false, t.accentBlue, t.accentBlueBg);

        const wchar_t* copyText = state.copiedFeedback ? tr.btnCopied : tr.btnCopy;
        rx = drawHeaderButton(UiControlId::BtnCopy, copyText, rx, 62.0f, state.copiedFeedback, t.goodGreen, t.goodGreenBg);

        const wchar_t* autoText = state.autoRefresh ? tr.btnAutoOn : tr.btnAutoOff;
        rx = drawHeaderButton(UiControlId::BtnAutoToggle, autoText, rx, 72.0f, state.autoRefresh, t.accentBlue, t.accentBlueBg);

        std::wstring langLabel = std::wstring(tr.shortCode) + L" ▾";
        drawHeaderButton(UiControlId::BtnLanguage, langLabel, rx, 48.0f, false, t.accentBlue, t.accentBlueBg);

        y += 38.0f + 12.0f;
    }

    std::wstring planDisplay = state.snapshot.powerPlanName.empty() ? std::wstring(tr.unknown) : state.snapshot.powerPlanName;

    // ============================================================
    // No battery detected fallback
    // ============================================================
    if (state.snapshot.batteries.empty()) {
        s.DrawCard(padX, y, contentW, 168.0f, 12.0f, t.cardBg, t.border);

        s.DrawTextLogical(tr.noBatteryTitle, fonts_.title, t.textPrimary, padX + 20.0f, y + 22.0f, contentW - 40.0f, 26.0f);
        s.DrawTextLogical(tr.noBatteryDesc, fonts_.label, t.textSecondary, padX + 20.0f, y + 54.0f, contentW - 40.0f, 20.0f);

        s.DrawHLineLogical(padX + 20.0f, y + 90.0f, padX + contentW - 20.0f, t.divider);

        s.DrawTextLogical(tr.powerStatusLabel, fonts_.label, t.textMuted, padX + 20.0f, y + 104.0f, 130.0f, 18.0f);
        s.DrawTextLogical(
            state.snapshot.acLineOnline ? tr.acConnected : tr.unknown,
            fonts_.value,
            t.textPrimary,
            padX + 150.0f,
            y + 104.0f,
            contentW - 170.0f,
            18.0f);

        s.DrawTextLogical(tr.activePowerPlan, fonts_.label, t.textMuted, padX + 20.0f, y + 132.0f, 130.0f, 18.0f);
        s.DrawTextLogical(planDisplay, fonts_.value, t.textPrimary, padX + 150.0f, y + 132.0f, contentW - 170.0f, 18.0f);

        BitBlt(targetDc, 0, 0, clientW, clientH, memDc, 0, 0, SRCCOPY);
        SelectObject(memDc, oldBmp);
        DeleteObject(dib);
        DeleteDC(memDc);
        return;
    }

    size_t selIdx = state.selectedBattery < state.snapshot.batteries.size() ? state.selectedBattery : 0;
    const BatteryRecord& b = state.snapshot.batteries[selIdx];

    // ============================================================
    // 2. Multi-battery tabs (only when 2+ batteries exist)
    // ============================================================
    if (state.snapshot.batteries.size() > 1) {
        size_t count = state.snapshot.batteries.size();
        float tabGap = 8.0f;
        float tabW = (contentW - tabGap * static_cast<float>(count - 1)) / static_cast<float>(count);
        for (size_t i = 0; i < count; ++i) {
            const auto& item = state.snapshot.batteries[i];
            float tx = padX + static_cast<float>(i) * (tabW + tabGap);
            bool active = (i == selIdx);
            bool hovered = isHovered(UiControlId::TabBatteryBase, static_cast<int>(i));

            COLORREF fill = active ? t.accentBlueBg : (hovered ? t.buttonHover : t.cardBg);
            COLORREF border = active ? t.accentBlue : t.border;
            COLORREF textC = active ? t.accentBlue : t.textSecondary;

            s.DrawCard(tx, y, tabW, 32.0f, 8.0f, fill, border);

            _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.batteryTabFmt, i + 1);
            std::wstring tabLabel(fmtBuf);
            if (!item.deviceName.empty()) {
                tabLabel += L" (" + item.deviceName + L")";
            }
            s.DrawTextLogical(tabLabel, fonts_.button, textC, tx + 8.0f, y, tabW - 16.0f, 32.0f, DT_CENTER | DT_VCENTER);
            registerHit(UiControlId::TabBatteryBase, static_cast<int>(i), tx, y, tabW, 32.0f);
        }
        y += 32.0f + 12.0f;
    }

    // ============================================================
    // 3. Hero Card: Battery Health & Wear
    // ============================================================
    {
        constexpr float cardH = 154.0f;
        s.DrawCard(padX, y, contentW, cardH, 12.0f, t.cardBg, t.border);

        const float ix = padX + 18.0f;
        const float iw = contentW - 36.0f;

        s.DrawTextLogical(tr.healthSectionTitle, fonts_.section, t.textSecondary, ix, y + 14.0f, iw - 120.0f, 20.0f);

        if (b.hasHealth) {
            _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.wearBadgeFmt, b.wearPercent);
            std::wstring wearText(fmtBuf);
            COLORREF wearColor = HealthColor(t, b.healthGrade);
            COLORREF wearBg = HealthBgColor(t, b.healthGrade);
            float pillW = s.MeasureTextLogical(wearText, fonts_.button) + 20.0f;
            s.DrawPillBadge(wearText, fonts_.button, wearColor, wearBg, ix + iw - pillW, y + 12.0f, 10.0f, 22.0f);

            COLORREF hColor = HealthColor(t, b.healthGrade);
            COLORREF hBg = HealthBgColor(t, b.healthGrade);
            std::wstring pctText = FormatFixed1(b.healthPercent) + L"%";
            float pctW = s.MeasureTextLogical(pctText, fonts_.heroNum);
            s.DrawTextLogical(pctText, fonts_.heroNum, hColor, ix, y + 38.0f, pctW + 8.0f, 44.0f);

            s.DrawPillBadge(
                HealthGradeLabel(b.healthGrade, state.language),
                fonts_.button,
                hColor,
                hBg,
                ix + pctW + 12.0f,
                y + 51.0f,
                11.0f,
                24.0f);

            std::wstring lostStr;
            if (b.isRelativeCapacity) {
                if (b.lostCapacity > 0) {
                    _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.lostRelativeFmt, static_cast<long long>(b.lostCapacity));
                    lostStr = fmtBuf;
                } else {
                    lostStr = tr.noWearText;
                }
            } else if (b.lostCapacity > 0) {
                _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.lostCapacityFmt, static_cast<double>(b.lostCapacity) / 1000.0);
                lostStr = fmtBuf;
            } else {
                lostStr = tr.asNewText;
            }
            s.DrawTextLogical(lostStr, fonts_.label, t.textSecondary, ix + iw - 210.0f, y + 46.0f, 210.0f, 18.0f, DT_RIGHT | DT_TOP);

            std::wstring cycleStr;
            if (b.hasCycleCount) {
                std::wstring numStr = FormatIntWithCommas(b.cycleCount);
                _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.cycleCountFmt, numStr.c_str());
                cycleStr = fmtBuf;
            } else {
                cycleStr = tr.cycleUnknown;
            }
            s.DrawTextLogical(cycleStr, fonts_.value, t.textPrimary, ix + iw - 210.0f, y + 66.0f, 210.0f, 18.0f, DT_RIGHT | DT_TOP);

            s.DrawProgressBar(ix, y + 96.0f, iw, 12.0f, b.healthPercent, t.trackBg, hColor);

            std::wstring fullStr = FormatCapacityShort(b.fullChargedCapacity, b.isRelativeCapacity);
            std::wstring desStr = FormatCapacityShort(b.designedCapacity, b.isRelativeCapacity);
            _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.capSummaryFmt, fullStr.c_str(), desStr.c_str());
            s.DrawTextLogical(fmtBuf, fonts_.label, t.textPrimary, ix, y + 118.0f, iw - 145.0f, 20.0f);

            if (!b.isRelativeCapacity) {
                std::wstring capSub = FormatIntWithCommas(b.fullChargedCapacity) + L" / " + FormatIntWithCommas(b.designedCapacity) + L" mWh";
                s.DrawTextLogical(capSub, fonts_.smallText, t.textMuted, ix + iw - 150.0f, y + 119.0f, 150.0f, 18.0f, DT_RIGHT | DT_TOP);
            }
        } else {
            s.DrawTextLogical(tr.healthUnavailable, fonts_.cardNum, t.textMuted, ix, y + 46.0f, 200.0f, 36.0f);
            s.DrawProgressBar(ix, y + 96.0f, iw, 12.0f, 0.0, t.trackBg, t.textMuted);
            s.DrawTextLogical(tr.healthUnavailableDesc, fonts_.label, t.textSecondary, ix, y + 118.0f, iw, 20.0f);
        }

        y += cardH + 12.0f;
    }

    // ============================================================
    // 4. Two-Column Real-Time Cards (Charge / Power & Rate)
    // ============================================================
    {
        constexpr float cardH = 126.0f;
        constexpr float colGap = 12.0f;
        const float colW = (contentW - colGap) * 0.5f;

        // Left card: Current Charge
        {
            const float cx = padX;
            s.DrawCard(cx, y, colW, cardH, 12.0f, t.cardBg, t.border);

            const float ix = cx + 16.0f;
            const float iw = colW - 32.0f;

            s.DrawTextLogical(tr.chargeSectionTitle, fonts_.section, t.textSecondary, ix, y + 13.0f, iw, 18.0f);

            double dispPct = b.hasChargePercent ? b.chargePercent : (state.snapshot.osBatteryPercent >= 0 ? static_cast<double>(state.snapshot.osBatteryPercent) : 0.0);
            bool hasPct = b.hasChargePercent || state.snapshot.osBatteryPercent >= 0;

            COLORREF chargeBarColor = t.accentBlue;
            if (hasPct) {
                if (b.charging) {
                    chargeBarColor = t.accentBlue;
                } else if (dispPct <= 15.0) {
                    chargeBarColor = t.dangerRed;
                } else if (dispPct <= 30.0) {
                    chargeBarColor = t.fairAmber;
                } else {
                    chargeBarColor = t.goodGreen;
                }
            }

            std::wstring pctStr = hasPct ? (FormatFixed1(dispPct) + L"%") : L"--%";
            s.DrawTextLogical(pctStr, fonts_.cardNum, t.textPrimary, ix, y + 36.0f, 115.0f, 30.0f);

            if (b.hasCurrentCapacity) {
                std::wstring curCap = FormatCapacityShort(b.currentCapacity, b.isRelativeCapacity);
                s.DrawTextLogical(curCap, fonts_.value, t.textSecondary, ix + 105.0f, y + 45.0f, iw - 105.0f, 20.0f, DT_RIGHT | DT_TOP);
            }

            s.DrawProgressBar(ix, y + 76.0f, iw, 8.0f, hasPct ? dispPct : 0.0, t.trackBg, chargeBarColor);

            std::wstring timeInfo;
            if (b.hasEstimatedSeconds) {
                std::wstring dur = FormatDurationLocalized(b.estimatedSeconds, state.language);
                if (b.estimatedIsToFull) {
                    _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.estToFullFmt, dur.c_str());
                } else if (b.estimatedIsCalculated) {
                    _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.estRemainCalcFmt, dur.c_str());
                } else {
                    _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.estRemainFmt, dur.c_str());
                }
                timeInfo = fmtBuf;
            } else if (b.stateKind == PowerStateKind::FullOnAc) {
                timeInfo = tr.stateDescFull;
            } else if (b.stateKind == PowerStateKind::PausedOnAc) {
                timeInfo = tr.stateDescPaused;
            } else if (b.charging) {
                timeInfo = tr.stateDescChargingCalc;
            } else if (b.discharging) {
                timeInfo = tr.stateDescDischargingCalc;
            } else {
                timeInfo = tr.stateDescTimeUnknown;
            }
            s.DrawTextLogical(timeInfo, fonts_.smallText, t.textSecondary, ix, y + 94.0f, iw, 18.0f);
        }

        // Right card: Power & Rate
        {
            const float cx = padX + colW + colGap;
            s.DrawCard(cx, y, colW, cardH, 12.0f, t.cardBg, t.border);

            const float ix = cx + 16.0f;
            const float iw = colW - 32.0f;

            s.DrawTextLogical(tr.powerSectionTitle, fonts_.section, t.textSecondary, ix, y + 13.0f, iw - 74.0f, 18.0f);

            if (state.snapshot.batterySaverOn) {
                float sw = s.MeasureTextLogical(tr.batterySaverOn, fonts_.smallText) + 12.0f;
                s.DrawPillBadge(tr.batterySaverOn, fonts_.smallText, t.fairAmber, t.fairAmberBg, ix + iw - sw, y + 12.0f, 6.0f, 18.0f);
            }

            COLORREF stColor = StateColor(t, b.stateKind);
            s.FillCircleLogical(ix, y + 40.0f, 8.0f, stColor);
            s.DrawTextLogical(PowerStateLabel(b.stateKind, state.language), fonts_.value, stColor, ix + 14.0f, y + 35.0f, iw - 14.0f, 20.0f);

            std::wstring wattStr = L"0.0 W";
            std::wstring wattSub;
            if (b.hasRate) {
                double watts = std::abs(static_cast<double>(b.rateMw)) / 1000.0;
                if (b.rateMw > 0) {
                    wattStr = L"+" + FormatFixed1(watts) + L" W";
                    wattSub = tr.rateSubCharging;
                } else if (b.rateMw < 0) {
                    wattStr = L"-" + FormatFixed1(watts) + L" W";
                    wattSub = tr.rateSubDischarging;
                } else {
                    wattStr = L"0.0 W";
                    wattSub = tr.rateSubIdle;
                }
            } else {
                wattStr = L"-- W";
                wattSub = tr.rateSubUnknown;
            }
            s.DrawTextLogical(wattStr, fonts_.powerNum, t.textPrimary, ix, y + 60.0f, 124.0f, 28.0f);

            std::wstring ampStr = wattSub;
            if (b.hasCurrentAmps) {
                ampStr = FormatFixed2(b.currentAmps) + L" A";
            }
            s.DrawTextLogical(ampStr, fonts_.label, t.textSecondary, ix + 120.0f, y + 67.0f, iw - 120.0f, 18.0f, DT_RIGHT | DT_TOP);

            std::wstring voltStr;
            if (b.hasVoltage) {
                _snwprintf_s(fmtBuf, _countof(fmtBuf), _TRUNCATE, tr.voltageFmt, static_cast<double>(b.voltageMv) / 1000.0);
                voltStr = fmtBuf;
            } else {
                voltStr = tr.voltageUnknown;
            }
            s.DrawTextLogical(voltStr, fonts_.smallText, t.textSecondary, ix, y + 94.0f, 124.0f, 18.0f);

            if (b.hasRate && b.rateMw != 0) {
                std::wstring mwStr = FormatIntWithCommas(static_cast<uint32_t>(std::abs(b.rateMw))) + L" mW";
                s.DrawTextLogical(mwStr, fonts_.smallText, t.textMuted, ix + 118.0f, y + 94.0f, iw - 118.0f, 18.0f, DT_RIGHT | DT_TOP);
            }
        }

        y += cardH + 12.0f;
    }

    // ============================================================
    // 5. Details Card (Collapsible)
    // ============================================================
    {
        bool hasSpecialFlags = (!b.isRechargeable || b.isShortTerm || b.isRelativeCapacity);
        float cardH = state.showDetails ? (hasSpecialFlags ? 186.0f : 158.0f) : 42.0f;

        s.DrawCard(padX, y, contentW, cardH, 12.0f, t.cardBg, t.border);

        const float ix = padX + 18.0f;
        const float iw = contentW - 36.0f;

        bool headerHover = isHovered(UiControlId::BtnToggleDetails);
        if (headerHover) {
            s.FillRoundedRect(padX + 4.0f, y + 4.0f, contentW - 8.0f, 34.0f, 8.0f, t.subtleBg);
        }
        s.DrawTextLogical(tr.detailsSectionTitle, fonts_.section, t.textPrimary, ix, y + 11.0f, 160.0f, 20.0f);
        const wchar_t* toggleLabel = state.showDetails ? tr.detailsCollapse : tr.detailsExpand;
        s.DrawTextLogical(toggleLabel, fonts_.label, t.textSecondary, ix + iw - 120.0f, y + 11.0f, 120.0f, 20.0f, DT_RIGHT | DT_TOP);
        registerHit(UiControlId::BtnToggleDetails, 0, padX + 4.0f, y + 4.0f, contentW - 8.0f, 34.0f);

        if (state.showDetails) {
            s.DrawHLineLogical(ix, y + 41.0f, ix + iw, t.divider);

            const float halfW = (iw - 20.0f) * 0.5f;
            const float col1X = ix;
            const float col2X = ix + halfW + 20.0f;
            const float labelW = 92.0f;

            auto drawKV = [&](float x, float rowY, const wchar_t* k, const std::wstring& v, bool mutedVal = false) {
                s.DrawTextLogical(k, fonts_.smallText, t.textMuted, x, rowY, labelW, 18.0f);
                s.DrawTextLogical(v, fonts_.label, mutedVal ? t.textMuted : t.textPrimary, x + labelW, rowY - 0.5f, halfW - labelW, 19.0f, DT_RIGHT | DT_TOP);
            };

            float ry = y + 52.0f;
            constexpr float rowStep = 24.0f;

            drawKV(col1X, ry, tr.kvManufacturer, b.manufacturer.empty() ? std::wstring(tr.unknown) : b.manufacturer, b.manufacturer.empty());
            drawKV(col1X, ry + rowStep, tr.kvModel, b.deviceName.empty() ? std::wstring(tr.unknown) : b.deviceName, b.deviceName.empty());
            drawKV(col1X, ry + rowStep * 2, tr.kvChemistry, FormatChemistryDisplay(b.chemistryRaw, state.language), b.chemistryRaw.empty());
            drawKV(col1X, ry + rowStep * 3, tr.kvSerial, b.serialNumber.empty() ? std::wstring(tr.unknown) : b.serialNumber, b.serialNumber.empty());

            drawKV(col2X, ry, tr.kvPowerPlan, planDisplay, state.snapshot.powerPlanName.empty());

            std::wstring tempStr = b.hasTemperature
                ? (FormatFixed1(b.temperatureC) + L" °C")
                : std::wstring(tr.sensorUnsupported);
            drawKV(col2X, ry + rowStep, tr.kvTemperature, tempStr, !b.hasTemperature);

            drawKV(col2X, ry + rowStep * 2, tr.kvMfgDate, FormatManufactureDate(b, state.language), !b.hasManufactureDate);

            std::wstring alertStr = tr.unsupported;
            if (b.alertWarning > 0 || b.alertLow > 0) {
                alertStr = FormatCapacityShort(b.alertWarning, b.isRelativeCapacity) + L" / " +
                           FormatCapacityShort(b.alertLow, b.isRelativeCapacity);
            }
            drawKV(col2X, ry + rowStep * 3, tr.kvAlerts, alertStr, b.alertWarning == 0 && b.alertLow == 0);

            if (hasSpecialFlags) {
                float bx = ix;
                float by = ry + rowStep * 4 + 4.0f;
                if (b.isRelativeCapacity) {
                    float pw = 0;
                    s.DrawPillBadge(tr.badgeRelative, fonts_.smallText, t.fairAmber, t.fairAmberBg, bx, by, 8.0f, 20.0f, &pw);
                    bx += pw + 6.0f;
                }
                if (b.isShortTerm) {
                    float pw = 0;
                    s.DrawPillBadge(tr.badgeShortTerm, fonts_.smallText, t.accentBlue, t.accentBlueBg, bx, by, 8.0f, 20.0f, &pw);
                    bx += pw + 6.0f;
                }
                if (!b.isRechargeable) {
                    s.DrawPillBadge(tr.badgeNonRechargeable, fonts_.smallText, t.dangerRed, t.dangerRedBg, bx, by, 8.0f, 20.0f);
                }
            }
        }
    }

    BitBlt(targetDc, 0, 0, clientW, clientH, memDc, 0, 0, SRCCOPY);
    SelectObject(memDc, oldBmp);
    DeleteObject(dib);
    DeleteDC(memDc);
}

bool UiRenderer::HitTest(int x, int y, UiControlId& outId, int& outParam) const {
    POINT pt{x, y};
    for (const auto& area : hitAreas_) {
        if (PtInRect(&area.rect, pt)) {
            outId = area.id;
            outParam = area.param;
            return true;
        }
    }
    outId = UiControlId::None;
    outParam = 0;
    return false;
}

bool UiRenderer::GetControlRect(UiControlId id, int param, RECT& outRect) const {
    for (const auto& area : hitAreas_) {
        if (area.id == id && area.param == param) {
            outRect = area.rect;
            return true;
        }
    }
    return false;
}

} // namespace binfo

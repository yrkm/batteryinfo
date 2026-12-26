// SPDX-License-Identifier: MIT
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>

#include <cmath>
#include <string>

#include "battery_info.h"
#include "i18n.h"
#include "renderer.h"
#include "theme.h"

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif

namespace {

constexpr wchar_t kWindowClassName[] = L"BatteryInfoMainWindow";
constexpr UINT_PTR kTimerAutoRefresh = 1;
constexpr UINT_PTR kTimerCopyReset = 2;
constexpr UINT kRefreshIntervalMs = 3000;

struct AppContext {
    HWND hwnd = nullptr;
    UINT dpi = 96;
    binfo::UiState state;
    binfo::ThemePalette theme;
    binfo::UiRenderer renderer;
    bool mouseTracking = false;
};

float GetDpiScale(UINT dpi) {
    return static_cast<float>(dpi) / 96.0f;
}

void ApplyWindowTheme(HWND hwnd, const binfo::ThemePalette& theme) {
    BOOL darkVal = theme.isDark ? TRUE : FALSE;
    if (FAILED(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkVal, sizeof(darkVal)))) {
        DwmSetWindowAttribute(hwnd, 19, &darkVal, sizeof(darkVal));
    }
    COLORREF captionColor = theme.background;
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &captionColor, sizeof(captionColor));

    DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));
}

void FitWindowToContent(AppContext& app, bool centerOnScreen) {
    const float scale = GetDpiScale(app.dpi);
    const int clientW = static_cast<int>(std::round(binfo::UiRenderer::LogicalWidth * scale));
    const int clientH = static_cast<int>(std::round(app.renderer.CalculateLogicalHeight(app.state) * scale));

    RECT rc{0, 0, clientW, clientH};
    DWORD style = static_cast<DWORD>(GetWindowLongPtrW(app.hwnd, GWL_STYLE));
    DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(app.hwnd, GWL_EXSTYLE));

    using AdjustForDpiFn = BOOL(WINAPI*)(LPRECT, DWORD, BOOL, DWORD, UINT);
    static auto pAdjustForDpi = reinterpret_cast<AdjustForDpiFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi"));
    if (pAdjustForDpi) {
        pAdjustForDpi(&rc, style, FALSE, exStyle, app.dpi);
    } else {
        AdjustWindowRectEx(&rc, style, FALSE, exStyle);
    }

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;

    if (centerOnScreen) {
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        HMONITOR hMon = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTOPRIMARY);
        if (GetMonitorInfoW(hMon, &mi)) {
            int workW = mi.rcWork.right - mi.rcWork.left;
            int workH = mi.rcWork.bottom - mi.rcWork.top;
            int x = mi.rcWork.left + (workW - winW) / 2;
            int y = mi.rcWork.top + (workH - winH) / 2;
            SetWindowPos(app.hwnd, nullptr, x, y, winW, winH, SWP_NOZORDER | SWP_NOACTIVATE);
            return;
        }
    }

    SetWindowPos(app.hwnd, nullptr, 0, 0, winW, winH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

bool CopyTextToClipboard(HWND hwnd, const std::wstring& text) {
    if (!OpenClipboard(hwnd)) return false;
    if (!EmptyClipboard()) {
        CloseClipboard();
        return false;
    }
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }
    void* ptr = GlobalLock(hMem);
    if (!ptr) {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }
    memcpy(ptr, text.c_str(), bytes);
    GlobalUnlock(hMem);

    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }
    CloseClipboard();
    return true;
}

void RefreshData(AppContext& app, bool allowResize) {
    size_t prevCount = app.state.snapshot.batteries.size();
    app.state.snapshot = binfo::QuerySystemPowerSnapshot();
    if (app.state.selectedBattery >= app.state.snapshot.batteries.size()) {
        app.state.selectedBattery = 0;
    }
    if (allowResize && prevCount != app.state.snapshot.batteries.size()) {
        FitWindowToContent(app, false);
    }
    InvalidateRect(app.hwnd, nullptr, FALSE);
}

void TriggerCopy(AppContext& app) {
    std::wstring summary = binfo::BuildSummaryClipboardText(app.state.snapshot, app.state.selectedBattery, app.state.language);
    if (CopyTextToClipboard(app.hwnd, summary)) {
        app.state.copiedFeedback = true;
        SetTimer(app.hwnd, kTimerCopyReset, 1500, nullptr);
        InvalidateRect(app.hwnd, nullptr, FALSE);
    }
}

void ShowLanguageMenu(AppContext& app) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    const int langCount = static_cast<int>(binfo::Language::Count);
    for (int i = 0; i < langCount; ++i) {
        auto lang = static_cast<binfo::Language>(i);
        const auto& tr = binfo::GetStrings(lang);
        UINT flags = MF_STRING | (lang == app.state.language ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(hMenu, flags, static_cast<UINT_PTR>(i + 1), tr.nativeName);
    }

    POINT pt{};
    RECT btnRect{};
    if (app.renderer.GetControlRect(binfo::UiControlId::BtnLanguage, 0, btnRect)) {
        pt.x = btnRect.left;
        pt.y = btnRect.bottom + 2;
        ClientToScreen(app.hwnd, &pt);
    } else {
        GetCursorPos(&pt);
    }

    SetForegroundWindow(app.hwnd);
    UINT selected = TrackPopupMenuEx(
        hMenu,
        TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_NONOTIFY,
        pt.x,
        pt.y,
        app.hwnd,
        nullptr);
    DestroyMenu(hMenu);

    if (selected >= 1 && selected <= static_cast<UINT>(langCount)) {
        app.state.language = static_cast<binfo::Language>(selected - 1);
        InvalidateRect(app.hwnd, nullptr, FALSE);
    }
}

void ExecuteControl(AppContext& app, binfo::UiControlId id, int param) {
    switch (id) {
        case binfo::UiControlId::BtnRefresh:
            RefreshData(app, true);
            break;
        case binfo::UiControlId::BtnCopy:
            TriggerCopy(app);
            break;
        case binfo::UiControlId::BtnAutoToggle:
            app.state.autoRefresh = !app.state.autoRefresh;
            if (app.state.autoRefresh) {
                SetTimer(app.hwnd, kTimerAutoRefresh, kRefreshIntervalMs, nullptr);
            } else {
                KillTimer(app.hwnd, kTimerAutoRefresh);
            }
            InvalidateRect(app.hwnd, nullptr, FALSE);
            break;
        case binfo::UiControlId::BtnLanguage:
            ShowLanguageMenu(app);
            break;
        case binfo::UiControlId::BtnToggleDetails:
            app.state.showDetails = !app.state.showDetails;
            FitWindowToContent(app, false);
            InvalidateRect(app.hwnd, nullptr, FALSE);
            break;
        case binfo::UiControlId::TabBatteryBase:
            if (param >= 0 && static_cast<size_t>(param) < app.state.snapshot.batteries.size()) {
                app.state.selectedBattery = static_cast<size_t>(param);
                FitWindowToContent(app, false);
                InvalidateRect(app.hwnd, nullptr, FALSE);
            }
            break;
        default:
            break;
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* app = reinterpret_cast<AppContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = reinterpret_cast<AppContext*>(cs->lpCreateParams);
            app->hwnd = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            return TRUE;
        }

        case WM_CREATE: {
            using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
            static auto pGetDpiForWindow = reinterpret_cast<GetDpiForWindowFn>(
                GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
            app->dpi = pGetDpiForWindow ? pGetDpiForWindow(hwnd) : 96;

            app->theme = binfo::GetThemePalette(binfo::IsSystemDarkMode());
            ApplyWindowTheme(hwnd, app->theme);

            app->state.snapshot = binfo::QuerySystemPowerSnapshot();
            FitWindowToContent(*app, true);

            if (app->state.autoRefresh) {
                SetTimer(hwnd, kTimerAutoRefresh, kRefreshIntervalMs, nullptr);
            }
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            app->renderer.Render(
                hdc,
                rc.right - rc.left,
                rc.bottom - rc.top,
                GetDpiScale(app->dpi),
                app->state,
                app->theme);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!app->mouseTracking) {
                TRACKMOUSEEVENT tme{};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd;
                TrackMouseEvent(&tme);
                app->mouseTracking = true;
            }
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            binfo::UiControlId hitId = binfo::UiControlId::None;
            int hitParam = 0;
            app->renderer.HitTest(x, y, hitId, hitParam);
            if (hitId != app->state.hoveredId || hitParam != app->state.hoveredParam) {
                app->state.hoveredId = hitId;
                app->state.hoveredParam = hitParam;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSELEAVE: {
            app->mouseTracking = false;
            if (app->state.hoveredId != binfo::UiControlId::None || app->state.pressedId != binfo::UiControlId::None) {
                app->state.hoveredId = binfo::UiControlId::None;
                app->state.hoveredParam = 0;
                app->state.pressedId = binfo::UiControlId::None;
                app->state.pressedParam = 0;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT && app->state.hoveredId != binfo::UiControlId::None) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        }

        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            binfo::UiControlId hitId = binfo::UiControlId::None;
            int hitParam = 0;
            if (app->renderer.HitTest(x, y, hitId, hitParam)) {
                app->state.pressedId = hitId;
                app->state.pressedParam = hitParam;
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (app->state.pressedId != binfo::UiControlId::None) {
                ReleaseCapture();
                int x = GET_X_LPARAM(lParam);
                int y = GET_Y_LPARAM(lParam);
                binfo::UiControlId hitId = binfo::UiControlId::None;
                int hitParam = 0;
                app->renderer.HitTest(x, y, hitId, hitParam);

                auto pressedId = app->state.pressedId;
                int pressedParam = app->state.pressedParam;
                app->state.pressedId = binfo::UiControlId::None;
                app->state.pressedParam = 0;

                if (hitId == pressedId && hitParam == pressedParam) {
                    ExecuteControl(*app, hitId, hitParam);
                } else {
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }

        case WM_KEYDOWN: {
            if (wParam == VK_F5) {
                RefreshData(*app, true);
                return 0;
            }
            if (wParam == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                TriggerCopy(*app);
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
                return 0;
            }
            break;
        }

        case WM_TIMER: {
            if (wParam == kTimerAutoRefresh) {
                RefreshData(*app, true);
            } else if (wParam == kTimerCopyReset) {
                KillTimer(hwnd, kTimerCopyReset);
                app->state.copiedFeedback = false;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_POWERBROADCAST: {
            if (wParam == PBT_APMPOWERSTATUSCHANGE || wParam == PBT_APMRESUMEAUTOMATIC) {
                RefreshData(*app, true);
            }
            return TRUE;
        }

        case WM_SETTINGCHANGE: {
            if (lParam && wcscmp(reinterpret_cast<const wchar_t*>(lParam), L"ImmersiveColorSet") == 0) {
                bool isDark = binfo::IsSystemDarkMode();
                if (isDark != app->theme.isDark) {
                    app->theme = binfo::GetThemePalette(isDark);
                    ApplyWindowTheme(hwnd, app->theme);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }

        case WM_DPICHANGED: {
            app->dpi = HIWORD(wParam);
            auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(
                hwnd,
                nullptr,
                suggested->left,
                suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            FitWindowToContent(*app, false);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hwnd, kTimerAutoRefresh);
            KillTimer(hwnd, kTimerCopyReset);
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow) {
    // Prevent DLL preloading / hijacking from the executable's folder (e.g. Downloads)
    // before any delay-loaded system DLLs (setupapi, powrprof, dwmapi) are resolved.
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    wc.hIconSm = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&wc)) {
        return 1;
    }

    AppContext app{};
    if (!binfo::TryParseLanguageArg(lpCmdLine, app.state.language)) {
        app.state.language = binfo::DetectSystemLanguage();
    }

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    HWND hwnd = CreateWindowExW(
        0,
        kWindowClassName,
        L"BatteryInfo",
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        560,
        520,
        nullptr,
        nullptr,
        hInstance,
        &app);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

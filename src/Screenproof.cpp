#include "Screenproof.hpp"

#include <Geode/Geode.hpp>

#include <cstring>

using namespace geode::prelude;

namespace screenproof {

    bool isLayoutEnabled() {
        auto* mod = Mod::get();
        if (!mod) return false;
        return mod->getSettingValue<bool>("level.layoutmode");
    }

    bool isScreenproofEnabled() {
        auto* mod = Mod::get();
        if (!mod) return false;
        return mod->getSettingValue<bool>("screenproof.enabled");
    }

    bool isCaptureSafe() {
        auto* mod = Mod::get();
        if (!mod) return false;
        return mod->getSettingValue<bool>("screenproof.capture-safe");
    }

    bool isLayoutActive() {
        if (!isLayoutEnabled()) return false;
        // Capture-safe is the only guaranteed screenproof mode: when it is
        // on, layout is disabled everywhere (player + OBS both see normal).
        if (isScreenproofEnabled() && isCaptureSafe()) return false;
        return true;
    }

#if defined(GEODE_IS_WINDOWS) || defined(_WIN32)
    // ------------------------------------------------------------------
    // Experimental clean-feed window (second HWND).
    //
    // This demonstrates the "secondary window" mechanism discussed in
    // docs/SCREENPROOF.md: a separate HWND that OBS could Window-Capture
    // independently of the game window. It is a PLACEHOLDER, not a live
    // normal-level feed: rendering a second PlayLayer would require a
    // second scene graph / dual-pass renderer, which this mod does not
    // implement. The window therefore draws an explanatory message.
    // For a guaranteed clean capture, enable Capture-safe instead.
    // ------------------------------------------------------------------
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>

    namespace {
        HWND g_cleanFeedHwnd = nullptr;
        HINSTANCE g_cleanFeedInstance = nullptr;
        constexpr char kCleanFeedClass[] = "ScreenproofCleanFeed";
        constexpr char kCleanFeedTitle[] = "Screenproof Clean Feed (OBS Window Capture target)";

        LRESULT CALLBACK cleanFeedWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
            switch (msg) {
                case WM_PAINT: {
                    PAINTSTRUCT ps{};
                    HDC hdc = BeginPaint(hwnd, &ps);
                    RECT rc{};
                    GetClientRect(hwnd, &rc);
                    HBRUSH bg = CreateSolidBrush(RGB(20, 20, 28));
                    FillRect(hdc, &rc, bg);
                    DeleteObject(bg);
                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(235, 235, 240));
                    const char* lines[] = {
                        "Screenproof Clean Feed (experimental)",
                        "",
                        "This window is a second HWND for OBS Window Capture.",
                        "It does NOT render a live normal level: a single",
                        "PlayLayer / single HWND cannot show two world states.",
                        "",
                        "For guaranteed clean capture, enable",
                        "'Capture-safe' in Screenproof Layout Mode settings",
                        "(normal level everywhere, including locally).",
                        "",
                        "See docs/SCREENPROOF.md for the full architecture.",
                    };
                    int y = 24;
                    for (const char* line : lines) {
                        TextOutA(hdc, 20, y, line, static_cast<int>(strlen(line)));
                        y += 22;
                    }
                    EndPaint(hwnd, &ps);
                    return 0;
                }
                case WM_DESTROY:
                    PostQuitMessage(0);
                    return 0;
                default:
                    return DefWindowProcA(hwnd, msg, wParam, lParam);
            }
        }
    } // namespace

    void showCleanFeedWindow() {
        if (g_cleanFeedHwnd) {
            ShowWindow(g_cleanFeedHwnd, SW_SHOW);
            return;
        }
        if (!g_cleanFeedInstance) {
            g_cleanFeedInstance = GetModuleHandleA(nullptr);
        }
        WNDCLASSA wc{};
        wc.lpfnWndProc = cleanFeedWndProc;
        wc.hInstance = g_cleanFeedInstance;
        wc.lpszClassName = kCleanFeedClass;
        wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        RegisterClassA(&wc);

        g_cleanFeedHwnd = CreateWindowExA(
            0,
            kCleanFeedClass,
            kCleanFeedTitle,
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
            nullptr, nullptr, g_cleanFeedInstance, nullptr
        );
        if (!g_cleanFeedHwnd) {
            log::warn("Screenproof: failed to create clean-feed window (error {})", static_cast<int>(GetLastError()));
            return;
        }
        log::info("Screenproof: clean-feed window created (placeholder, not a live feed)");
    }

    void hideCleanFeedWindow() {
        if (g_cleanFeedHwnd) {
            DestroyWindow(g_cleanFeedHwnd);
            g_cleanFeedHwnd = nullptr;
        }
    }

#else
    void showCleanFeedWindow() {
        log::warn("Screenproof: clean-feed window is Windows-only");
    }
    void hideCleanFeedWindow() {}
#endif

    void refreshCleanFeedWindow() {
        auto* mod = Mod::get();
        if (!mod) return;
        if (mod->getSettingValue<bool>("screenproof.clean-feed-window")) {
            showCleanFeedWindow();
        } else {
            hideCleanFeedWindow();
        }
    }

} // namespace screenproof

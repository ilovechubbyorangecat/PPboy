#include "Screenproof.hpp"

#include <Geode/Geode.hpp>

#include <cstring>

// Win32 headers must be included at global scope, never inside a namespace.
#if defined(GEODE_IS_WINDOWS)
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <windows.h>

    #include <atomic>
    #include <thread>
#endif

using namespace geode::prelude;

#if defined(GEODE_IS_WINDOWS)
// ----------------------------------------------------------------------
// Experimental clean-feed window (second HWND).
//
// This demonstrates the "secondary window" mechanism discussed in
// docs/SCREENPROOF.md: a separate HWND that OBS could Window-Capture
// independently of the game window. It is a PLACEHOLDER, not a live
// normal-level feed: rendering a second PlayLayer would require a second
// scene graph / dual-pass renderer, which this mod does not implement.
// The window therefore draws an explanatory message.
// For a guaranteed clean capture, enable Capture-safe instead.
//
// The window is created and pumped on its own thread so it stays
// responsive without touching the Cocos2d main thread.
// ----------------------------------------------------------------------
namespace {

    constexpr char kCleanFeedClass[] = "ScreenproofCleanFeed";
    constexpr char kCleanFeedTitle[] = "Screenproof Clean Feed (OBS Window Capture target)";

    std::atomic<HWND> g_cleanFeedHwnd{nullptr};
    std::atomic<bool> g_cleanFeedRunning{false};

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
                    "This window is a second HWND you can pick as an",
                    "OBS Window Capture source.",
                    "",
                    "It does NOT render a live normal level: one",
                    "PlayLayer / one HWND cannot present two different",
                    "world states at the same time.",
                    "",
                    "For a guaranteed clean capture, enable",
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
            case WM_CLOSE:
                // Hide but keep the HWND, so OBS never loses its Window
                // Capture source when the setting is toggled off and on.
                ShowWindow(hwnd, SW_HIDE);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcA(hwnd, msg, wParam, lParam);
        }
    }

    void cleanFeedThreadMain(HINSTANCE instance) {
        WNDCLASSA wc{};
        wc.lpfnWndProc = cleanFeedWndProc;
        wc.hInstance = instance;
        wc.lpszClassName = kCleanFeedClass;
        wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        RegisterClassA(&wc);

        HWND hwnd = CreateWindowExA(
            0, kCleanFeedClass, kCleanFeedTitle,
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
            nullptr, nullptr, instance, nullptr
        );
        if (!hwnd) {
            log::warn("Screenproof: failed to create clean-feed window (error {})",
                      static_cast<int>(GetLastError()));
            g_cleanFeedRunning = false;
            return;
        }
        g_cleanFeedHwnd = hwnd;
        log::info("Screenproof: clean-feed window created (placeholder, not a live feed)");

        // Runs until the window is actually destroyed (WM_DESTROY).
        MSG msg{};
        while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        DestroyWindow(hwnd);
        g_cleanFeedHwnd = nullptr;
        UnregisterClassA(kCleanFeedClass, instance);
        g_cleanFeedRunning = false;
    }

} // namespace
#endif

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

#if defined(GEODE_IS_WINDOWS)
    void showCleanFeedWindow() {
        if (auto* hwnd = g_cleanFeedHwnd.load()) {
            ShowWindow(hwnd, SW_SHOW);
            return;
        }
        if (g_cleanFeedRunning.exchange(true)) {
            // Thread still alive (window just hidden) or still starting up.
            return;
        }
        std::thread([] {
            cleanFeedThreadMain(GetModuleHandleA(nullptr));
        }).detach();
    }

    void hideCleanFeedWindow() {
        // The window lives on its own thread, so post WM_CLOSE, which this
        // window handles as "hide but keep the HWND".
        if (auto* hwnd = g_cleanFeedHwnd.load()) {
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
        }
    }
#else
    void showCleanFeedWindow() {
        log::warn("Screenproof: the clean-feed window is Windows-only (placeholder API)");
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

#pragma once

// Screenproof gating helpers.
//
// The baseline Layout Mode logic lives in LayoutMode.cpp and is preserved
// verbatim from the Eclipse/GDH reference. This header only exposes the
// Screenproof layer that decides whether that logic is active.
//
//   isLayoutActive() == layout enabled AND NOT (screenproof enabled AND
//   capture-safe). When false, every Layout Mode hook is a pass-through,
//   so the level renders normally — which is exactly what OBS/screen-share
//   captures. See docs/SCREENPROOF.md for why a true split-view
//   (player sees layout, OBS sees normal) is impossible in one PlayLayer
//   pass / one HWND.

namespace screenproof {

    // Raw settings (mod.json keys).
    bool isLayoutEnabled();
    bool isScreenproofEnabled();
    bool isCaptureSafe();

    // Effective state: layout hooks actually apply.
    bool isLayoutActive();

    // Cheat state: layout toggle on (effective) OR layout was active when
    // the current level loaded. Defined in LayoutMode.cpp because it needs
    // the PlayLayer Fields (m_hasLayoutMode). Completions while this is
    // true must not be submitted as normal completions.
    bool isCheating();

    // Experimental second-HWND clean-feed window (Windows only, no-op
    // elsewhere). See Screenproof.cpp / docs/SCREENPROOF.md.
    void showCleanFeedWindow();
    void hideCleanFeedWindow();
    void refreshCleanFeedWindow();

} // namespace screenproof

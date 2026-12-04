#include "Screenproof.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("==================================================");
    log::info("Screenproof Layout Mode loaded (indogamer777)");
    log::info("  Geode build target : {} / GD {}", "6.0.0", "2.2091");

    // Dump the resolved effective state so a "nothing happens" report can be
    // diagnosed from the log instead of guessed at. This is the first thing to
    // check: if Layout Mode reads false here, every layout hook is a no-op.
    auto* mod = Mod::get();
    if (!mod) {
        log::error("Screenproof: Mod::get() returned null, settings are unavailable");
    } else {
        bool layout   = mod->getSettingValue<bool>("level.layoutmode");
        bool spOn     = mod->getSettingValue<bool>("screenproof.enabled");
        bool capSafe  = mod->getSettingValue<bool>("screenproof.capture-safe");
        bool active   = screenproof::isLayoutActive();

        log::info("  Layout Mode setting: {}", layout ? "ON" : "OFF");
        log::info("  Screenproof enabled: {}", spOn ? "ON" : "OFF");
        log::info("  Capture-safe       : {}", capSafe ? "ON" : "OFF");
        log::info("  EFFECTIVE layout   : {}", active ? "ACTIVE" : "INACTIVE");
        if (!active) {
            log::warn("  -> layout hooks are bypassed. Enable 'Layout Mode' and make "
                      "sure Capture-safe is OFF.");
        }
    }
    log::info("==================================================");

    // Open/close the experimental clean-feed window to match the setting.
    screenproof::refreshCleanFeedWindow();

    // Geode requires the explicit value type here (the setting type is
    // deduced from it via SettingTypeForValueType<T>).
    listenForSettingChanges<bool>("screenproof.clean-feed-window", [](bool) {
        screenproof::refreshCleanFeedWindow();
    });

    listenForSettingChanges<bool>("level.layoutmode", [](bool value) {
        log::info("Screenproof: Layout Mode toggled {} (take full effect on next "
                  "level load)", value ? "ON" : "OFF");
        log::info("Screenproof: effective layout is now {}",
                  screenproof::isLayoutActive() ? "ACTIVE" : "INACTIVE");
    });

    listenForSettingChanges<bool>("screenproof.capture-safe", [](bool value) {
        log::info("Screenproof: capture-safe {} -> effective layout {}",
                  value ? "ON (normal level everywhere)" : "OFF",
                  screenproof::isLayoutActive() ? "ACTIVE" : "INACTIVE");
    });

    listenForSettingChanges<bool>("screenproof.enabled", [](bool value) {
        log::info("Screenproof: master switch {} -> effective layout {}",
                  value ? "ON" : "OFF",
                  screenproof::isLayoutActive() ? "ACTIVE" : "INACTIVE");
    });
}

$on_game(Loaded) {
    log::info("Screenproof: game loaded, keybind listener registered");

    // Quick toggle for streamers: press the bound key to flip Layout Mode.
    // Takes full effect on next level load (already-hidden objects stay
    // hidden until restart) — see docs/SCREENPROOF.md.
    listenForKeybindSettingPresses("screenproof.toggle-layout", [](Keybind const&, bool down, bool repeat, double) {
        if (!down || repeat) return;
        auto* mod = Mod::get();
        if (!mod) return;
        bool current = mod->getSettingValue<bool>("level.layoutmode");
        bool next = !current;
        // Geode's setSettingValue is `template <class T>` with the setting
        // type deduced from the value type, so only the value type may be given.
        mod->setSettingValue("level.layoutmode", next);
        log::info("Screenproof: keybind toggled Layout Mode {}", next ? "ON" : "OFF");
        Notification::create(
            next ? "Layout Mode ON (restart level for full effect)"
                 : "Layout Mode OFF (restart level for full effect)",
            next ? NotificationIcon::Warning : NotificationIcon::Info,
            3.0f
        )->show();
    });
}

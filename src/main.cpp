#include "Screenproof.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("Screenproof Layout Mode loaded (indogamer777)");

    // Open/close the experimental clean-feed window to match the setting.
    screenproof::refreshCleanFeedWindow();

    // Geode requires the explicit value type here (the setting type is
    // deduced from it via SettingTypeForValueType<T>).
    listenForSettingChanges<bool>("screenproof.clean-feed-window", [](bool) {
        screenproof::refreshCleanFeedWindow();
    });

    listenForSettingChanges<bool>("level.layoutmode", [](bool value) {
        log::info("Screenproof: Layout Mode toggled {}", value ? "ON" : "OFF");
    });

    listenForSettingChanges<bool>("screenproof.capture-safe", [](bool value) {
        log::info("Screenproof: capture-safe {}", value ? "ON (normal level everywhere)" : "OFF");
    });
}

$on_game(Loaded) {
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
        // type deduced from the value type, so only <bool> may be given.
        mod->setSettingValue("level.layoutmode", next);
        Notification::create(
            next ? "Layout Mode ON (restart level for full effect)"
                 : "Layout Mode OFF (restart level for full effect)",
            next ? NotificationIcon::Warning : NotificationIcon::Info,
            3.0f
        )->show();
    });
}

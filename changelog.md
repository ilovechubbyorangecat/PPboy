# Changelog

## 1.0.2

**Fixes "Layout Mode does nothing".**

- **Lowered the Geode requirement to 6.0.0.** `semverCompare` in Geode checks the major version for equality and requires the mod's minor to be `<=` the installed minor, so declaring `6.1.0` made the mod **refuse to load** on Geode 6.0.0 — which is the first release with 2.2091 support and the version most people are on. The mod now loads on 6.0.0 through 6.x.
- **Hooked `PlayLayer::updateColor`, not just `GJBaseGameLayer::updateColor`.** `PlayLayer` overrides it at its own address (win `0x510a20`) separate from the base (`0x32b610`), so a call made through a `PlayLayer*` never reached the base-only hook — the BG/G1/G2/Line/MG1/MG2 overrides could silently never apply. Both hooks now share one override routine.
- **Self-diagnosing.** The mod logs the resolved effective state on load (Layout Mode / Screenproof / Capture-safe / whether layout is actually ACTIVE) and logs the first time `addObject` and each `updateColor` hook is reached, so a "nothing happens" report can be diagnosed instead of guessed at.
- **Visible status toast.** Loading a level with the indicator on now always tells you why nothing changed, e.g. "Layout Mode is OFF — enable it in mod settings, then reload the level".

## 1.0.1

- **Geometry Dash 2.2091 support** (Geode 6.1.0). All hooks and bound members re-verified against the 2.2091 bindings: `PlayLayer::addObject` / `processCreateObjectsFromSetup`, `GameObject::addGlow`, `GJBaseGameLayer::updateColor` (11-arg signature), and every `GameObject` field the layout passes touch.
- **GitHub Actions CI** (`.github/workflows/main.yml`): builds Windows, macOS arm64 + x86_64, iOS, Android32 and Android64, then merges everything into one `.geode`. `sdk: given` follows `mod.json`, so retargeting is a manifest bump.
- Fixed `Mod::setSettingValue` call in the `F9` quick-toggle (Geode deduces the setting type from the value type; passing both template arguments failed to compile).
- Clean-feed window now runs its own Win32 message pump thread, so it actually paints instead of staying blank; toggling the setting keeps the same `HWND` so an OBS Window Capture source is not lost.
- `CMakeLists.txt` no longer pins `CMAKE_OSX_ARCHITECTURES`; CI builds `macm1` and `macintel` separately and lipos them.

## 1.0.0

- Initial release: standalone Geode port of the Eclipse/GDH Layout Mode reference (preserved `s_decoIDs`, `s_objectFilter`, `PlayLayer`/`GameObject`/`GJBaseGameLayer` hooks, BG/G1/G2/Line/MG1/MG2 overrides).
- Screenproof layer: Capture-safe gating (normal level everywhere), in-level indicator toast, experimental Windows clean-feed window placeholder, `F9` quick-toggle keybind.
- Full architecture/feasibility + legitimacy docs in `docs/SCREENPROOF.md`.

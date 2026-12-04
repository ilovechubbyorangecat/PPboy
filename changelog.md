# Changelog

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

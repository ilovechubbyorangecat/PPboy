# Screenproof Layout Mode

**Geode mod for Geometry Dash 2.2081** by **indogamer777**.

Layout Mode for local play with honest Screenproof capture-safe mode for
OBS / screen-share. **Cheat — completions with Layout Mode active do not
count as normal.** See [`docs/SCREENPROOF.md`](docs/SCREENPROOF.md) for the
full architecture, feasibility analysis, and legitimacy rules.

## What it does

- **Player's local view (Layout Mode ON, Capture-safe OFF):** shows the level
  in Layout Mode using the preserved Eclipse/GDH reference logic
  (`s_decoIDs`, `s_objectFilter`, `PlayLayer` / `GameObject` /
  `GJBaseGameLayer` hooks, BG/G1/G2/Line/MG1/MG2 color overrides).
- **OBS / screen-share view:** shows the **same** view as the player. A single
  `HWND` / single `PlayLayer` pass cannot show two different world states to
  a monitor and OBS. The only guaranteed screenproof mode is **Capture-safe**
  (normal level everywhere, including locally). See
  [`docs/SCREENPROOF.md`](docs/SCREENPROOF.md) §2–§4.

## Settings (Geode → Screenproof Layout Mode → ⚙️)

| Setting | Type | Default | Notes |
|---|---|---|---|
| Layout Mode (`level.layoutmode`) | bool | `false` | Master layout toggle. Full effect on next level load. Cheat. |
| Override BG / G1 / G2 / Line / MG1 / MG2 | bool | `true` | Per-channel color override switches (1000/1001/1009/1002/1013/1014). |
| Background / Ground 1 / Ground 2 / Line / Middleground 1 / Middleground 2 | rgb | `#287DFF` / `#0066FF` / `#0066FF` / `#FFFFFF` / `#287DFF` / `#287DFF` | Reference defaults `{40,125,255}` / `{0,102,255}` / `{0,102,255}` / `{255,255,255}` / `{40,125,255}` / `{40,125,255}`. |
| Screenproof enabled | bool | `true` | Master Screenproof switch. |
| Capture-safe | bool | `false` | **Guaranteed screenproof:** disables layout everywhere (normal level for player + OBS). |
| Show in-level indicator | bool | `true` | Toast on level load: layout (cheat) vs. capture-safe (normal). |
| Clean-feed window | bool | `false` | Experimental second `HWND` (Windows only). Placeholder, not a live feed. |
| Toggle Layout Mode (quick) | keybind | `F9` | Flips Layout Mode; restart level for full effect. |

## Usage

1. Install Geode, build/install this mod (below), restart GD.
2. **Local layout practice:** enable Layout Mode, keep Capture-safe off.
   OBS sees layout too — do not record/submit from this state.
3. **Recording / streaming a normal run:** enable Capture-safe (or disable
   Layout Mode), restart the level, verify the toast says
   "capture-safe (normal level)".
4. **Quick switch:** press `F9` (rebindable in settings) to flip Layout Mode,
   then restart the level.

## Build

Requirements: Geode SDK (see `mod.json` `"geode"`), CMake 3.21+, C++23
toolchain. Easiest via the Geode CLI:

```bash
geode sdk install
geode build
```

Or manually:

```bash
cmake -B build
cmake --build build --config RelWithDebInfo
```

The `.geode` package lands in `build/`; install it via Geode's in-game mod
loader (or `geode build` with a profile auto-installs to GD).

> If your SDK is newer (e.g. Geode 6.x), bump `"geode"` in `mod.json` to
> match `geode sdk version`. If `listenForKeybindSettingPresses` is not
> found in your SDK, delete the `$on_game(Loaded)` block in `src/main.cpp`
> and the `screenproof.toggle-layout` setting in `mod.json` — the mod works
> fine without the hotkey.

## Project layout

- `mod.json` — mod metadata + all toggle/color/Screenproof settings.
- `src/LayoutMode.cpp` — baseline Layout Mode logic (preserved verbatim).
- `src/Screenproof.{hpp,cpp}` — Screenproof gating + experimental clean-feed window.
- `src/main.cpp` — mod entry, setting listeners, quick-toggle keybind.
- `docs/SCREENPROOF.md` — architecture, feasibility, edge cases, legitimacy.
- `about.md` / `changelog.md` — Geode index pages.

## Credits

- Baseline Layout Mode logic: thanks toby for permission
  ([GDH layoutMode.cpp](https://github.com/TobyAdd/GDH/blob/main/src/layoutMode.cpp)).
- Mod author: indogamer777.

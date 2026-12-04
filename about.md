# Screenproof Layout Mode

Layout Mode for local play with honest Screenproof capture-safe mode for OBS / screen-share.

**Requires Geode 6.0.0+ on Geometry Dash 2.2091.**

**Author:** indogamer777

## What you get

- **Local Layout Mode** (preserved Eclipse/GDH reference logic): hides decoration via `s_decoIDs` / `s_objectFilter`, clears glow/HSV, and overrides BG / G1 / G2 / Line / MG1 / MG2 colors — all configurable in settings.
- **Screenproof Capture-safe:** disables Layout Mode everywhere so OBS / Discord / any capture sees the **normal, unmodified level**. This is the only guaranteed screenproof mode in a single render pass.
- **In-level indicator** + **quick-toggle keybind** (`F9`) so you always know what OBS is capturing.

## Important: what Screenproof cannot do

A single Geometry Dash window (`HWND`) / single `PlayLayer` pass **cannot** show two different world states to your monitor and to OBS at the same time. OBS Window Capture, Display Capture, Game Capture, and Discord share all read the same presented frames. This mod does not claim otherwise — see the full explanation in `docs/SCREENPROOF.md`.

- With Layout Mode on, **OBS sees layout too**.
- With Capture-safe on, **everyone sees the normal level** (including you).
- The experimental clean-feed window (Windows only) is a placeholder second `HWND`, not a live normal-level feed.

## Legitimacy

**Layout Mode is a cheat.** Completions made with Layout Mode active must not be submitted as normal completions (Demon List, leaderboards, verification). Capture-safe completions are normal runs. Practice checkpoints (object 44) stay visible in layout view, as in the reference. The level editor is unaffected.

## Usage

- Local layout practice: Layout Mode ON, Capture-safe OFF.
- Recording/streaming a normal run: Capture-safe ON (or Layout Mode OFF), restart the level, check the toast.
- Quick switch: `F9` to flip Layout Mode, then restart the level.

## Changelog

See `changelog.md`. 1.0.1 adds Geometry Dash 2.2091 / Geode 6.1.0 support and
GitHub Actions builds for Windows, macOS, iOS and Android.

Baseline Layout Mode logic thanks toby for permission ([GDH](https://github.com/TobyAdd/GDH/blob/main/src/layoutMode.cpp)).

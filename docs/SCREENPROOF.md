# Screenproof Layout Mode — Architecture, Feasibility & Legitimacy

**Mod:** Screenproof Layout Mode (`indogamer777.screenproof-layout-mode`)
**Author:** indogamer777
**Baseline Layout Mode logic:** preserved verbatim from the Eclipse/GDH reference
(thanks toby for permission: https://github.com/TobyAdd/GDH/blob/main/src/layoutMode.cpp).

This document answers the core question honestly:

> Can the player see **Layout Mode** locally while OBS / screen-share sees the
> **normal, unmodified level** — through a single Geometry Dash window?

**Short answer: not in a single unmodified `PlayLayer` render pass.** There is
one scene graph, one swapchain, one `HWND`, and one composited frame stream.
Every capture method (Window Capture, Display Capture, Game Capture, Discord
share, Windows Graphics Capture) reads that same stream. The hooks that
implement Layout Mode mutate the *only* scene graph, so every observer sees
the same mutated world.

This mod therefore ships the **only guaranteed screenproof mode** — *Capture-safe*
(normal level everywhere) — plus an experimental second-window placeholder and
a full explanation of what a true split-view would require.

---

## 1. What Layout Mode does (baseline, preserved)

The mod preserves the reference logic exactly:

- `s_decoIDs` — the large decoration/object-ID set (verbatim, including the
  out-of-order `3426, 2427, 3428` entry; do not "fix" it).
- `s_objectFilter` — IDs hidden at `PlayLayer::addObject` time (verbatim,
  including duplicates `899, 900, 32, 33`).
- `PlayLayer` hook (`LayoutModePLHook`):
  - `processCreateObjectsFromSetup()` records `m_hasLayoutMode` and (additive)
    shows the Screenproof toast.
  - `addObject()` hides `s_objectFilter` IDs, otherwise clears glow/HSV/color
    IDs, forces opacity 255, then calls the original.
- `GameObject` hook (`LayoutModeGOHook::addGlow`):
  - No-op in the editor (`!PlayLayer::get()`).
  - Hides decorations (except 44/38/749/747), `m_isNoTouch` objects, and any
    `s_decoIDs` member; otherwise unhides.
- `GJBaseGameLayer` hook (`LayoutModeGJBGLHook::updateColor`):
  - When `!m_isEditor`, overrides BG (1000), G1 (1001), Line (1002),
    G2 (1009), MG1 (1013), MG2 (1014) from settings, then calls the original.

Standalone-Geode adaptations (behavior-preserving, see `src/LayoutMode.cpp`
header): Eclipse `config::`/`gui::`/`$hack`/`ADD_HOOKS_DELEGATE` replaced by
`mod.json` settings + `Mod::get()->getSettingValue<...>()`, `gui::Color` by
`cocos2d::ccColor3B`, `utils::get<PlayLayer>()` by `PlayLayer::get()`, and
settings-gated `$modify` hooks that pass through when inactive.

## 2. Why a true split-view is impossible in one pass

### 2.1 One scene graph, one frame

Geometry Dash (Cocos2d) renders a single `PlayLayer` scene graph per frame to
a single backbuffer, then presents it. Layout Mode works by mutating that
graph (`m_isHide`, opacity, color channels). There is no per-observer graph:
the player, OBS, Discord, and the OS compositor all consume the *same*
presented frames. Mutating the graph for the player necessarily mutates it
for every capture source.

### 2.2 Capture methods all read the same surface

| Capture method | What it reads | Sees layout? |
|---|---|---|
| OBS **Window Capture** (Win32 `BitBlt` / DXGI / DWM) | The game `HWND` surface | Yes — same pixels as player |
| OBS **Display Capture** | The monitor / desktop composition | Yes |
| OBS **Game Capture** (D3D/OpenGL hook) | The game's presented frame | Yes — same frame stream |
| Discord screen-share (window or screen) | Window surface or display | Yes |
| Windows Graphics Capture / DXGI Desktop Duplication | Window or display surface | Yes |

None of these APIs provides a "second view" of the same window. They capture
*what was presented*, not *what the scene graph could have been*.

### 2.3 `SetWindowDisplayAffinity` does not help

`SetWindowDisplayAffinity(HWND, WDA_EXCLUDEFROMCAPTURE)` can *exclude* a
window from capture entirely (black / hidden in OBS). It cannot show
*different content* to the display vs. the capture. It is the opposite of
what Screenproof needs.

### 2.4 No reliable "is being captured" signal

There is no OS signal a Geode mod can poll to know "OBS is capturing right
now" and auto-switch views. OBS does not expose a per-window "captured"
flag to the target process, and Game Capture hooks the graphics API without
notifying the game. Any auto-detection would be heuristic (window focus,
process list, timing) and unreliable. This mod therefore does **not** claim
auto-detection; it gives the streamer explicit controls (Capture-safe +
quick-toggle keybind) and an in-level indicator.

## 3. What *would* be required for a true split-view

A genuine "player sees layout, OBS sees normal" needs **two world states**
and **two surfaces**. Options, in increasing complexity:

1. **Secondary window + second scene graph (what this mod stubs).**
   Create a second `HWND` with its own swapchain/context and a second
   `PlayLayer` instance (or a cloned scene graph) with layout hooks disabled.
   OBS Window-Captures the second window; the player plays in the first.
   Challenges: duplicating `PlayLayer` (player physics, triggers, particles,
   audio sync), keeping two simulations in lockstep, and handling level
   load/restart/death in both. This mod's `screenproof.clean-feed-window`
   creates the second `HWND` as a *placeholder* that draws an explanation —
   it does not render a live level, because the second simulation is not
   implemented. It exists to demonstrate the mechanism and to give OBS a
   stable Window Capture target for future work.

2. **Dual-pass / offscreen render (FBO) + OBS plugin.**
   Render the normal view to an offscreen framebuffer each frame (layout
   hooks off), then render the layout view to the backbuffer (hooks on).
   OBS would need a plugin (Game Capture filter, Spout/NDI sender, or a
   custom source) to read the FBO — stock OBS cannot see an FBO that is
   never presented. This requires hooking `CCDirector`'s draw, managing
   camera/viewport/state, and an OBS-side component. Out of scope for a
   Geode-only mod.

3. **Capture-aware present hook.**
   Hook `SwapBuffers`/`Present` and fork the frame stream. Still only one
   stream leaves the process; without an OBS plugin to consume the fork,
   nothing changes for the viewer. Also fragile across D3D/OpenGL backends
   and GD updates.

**Conclusion:** inside a single unmodified `PlayLayer` pass, the only honest
screenproof behavior is to disable layout everywhere (Capture-safe). Anything
else requires a second simulation/surface or an OBS plugin.

## 4. What this mod actually does (Screenproof layer)

`src/Screenproof.{hpp,cpp}` + `src/main.cpp` implement:

- **`screenproof.enabled`** (default on) — master switch for gating.
- **`screenproof.capture-safe`** (default off) — when on (and Screenproof
  enabled), `screenproof::isLayoutActive()` returns `false`, so all three
  hooks pass through and the level renders **normally for everyone**
  (player + OBS). This is the guaranteed screenproof mode.
- **`screenproof.show-indicator`** (default on) — toast on level load:
  "Layout Mode active (cheat) — OBS sees the same" vs.
  "Screenproof: capture-safe (normal level)".
- **`screenproof.clean-feed-window`** (default off, Windows only) —
  experimental second `HWND` placeholder (see §3.1). Not a live feed.
- **`screenproof.toggle-layout`** keybind (default `F9`, gameplay category) —
  flips `level.layoutmode` for quick switching between local layout play and
  capture-safe recording. **Takes full effect on next level load** (see §5).

Effective state: `isLayoutActive() = layout.enabled && !(screenproof.enabled && capture-safe)`.

## 5. Edge cases

- **Mid-level toggles do not retroactively change the level.** `addObject` /
  `addGlow` run at level setup; already-hidden objects stay hidden until
  restart. Color overrides apply on the next `updateColor` trigger. For
  recording, toggle *before* entering the level or restart after toggling.
- **Practice checkpoints (object 44).** The reference explicitly excludes 44
  (plus 38/749/747) from decoration-hiding so practice checkpoints stay
  visible in Layout Mode. Preserved verbatim. Practice completions never
  count as normal completions regardless of this mod.
- **Editor vs. `PlayLayer`.** `GameObject::addGlow` returns early when
  `!PlayLayer::get()`; `updateColor` checks `!m_isEditor`; `PlayLayer` hooks
  only run in `PlayLayer`. The level editor is unaffected.
- **Glow/particles.** `PlayLayer::addObject` sets `m_hasNoGlow = true` for
  non-filtered objects (verbatim). Glow rendering is suppressed for those
  objects in layout view; capture-safe restores normal glow.
- **Collision/physics.** `m_isHide` is visual only; hitboxes and physics are
  unchanged. Layout Mode changes *information*, not difficulty physics —
  which is why it is still a cheat for rating purposes (see §6).
- **Other mods.** Any mod hooking the same functions (other layout mods,
  GDH, color mods) composes by hook order. Disable conflicting layout mods
  when testing.
- **Platforms.** Capture-safe and layout work on Windows/macOS/Android/iOS.
  The clean-feed window is Windows-only (`GEODE_IS_WINDOWS`/`_WIN32` guard;
  no-op + warning elsewhere).
- **Performance.** `s_decoIDs`/`s_objectFilter` lookups are per-object at
  setup; negligible. The Win32 placeholder window is static GDI text.

## 6. Legitimacy: cheat / rating / leaderboard

- **Layout Mode is a cheat.** The reference marks it `markCheat()` and
  `isCheating()` returns true when the toggle is on *or* when layout was
  active at level load (`m_hasLayoutMode`). This mod preserves that semantic
  via `screenproof::isCheating()` (toggle-effective OR `m_hasLayoutMode`).
- **Do not submit completions made with Layout Mode active as normal
  completions** (Demon List, leaderboards, verification, etc.). Even though
  physics are unchanged, the visual information differs from a normal run.
- **Capture-safe completions** (layout disabled everywhere) are normal runs
  and may be submitted normally — the mod has no effect in that state.
- **Streaming disclosure.** If you stream with Layout Mode on, your viewers
  see layout (same as you). Do not present layout footage as normal gameplay.
  Use Capture-safe for any footage submitted as a normal completion, and
  keep the indicator on.
- **RobTop / Geode policy.** Geode mods are client-side and unofficial.
  RobTop does not officially support mods; community rating rules (not
  RobTop ToS alone) govern what counts as a legitimate completion. This mod
  documents the cheat status so users can comply.

## 7. Recommended workflows

- **Local layout practice:** Layout Mode ON, Capture-safe OFF. OBS sees
  layout too — do not record/submit from this state.
- **Recording / streaming a normal run:** Layout Mode OFF *or* Capture-safe
  ON (either yields a normal level everywhere). Restart the level after
  toggling. Keep the indicator on to verify state.
- **Quick switch:** press `F9` (rebindable) to flip Layout Mode, then restart
  the level. The toast confirms the new state.

## 8. Future work (not in v1.0.0)

- Second-simulation clean feed (real normal-level `HWND` for OBS).
- Dual-pass FBO renderer + OBS Game Capture plugin / Spout / NDI sender.
- Retroactive mid-level unhide/recolor (iterate `m_objects` on toggle).
- Optional API export for other mods to query `isCheating()`.

---

*Files: `src/LayoutMode.cpp` (baseline logic), `src/Screenproof.{hpp,cpp}`
(gating + placeholder window), `src/main.cpp` (mod entry, listeners,
keybind), `mod.json` (settings). Build: see `README.md`.*

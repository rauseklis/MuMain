# Resolution scaling

How the client maps the original 640x480 interface and the 3D world onto the window, where it is
inconsistent today, and the single rule we are moving to. Phase 1 (investigation) findings; the
fixes land in small PRs afterwards.

## Pipeline today

- **Window size.** `config.ini` stores `WindowWidth/Height` (default 1024x768,
  `GameConfigConstants.h`). `Winmain.cpp` creates the SDL3 window with `SDL_WINDOW_HIGH_PIXEL_DENSITY`
  and `HandleWindowResize()` copies the size into `WindowWidth/Height`, recomputes the camera
  projection and the active transform.
- **Resolution list.** `MuGetSupportedDisplayResolutions()` returns every fullscreen mode the monitor
  reports (`SDL_GetFullscreenDisplayModes`), sorted and de-duplicated by `NormalizeDisplayResolutions`
  (`NewUIOptionWindow.cpp`). There is no curation, so odd modes (1152x864, 1280x768, ...) appear.
  `MuApplyWindowResolution()` resizes through SDL, then trusts the size the window really got.
- **DPI.** SDL3 makes the process per-monitor DPI aware. `RefreshWindowContentScale()` computes
  `contentScale = displayScale / pixelDensity` (Windows 125% -> 1.25, 150% -> 1.5) and the scaling code
  multiplies its minimum/maximum scales and cached font sizes by it. It refreshes on window events
  (`Winmain.cpp:1347`).
- **2D scale (`UI/Scaling/UITransform.cpp`).** Every window picks a `LayoutMode` in
  `UI/NewUI/UILayoutPolicy.cpp`; each mode has its own formula:

  | Mode | Formula | Used by |
  |---|---|---|
  | `Hud`, `WorldOverlay`, legacy UI, **cursor**, mouse conversion | **non-uniform**: X = W/640, Y = H/480 | chat, menu, minimap, buffs, name tags, tooltips, message boxes, legacy login/character UI |
  | `HudLeft/Center/Right/Experience` | uniform min(W/640,H/480), clamp [1, 2]x, centred 640 group at the bottom | main frame, skill list |
  | `DockLeft/Right` | uniform, clamp [1, 2.25]x, anchored to the side, above the HUD | inventory, character, shops, ... |
  | `FloatingWorkspace` | uniform, clamp [1, 2.25]x | top-left bar, EXP hunt bar |
  | `Dialog` / `Panel` | uniform, clamp [1, 2]x, centred | everything else |

  All caps and minimums are multiplied by the Windows content scale.
- **Mouse.** `HandleMouseMotion` converts window pixels to 640x480 with the *overlay* (stretched)
  transform. Windows that use another layout re-derive the mouse with `ScopedActiveTransform`.
- **Cursor.** `RenderCursor()` draws a fixed 24x24 logical quad per cursor image through the overlay
  transform, so it is stretched exactly like the overlay.
- **Text.** `CUIRenderTextSDLTtf.cpp` rasterises each font role at its *maximum* point size (normal 16,
  big 32, fixed 18, times content scale) and scales it down by `FontScaleForBounds`. The target size grows
  only from 11 pt at scale 1.0 to 16 pt at scale 2.25 (`FontPointSize`), and is further shrunk to fit
  the box. Text therefore grows at most ~1.45x while the panels around it can grow 2x or more.
- **3D world.** `WorldViewport()` is the whole window. `HFovToVFov()` ignores the aspect ratio on purpose:
  the vertical FOV is the 4:3 value (hFov 40 at 4:3), so wider windows extend the sides and the vertical
  extent is identical at every resolution. This already matches the "extend, do not stretch" rule.
  World picking (`ScreenToWorldRay`) converts logical mouse to pixels with the active transform.
- **HD textures.** `UiHdTextures` (`Data\<Root>@2x/@4x`) is independent of the resolution: Auto tries 4x
  then 2x, Ultra/High/Standard force it. At 640x480-1024x768 the GPU minifies 4x art (mipmaps), so it looks
  fine and only costs memory. Nothing to fix for scale; the stale-copy trap is handled by
  `update-live-client.ps1`.
- **Fonts folder.** Bundled TTFs are registered at start; the size logic above is the only scaling.
- **Frame engine / FPS.** Does not touch scaling.
- **Hard-coded sizes.** About 60 call sites use `ConvertX/Y`, `g_fScreenRate_x/y` directly (character
  creation, guild windows, balloons, personal-shop titles, UIControls, Button, UIMapName); the
  Connection-lost dialog and several recent HUD bars already needed manual size fixes. They inherit
  whichever transform is active, so they are right or wrong with that transform.

## What scales correctly and what does not

Computed with content scale 1.0 (`U = min(W/640, H/480)`).

| Resolution | U | Overlay X / Y | Cursor on screen (24 logical) | Panel/HUD (cap 2) | Dock (cap 2.25) | Text pt now (ideal 11*U) |
|---|---|---|---|---|---|---|
| 640x480 | 1.00 | 1.00 / 1.00 | 24 x 24 | 1.00 | 1.00 | 11 (11) |
| 800x600 | 1.25 | 1.25 / 1.25 | 30 x 30 | 1.25 | 1.25 | 12 (14) |
| 1024x768 | 1.60 | 1.60 / 1.60 | 38 x 38 | 1.60 | 1.60 | 13 (18) |
| 1280x720 | 1.50 | 2.00 / 1.50 | 48 x 36 | 1.50 | 1.50 | 13 (16) |
| 1280x1024 | 2.00 | 2.00 / 2.13 | 48 x 51 | 2.00 | 2.00 | 15 (22) |
| 1366x768 | 1.60 | 2.13 / 1.60 | 51 x 38 | 1.60 | 1.60 | 13 (18) |
| 1440x900 | 1.88 | 2.25 / 1.88 | 54 x 45 | 1.88 | 1.88 | 14 (21) |
| 1536x864 | 1.80 | 2.40 / 1.80 | 58 x 43 | 1.80 | 1.80 | 14 (20) |
| 1600x900 | 1.88 | 2.50 / 1.88 | 60 x 45 | 1.88 | 1.88 | 14 (21) |
| 1680x1050 | 2.19 | 2.62 / 2.19 | 63 x 52 | 2.00 | 2.19 | 15 (24) |
| 1920x1080 | 2.25 | 3.00 / 2.25 | **72 x 54** | 2.00 | 2.25 | 15 (25) |
| 2560x1080 | 2.25 | 4.00 / 2.25 | **96 x 54** | 2.00 | 2.25 | 15 (25) |
| 2560x1440 | 3.00 | 4.00 / 3.00 | **96 x 72** | 2.00 | 2.25 | 15 (33) |
| 3440x1440 | 3.00 | 5.38 / 3.00 | **129 x 72** | 2.00 | 2.25 | 15 (33) |
| 3840x2160 | 4.50 | 6.00 / 4.50 | **144 x 108** | 2.00 | 2.25 | 15 (50) |

Findings:

1. **Cursor and the whole "Hud" family are stretched** on every non-4:3 window (cursor 72x54 at 1080p
   instead of a 54x54 square) and grow with the *larger* axis, so on wide windows they are huge. This is
   the "cursor far too large" report. Names, tooltips, chat, minimap, buffs share the problem.
2. **Different windows use different scales at the same resolution** (cap 2.0 vs 2.25 vs
   uncapped overlay), so at 1440p and above the HUD is 2.0x, docks 2.25x, overlay 3-4x: proportions between
   parts of the same screen no longer match the original.
3. **Caps stop growth** at 2.0-2.25x, so from 1440p up the UI gets relatively smaller (2.0 of a possible
   3.0-4.5), while the overlay/cursor keep growing. Neither is "original proportions".
4. **Text under-scales**: 15 pt at 1080p+ against panels at 2x, text boxes too crowded or too small.
5. **3D, FOV, HD textures, mouse picking** are consistent and need no rule change.
6. Resolution list is uncurated (every monitor mode) and does not check the window fits the desktop.

## Target rule

One scale for the whole interface:

- `U = min(W/640, H/480)`, fractional (no integer snapping; HD art is 2x/4x so fractional scaling stays
  sharp), multiplied by nothing else: Windows DPI is already in the pixel size of the window.
- **No caps** and no per-layout scale. Layout modes only differ in *anchoring*: HUD bottom-centre, docks to
  the left/right edges, dialogs centred, workspace bars to the corners. The 640x480 logical canvas is
  never stretched.
- **Wide / ultrawide**: the 3D world extends sideways (vertical FOV fixed, as now); the interface keeps its
  4:3 proportions and is anchored, with the empty side areas left to the world. No pillarbox.
- **Cursor**: `24*U` square, hotspot at the physical mouse position (no overlay stretch).
- **Text**: font pixel size = base size * U (base: normal 11, big 22, fixed 13), rasterised at that size
  rather than shrunk from a maximum; box-fit shrink stays.
- **Windows DPI 125/150%**: the window is created and reported in pixels, so `U` already includes it;
  `contentScale` is dropped from the formulas (it double-counts today when pixelDensity != displayScale).
  Needs a per-DPI log check before removal.
- Resolution list: curated below, always filtered to what the desktop can show.

## Resolutions

Sources: Steam Hardware Survey as reported in September 2026 (1920x1080 ~48-50%, 2560x1440 ~27%,
3840x2160 ~5%) via [ixbt.games](https://ixbt.games/en/news/2026/10/31/bolsinstvo-pk-geimerov-v-steam-igraiut-v-1080p-valve-predstavila-srednestatisticeskii-pk-v-sentiabre-2026-goda.html)
and [tech-insider](https://tech-insider.org/steam-hardware-survey-august-2026/); the secondary
reports disagree in the details, and the per-resolution rows for the smaller sizes were not
confirmable from the sources reachable here (older tables put 1366x768, 1600x900 and 1440x900 at
a few percent each). Valve's own page is the authority:
<https://store.steampowered.com/hwsurvey>.

Proposed list (all verified by the table above; ordered by use): **1920x1080, 2560x1440, 3840x2160,
1366x768, 1536x864, 1600x900, 1440x900, 1680x1050, 1280x720, 2560x1080, 3440x1440**, plus the
original **640x480, 800x600, 1024x768** and **1280x1024** (5:4 monitors still exist). Every entry is
hidden when larger than the current desktop in windowed mode. 1536x864 appears mainly as the
125%-scaled 1920x1080 laptop (window size in pixels is not the DPI-scaled size).

## Plan

1. Cursor: uniform `24*U` quad (+ debug log line on every resolution change with U, overlay scales, cursor
   size, font sizes, DPI).
2. Unify HUD/overlay/legacy/mouse on the one rule.
3. Remove caps and per-layout scale; text rasterised at base*U.
4. Curated resolution list.
5. In-game test checklist (below, extended per PR).

## Per-resolution test checklist (draft)

For each resolution in the list, windowed and fullscreen: login screen, character select, in-world
(cursor shape/size, chat, minimap, hotbar and skill bar, EXP bar), open inventory + character +
shop at once, a dialog (Connection lost), tooltip, name tags, hover/click accuracy on a hotbar slot and on
an inventory item, text readable and not clipped. Compare against the log line for the computed scales.

## Status

- PR 1 (merged): the cursor is drawn square with one uniform scale; `[ScaleDiag]` log line per resolution change.
- PR 2: HUD windows leave the stretched overlay. Chat input, chat log and system log anchor to the screen's
  bottom-left (`HudLeftEdge`); the buff row, window menu, slide window, master tree, event/duel/siege windows
  use the centred uniform bottom-HUD scale (`HudCenter`). Still on the stretched overlay for now: the main
  frame shell, the minimap and the hotkey window (they read the mouse/world directly), the world overlays
  (name tags, tooltips) and the legacy login/character screens.
- PR 3: the 2.0x / 2.25x scale caps are gone: every layout uses `U = max(1, min(W/640, H/480))`, so docks, dialogs,
  the HUD and bars agree at every resolution. The Windows display scale is no longer multiplied in (window
  sizes are already physical pixels). Text is rasterised at `base x U` (11 / 22 / 13 pt at 640x480) and rebuilt
  when the resolution changes, so it grows in step with the panels. The main frame, minimap and hotkey windows
  moved to the centred HUD scale.
- PR 4: the default 2D space is now `ReferenceTransform` (the 640 x 480 reference, uniform, centred horizontally,
  bottom-aligned, the same space as the bottom HUD) instead of the stretched overlay. The mouse (no longer
  clamped to 0..640), world overlays (name tags, tooltips, health bars, chat bubbles, shop titles) and the legacy
  login / character / loading screens use it; `WorldToScreen` returns coordinates in it. Weather, smoke and
  fog layers keep the window-wide stretch on purpose (`ScreenOverlayTransform`).
- PR 5: the Resolution list in the options window is the approved sizes (640x480, 800x600, 1024x768,
  1280x720, 1366x768, 1440x900, 1280x1024, 1536x864, 1600x900, 1680x1050, 1920x1080, 2560x1080, 2560x1440,
  3440x1440, 3840x2160) that fit the monitor, ordered by total pixel count (ties by width) so the order is the
  same on every run. In true fullscreen a size the monitor does not support snaps to its nearest mode.

## Resolution check (ScaleCheck)

A one-shot debug run that shows what every approved resolution really looks like, so scaling is judged from
pictures and not from the code. It never changes your saved settings: the window goes back to its original size
and mode when a screen is done.

**How to run it.** Put `ScaleCheck=1` under `[UI]` in `config.ini` (or start the game with `--scale-check`). Start the
game and leave the mouse and keyboard alone. It captures every screen you pass through:

1. **Login screen** (reached at start, no account needed): the login screen as it comes up, the server list, the
   login form, the options window and the loading screen.
2. **Character selection**: when you log in and reach it, it runs again (character screen and options).
3. **In game**: once you are in the world, a last run captures the HUD, inventory + character windows, the window
   menu and the options window.

Each screen takes about a minute (15 resolutions). Resolutions larger than your monitor may not fit; the file name
then ends in `_GOT<width>x<height>` with the size the window really got.

**What you get.** A `ScaleCheck` folder next to `Main.exe`: `<width>x<height>_<screen>.png` for every capture,
`scales.txt` with the computed scale numbers of each capture (window and pixel size, DPI, the layout scales, cursor
and font sizes) and `progress.txt`. Send the folder (zip it) to be checked. Set `ScaleCheck=0` afterwards.

# OpenComanche desktop players

OpenComanche is a C++17/SDL2 reimplementation
using your original Comanche CD installation and CD payloads. Start with Comanche Training, Oil Tank Holiday.
That mission has a retained DOSBox-X comparison through objectives, debrief
and pilot save. Five additional completed routes cover Flying Werewolves,
Deadman's Grotto, Wing Leader, Siberian Chill and The Kilauea Encounter, with
matching declared state, RNG, debrief, saves and mixed audio. All 100 missions
have bounded native checks. Full playthroughs beyond Comanche Training remain unverified.

This guide describes `main`. For the published desktop archives see the
[v0.2.0 guide](https://github.com/jckhng/OpenComanche/blob/v0.2.0/PREVIEW.md).

## Run

Desktop archives provide `comanche_faithful` and
`comanche_enhanced`, with `.exe` on Windows. Extract the Windows x64 or Linux
x86-64 ZIP fully. Choose the executable for the desired mode. Optional
source builds also provide the experimental `comanche_openxr` player.
The published RC10 archives retain the older `comanche_viewer` filename.

Extract the entire archive. Windows needs its supplied SDL2.dll beside the
executable and the Windows Universal C Runtime. Both binaries target x86-64.
The Linux binary requires glibc 2.29 or later, libstdc++ providing
GLIBCXX_3.4.26, and an installed SDL2 runtime, version 2.0.10 or later.
Linux qualification currently uses Ubuntu 20.04 under WSL.

Provide the installed DOS game directory containing COMANCHE.EXE, COMANCHE.NAM
and campaign MIS files, and the COMANCHE payload directory from your CD.
Use the original uppercase resource filenames on case-sensitive filesystems.
The supported COMANCHE.EXE is the 67,221-byte packed CD specimen with SHA-256
`1fb8ec4023d8727a644685d49be64ca608bc2bdc12431cb4a00d6a0e8e653f4d`.

From PowerShell in the extracted directory, use your own paths.

```powershell
./comanche_enhanced.exe "D:/Games/Comanche" "E:/COMANCHE" "./enhanced-profile"
./comanche_faithful.exe "D:/Games/Comanche" "E:/COMANCHE" "./faithful-profile"
```

On Linux, use the corresponding directories.

```sh
./comanche_enhanced /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./enhanced-profile
./comanche_faithful /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./faithful-profile
```

The separate profile directory stores COMANCHE.NAM and COMANCHE.MNU. Existing
records receive a .bak before the staged replacement is published. Keep
that directory outside the original installation and back up valued profiles.
To restore a previous save, close the game, copy the profile directory to a
safe location, then copy COMANCHE.NAM.bak over COMANCHE.NAM in the profile.
A first launch uses the original installation's pilot/settings defaults.

## Controls

| Context | Input | Action |
|---|---|---|
| Menus | Arrows, Enter, Escape | Navigate, accept, return/settings |
| Pilot name | Letters, Shift, Backspace, Enter | Edit and accept |
| Flight | Arrows | Steer |
| Flight | E / D | Increase / decrease throttle |
| Flight | Tab / Enter | Acquire or cycle target |
| Flight | [ / ] | Previous / next weapon |
| Flight | Space | Fire, hold for cannon |
| Flight | Semicolon / apostrophe | Chaff / flare |
| Flight | F1–F6 / F7–F12 | Left / right instrument display |
| Flight | 1 / 6 / 7 / 8 | Cockpit / chase / fixed / fixed view |
| Session | P | Pause/resume, outside pilot name entry |
| Flight | Escape | Open in-flight settings |
| Flight | Alt-A | Abort to debrief |
| Debrief | Escape | Return to operations |
| Window | Close | Exit |

Focus loss pauses and releases held controls. Resume with P after returning.
Faithful mode uses the keyboard. Views 2–5, J calibration, the M shortcut
and legacy input-mode and peripheral settings are unavailable. The window
title displays a notice until the next supported command. Use [ / ] to
select a weapon and Space to fire.

## Enhanced SDL2 input

Run `comanche_enhanced` to enable SDL2 GameController input. Both players
use the same simulation. New Enhanced desktop profiles use Voxel HD.
Enhanced input adds analog
steering and buffers short action presses until the next simulation tick.
Keyboard Space, Tab and Enter taps are buffered in enhanced flight. Held fire
continues normally. Pause, focus loss and context changes cancel queued edges
and require held actions to be released before rearming.

```sh
./comanche_enhanced /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./enhanced-profile
```

| Context | Controller input | Action |
|---|---|---|
| Menus | D-pad, A, B | Navigate, accept, return/settings |
| Flight | Left stick | Steer, with a per-axis deadzone |
| Flight | D-pad Up / Down | Increase / decrease throttle |
| Flight | A / right trigger | Fire |
| Flight | Y | Acquire target |
| Flight | X / B | Chaff / flare |
| Flight | Left / right shoulder | Previous / next weapon |
| Flight | Back | Open settings |
| Session | Start | Pause/resume outside pilot name entry |

Pilot names use the keyboard. Disconnect pauses flight. A held menu button
requires release before becoming a flight action. Returning focus or changing
context requires neutral steering/trigger axes. An optional
`--controller-mappings FILE` loads a platform-filtered SDL2 mapping database.
The original DOS joystick settings remain separate from this host input
profile. Enhanced input uses SDL2's GameController API. [SDL2 controller documentation](https://wiki.libsdl.org/SDL2/SDL_GameControllerOpen)

| Enhanced option | Default | Meaning |
|---|---|---|
| `--stick-deadzone 0..32766` | 8000 | Per-axis deadzone in signed SDL2 stick units |
| `--stick-sensitivity 1..400` | 100 | Steering gain in percent, clamped to the recovered control range |
| `--invert-y on\|off` | off | Invert gamepad pitch |
| `--scale nearest\|linear\|integer` | integer | Image scaling and viewport policy |
| `--renderer auto\|gpu\|cpu` | auto | Desktop GPU admission, required GPU or software world rendering |
| `--aspect original\|widescreen` | widescreen | Desktop flight framing |
| `--scene-renderer spatial\|voxel\|native` | voxel | Mesh terrain, desktop CPU voxel terrain or recovered indexed presentation |
| `--voxel-scale 50\|75\|100` | 100 | Voxel HD world resolution in percent of viewport width and height |
| `--voxel-water original\|ripples` | original | Original river colors or animated ripples on the C1 terrain |
| `--interpolation on\|off` | on | Presentation-only camera and entity interpolation |
| `--cockpit-scale nearest\|sharp` | sharp | Flat overlay sampling or mask-aware Scale2x edges |
| `--cockpit flat\|spatial` | spatial | Flat artwork or an authored look-around cockpit |

Voxel settings are exclusive to `comanche_enhanced`. The other options
are also available to `comanche_openxr`. Keyboard steering takes precedence
over analog steering. Controller neutral detection uses the selected deadzone.

Desktop display options for `comanche_enhanced` also persist in the native profile.

| Display option | Default | Meaning |
|---|---|---|
| `--fps auto\|unlimited\|15..1000` | auto | Software presentation limit, auto follows the window's display refresh rate |
| `--vsync on\|off` | on | Best-effort backend vsync request, independent of the software cap |
| `--window-size WIDTHxHEIGHT` | 1280x720 | Normal window bounds, minimum 320x240 |
| `--window-position X,Y` | centered | Signed desktop coordinates, including secondary monitors |
| `--window-mode windowed\|maximized\|fullscreen` | windowed | Initial window state |

For example, append `--fps 120 --vsync off --window-size 1600x900` to the
enhanced launch command. Auto uses 60 Hz when SDL cannot report a refresh rate.
The OpenXR host retains runtime-controlled headset pacing and an uncapped mirror.

## Enhanced graphics

Press **Ctrl+F5** to pause and open graphics settings. Use the arrows or
D-pad to select a row and change values. Choose **Apply and Save** with
Enter or A. Escape, B or Ctrl+F5 closes the page and discards unsaved edits.

- **Renderer and aspect** take effect after restarting the player. Choose
  Voxel HD for CPU columns, Mesh for automatic GPU selection with CPU fallback,
  or Indexed for the recovered scene with enhanced controls.
- **Voxel world scale** changes the scene resolution while preserving
  cockpit and HUD resolution. At 1920×1080, 75% draws the world at 1440×810.
  Lower scales trade fine scene detail for CPU time.
- **River water** enables ripples on C1 in Voxel HD. Scale, water,
  FPS limit and VSync apply when you save. Resize the window or press
  Alt+Enter to change the output size.

## Enhanced audio volume

Press **Ctrl+F4** in `comanche_enhanced` to open audio settings. The session
pauses while the page is open. Select Master, Music or Effects / Voice with
Up/Down or the D-pad, then adjust with Left/Right in 5% steps. Delete or X mutes
the selected channel. Choose Apply and Save, then close with Escape/B or
Ctrl+F4 to listen. Closing without Apply discards staged changes. A session
that was already paused stays paused. Focus loss also retains pause.

All three levels default to 100% and persist per profile. Music controls the
FM score. Effects / Voice controls sampled audio, including weapons, rotor,
radio and cinematics. The original in-game music/effects options apply before
these host gains. Master attenuates the final clipped mix. Source sliders act
before clipping. Zero mutes output while the native devices keep running.

| Enhanced option | Default | Meaning |
|---|---|---|
| `--volume-master 0..100` | 100 | Overall output level |
| `--volume-music 0..100` | 100 | FM music level |
| `--volume-effects 0..100` | 100 | Sampled effects and voice level |

For example, append `--volume-master 75 --volume-music 40` to the enhanced
launch command. Saved levels also apply during startup. At 100% the output
hook returns the native mixed PCM exactly. Faithful uses its dedicated host
and original audio settings. The optional OpenXR host shares the enhanced
volume preferences and command-line levels.

## Controller bindings and preferences

Enhanced launches load `host-preferences-v2.cfg` from the native profile directory.
If absent, the player imports `host-preferences.cfg`, including the existing
renderer choice. It leaves that file untouched for v0.2.0.
Command-line values override saved values. The desktop player saves after host
initialization and debounces display changes for 250 ms, flushing on close.
The XR player saves its launch preferences after initialization. An initial
enhanced launch creates the file. It stores bindings, steering axes, stick
tuning, mapping-file location, scaling, scene renderer, desktop backend, aspect,
interpolation, audio volumes, FPS/vsync and normal window bounds/fullscreen/maximized state. The enhanced and XR
players load it from their supplied profile. Faithful launches use original-format
pilot/settings files through the dedicated host.

```sh
./comanche_enhanced /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./enhanced-profile --bind flight.a=target --bind flight.x=fire --steer-x rightx --steer-y righty
```

Repeat `--bind CONTEXT.CONTROL=ACTION` to change individual controls. Contexts
are `menu` and `flight`. Button names are `a`, `b`, `x`, `y`, `back`, `guide`,
`start`, `leftstick`, `rightstick`, `leftshoulder`, `rightshoulder`, `dpup`,
`dpdown`, `dpleft` and `dpright`. Flight also accepts `lefttrigger` and
`righttrigger`. Several controls can share an action. `none` unbinds a control.

| Context | Actions |
|---|---|
| Menu/name entry | `accept`, `back`, `up`, `down`, `left`, `right`, `pause`, `none` |
| Flight | `fire`, `target`, `chaff`, `flare`, `previous-weapon`, `next-weapon`, `throttle-up`, `throttle-down`, `settings`, `pause`, `none` |

Pause retains its name-entry suppression. Buttons and triggers retain release
ownership, focus/context suppression and neutral-axis rearming after remapping.
`--steer-x` and `--steer-y` select `leftx`, `lefty`, `rightx`, `righty` or `none`.
Keyboard steering retains precedence. Triggers emit an action on crossing the
press threshold. A trigger bound to `fire` also supplies held fire.

The text preference file accepts `#` comment lines and partial overrides with
`version=2`. For example, these lines select the right stick and move fire.

```ini
version=2
steer-x=rightx
steer-y=righty
bind.flight.a=target
bind.flight.x=fire
```

The existing tuning/presentation option names are file keys, without `--`.
Mapping paths in this file resolve relative to the profile directory.
Command-line mapping paths resolve relative to the working directory and save
as absolute paths. An empty `controller-mappings=` restores built-in mappings.
Move both files aside to restore the enhanced defaults. Invalid files report an error
before launching an enhanced session. Equivalent preferences preserve comments
and formatting. Changes save a complete replacement and retain the previous
file as `host-preferences-v2.cfg.bak`.

Host preferences have a separate file and lifetime from the DOS pilot/settings
records. Faithful launches use their existing keyboard and DOS settings route.
A Windows playtest verified an additional target binding on an Xbox One controller.

## In-game controller setup

In `comanche_enhanced`, press Ctrl+F3 from menus, name entry or flight. Opening
setup pauses the native session and audio. Closing waits for the simulation's
pause acknowledgment and restores its prior playback state. Focus loss or a
controller disconnect retains pause. Resume with P when ready.

The editor uses fixed host navigation so every native action can be rebound.

| Input | Editor action |
|---|---|
| Arrows / D-pad | Move selection and change values |
| Enter / A | Select or confirm |
| Escape / B | Return, cancel capture or close the overview |
| Delete / X | Clear the selected action's bindings |
| Ctrl+F3 | Close setup |

Choose Menu bindings or Flight bindings, select an action and press Enter/A.
Release held buttons, then press the new button or flight trigger. Capture adds
that control to the action and replaces its previous assignment. Existing
controls for that action remain assigned. Clear removes all its controls.
During capture, B is available as a binding. Use Escape to cancel or wait for
the eight-second timeout. Disconnects and focus loss cancel capture.

Choose steering axes before calibrating. In Calibrate sticks, release both
sticks and confirm. Keep them released while setup samples center/noise for
one second. Move the selected axes through full travel in both directions and
confirm again. The editor requires at least one-quarter of raw axis travel on
each side of center and derives a deadzone from measured noise plus a margin.
Live values show raw readings and captured travel. Incomplete sweeps remain
open for further movement. Unstable centers require another attempt.

Apply and save commits bindings, response, calibration and prompt visibility
together through the profile writer. Save failures retain staged edits for
retry. Close discards changes made since the last successful Apply. Settings
belong to the native profile, including calibration. Recalibrate when changing
controllers. Version 1 profiles created before calibration inherit identity
axis calibration.

Button prompts offer Auto, On and Off. Auto follows controller use and hides
after keyboard input. Prompts show the active menu or flight bindings, including
multiple buttons per action. They use SDL's standard A/B/X/Y, LB/RB, LT/RT and
D-pad names. The host draws them over completed images or world views. The
controller editor and its prompt settings are available in the enhanced desktop
player. OpenXR controller interaction remains pending.

CLI overrides can also configure calibration and prompts.

```sh
--axis-calibration leftx=-28000,1700,30000 --button-prompts auto
```

The file form uses `calibration.leftx=-28000,1700,30000` and
`button-prompts=auto`. Axis calibration is `minimum,center,maximum` for
`leftx`, `lefty`, `rightx` or `righty`, bounded by SDL's signed 16-bit range.
The selected center becomes zero and each side scales to full steering range.

## Enhanced SDL2 presentation

Enhanced windows request high-DPI output. Integer scaling uses the largest
whole-number multiple of 320×240 that fits the output, with letterboxing.
Outputs smaller than the native image use fractional downscaling to keep the
whole cockpit visible. Nearest scaling fits the 4:3 image continuously. Linear
filtering applies to indexed presentation through the selected SDL2 driver,
including its software fallback behavior. Native menus, movies and debrief
retain 4:3 framing in every window shape.
[SDL2 integer scaling](https://wiki.libsdl.org/SDL2/SDL_RenderSetIntegerScale),
[SDL2 texture filtering](https://wiki.libsdl.org/SDL2/SDL_HINT_RENDER_SCALE_QUALITY)

Alt+Enter toggles desktop fullscreen. Ctrl+F1 cycles auto, 30, 60, 75, 90,
120, 144, 165, 240, 360 and unlimited FPS. Ctrl+F2 toggles the vsync request.
The window title reports both settings. Drivers can override vsync requests.
The shortcuts consume their function/Enter keys through release and ignore
repeats. F1–F12 retain their instrument bindings.

Resizing/moving the window and switching fullscreen saves its normal bounds.
Maximized/fullscreen dimensions preserve the saved windowed size. A saved
position whose title bar is unreachable on the current monitors is recentered.
Save failures appear in the title and log, retain pending changes and retry.
Version 1 preference files created before these options inherit their defaults.

Enhanced flight renders the 1024×1024 toroidal height/color maps into an
adjustable color/depth buffer. For mesh terrain `--renderer auto` selects the shared
OpenGL 3.2 renderer when available and falls back to CPU. `--renderer gpu`
requires GPU support and reports initialization errors. `--renderer cpu`
selects the software backend. The window title identifies the active backend.
GPU terrain uses fixed world-aligned native-cell tiles and original height
samples. CPU mesh terrain uses stitched distance rings and bilinear vertex heights.
Perspective texture sampling retains the original color-map density. Distance haze uses
quarter/half RGB fog blends at the recovered distance-table boundaries.
Panoramic and flat sky settings follow the selected scenery policy. SG models
use depth-tested directional/animated billboards with their original frames,
origins, transparency, mirroring, elevation tables and rotor layers.

`--scene-renderer voxel` samples terrain directly
from the native height and color maps. Each screen column follows the world
grid front to back. Rays intersect the tops and sides of individual cells
so terrain edges stay in place as the camera moves. The original distance
table still controls draw distance and haze.
The CPU writes color and depth at the selected world resolution. SDL2 uploads
the finished frame. Use `--renderer auto` or `--renderer cpu`. An explicit
`--renderer gpu` conflicts with this mode. To switch a saved voxel profile
to GPU mesh from the command line, pass `--scene-renderer spatial --renderer gpu`. OpenXR keeps its own scene
renderer when reading a shared desktop voxel preference.

Try `--scene-renderer voxel --voxel-water ripples` in Oil Tank Holiday.
This optional effect shades the painted river on the C1 color map. It uses
zero elevation and the original teal palette to identify the river, darkens
the water beside the banks and fades small ripples with distance. Ripples
advance with flight ticks and freeze on pause. The effect changes only
presentation. Maps with native water reflections retain their existing
behavior. Use `--voxel-water original` to restore the saved default.

The HD camera projects the terrain into the same view as the enhanced models.
The original map resolution can produce visible steps on ridges and close
ground. Fine distant edges can still shimmer. When the cockpit view holds still, the compositor
reuses projected spans while sampling live instruments. Moving the look camera
or resizing can cost more. Faithful mode retains the original indexed renderer.

The default enhanced window is 1280×720. Widescreen fills wide windows with
an expanded horizontal field of view while retaining vertical framing.
`--aspect original` fits a 4:3 viewport. Portrait windows fit the reference view.
Both backends cap internal rendering proportionally at 3200×2400 and scale
to the physical drawable. Menus, movies, debrief and flat cockpit instruments
retain 4:3 proportions. Flat cockpit overlays are centered over the wide world.
Native artwork, HUD and instrument monitors retain their source resolution.
A separate compositor uses the scene coverage
mask, including HUD colors shared with terrain. Flat cockpit presentation
defaults to mask-aware Scale2x edges at outputs of at least 640×480. Native-sized
and smaller outputs use nearest sampling. `--cockpit-scale nearest` selects
the original pixel blocks at every size. The choice persists in host preferences.
Spatial flight renders weather and water reflections separately for each eye.
Weather uses observed native particle coordinates, depth levels and tint tables,
extended around the aircraft for look-around. Water reflects sky, terrain and
models from a mirrored eye at each visible water height. The reflection target
uses half the eye dimensions and the recovered water remap/phase for tint and
ripple sampling. Flat cockpit and external views use the same spatial effects.
Menus and crash transitions retain their indexed screen presentation.
`--scene-renderer native` selects that presentation throughout the session.

Camera and entity interpolation span the previous and current world
observations over one shared simulation interval, adding one interval of visual
latency. Position, heading and rotor phase follow the shortest wrapped path.
Pause freezes presentation time. Mission/resource/view changes, frame gaps and
large jumps reset history. Entity activation, phase/model changes and broken
projectile pose histories snap to the current observation. Sprite animation
frames and native instruments use the current canonical state.
`--interpolation off` displays current camera and entity transforms.

The session optionally exports immutable terrain/model resources and frame
transforms at its original world-drawing boundary. Capturing and rendering
these observations preserves CPU/IRQ/RNG accounting, simulation and mixed PCM.
The spatial renderer accepts a separate camera and owns no SDL2 devices or
session clock. Its camera interface supports right-handed quaternion poses,
asymmetric tangent frusta and explicit near/far clipping. World-only output
provides RGBA color and positive forward depth in world units. Per-eye pose
composition accepts tracked metre offsets with an explicit world-units-per-metre
scale. This supports software eye views and separate cockpit composition.
The optional OpenXR adapter consumes these views on its own presentation thread.
Clipping fast paths, incremental raster weights and reused terrain vertex rows
reduce CPU rendering work. Renderer performance depends on output resolution.

Automated Windows and Linux checks cover spatial rendering, camera wrapping,
compositor coverage and continuous indexed/spatial capture parity. SDL2 route
checks cover pause, focus, settings, mission completion, debrief, save, restart
and abort. The enhanced player passed a Windows GPU playtest at 1920×1080
and 75 Hz with fullscreen switching, mouse look, smooth motion, controller
calibration, remapping, reconnect, audio level changes and profile reload.
The test used an Xbox One controller and real audio output. Dedicated
high-DPI and physical Linux desktop testing remain open.

## Spatial cockpit and look-around

Enhanced spatial flight defaults to `--cockpit spatial`. Hold the right mouse
button and drag to turn the desktop view. Release it to retain the direction.
Middle mouse recenters. Pause freezes the flight while mouse look remains
available. Focus/context changes release mouse capture. Native keyboard and
controller flight commands keep their existing routing.

The cockpit uses authored metre-scaled canopy frames, consoles, floor, seats,
controls and a static rear crew figure. Its tandem arrangement places the pilot
in front and the copilot behind. Geometry and proportions are approximations.
The recovered DOS resources provide the forward panel, live displays, gauges
and HUD pixels. Glyph palette membership is exported as read-only observation
metadata. The spatial renderer samples that original-resolution artwork on the
instrument panel and forward HUD image plane.

Weather and water remain spatial while looking around. Their observation data
comes from the canonical draw calls without extra RNG or device execution.
The surrounding weather field and reflected geometry are enhanced presentation
extensions. `--cockpit flat` selects the original overlay compositor over the
spatial world. The preference persists per native profile.

## Experimental OpenXR headset host

OpenXR remains an experimental source-build option. Headset performance,
terrain stability and comfort require further physical testing. VR development
is deferred.

Optional builds require OpenXR SDK headers, an OpenXR loader, OpenGL development
libraries and SDL2. Linux also requires X11 development libraries and SDL2's
X11/GLX video driver. Windows uses WGL through the SDL2-created context.
Graphics requirements are queried before context/session creation.

```sh
cmake -S source -B build -DCOMANCHECD_BUILD_OPENXR=ON -DCOMANCHECD_OPENXR_INCLUDE_DIR=/path/to/OpenXR-SDK/include
cmake --build build --target comanche_openxr
./build/comanche_openxr --openxr-info
./build/comanche_openxr /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./xr-profile --xr-world-scale 8 --xr-render-scale 0.5
```

`--xr-world-scale` supplies map cells per metre and defaults to the existing
playtest value of 8. It is a trial scale. The reconstructed renderer has no qualified physical
metre conversion. `--xr-render-scale` accepts 0.1 through 1 and defaults to 0.5.
Each eye uses the runtime's recommended aspect ratio with a 1024-pixel dimension
cap. Both values are launch-only. Use a separate native profile when testing XR.

The loader must be available as `openxr_loader.dll` on Windows or
`libopenxr_loader.so.1` on Linux. `--xr-loader FILE` selects an installed or
locally built loader explicitly. The information query also accepts that option.
Install and select a vendor runtime and connect its headset before launching.
On Linux, select `SDL_VIDEODRIVER=x11` when the desktop uses Wayland.

Append `--xr-profile /path/to/xr-frames.csv` to record per-frame eye dimensions,
runtime period, frame pacing wait, swapchain wait, render callback time and
frame-end/total time. The CSV uses milliseconds. `wait_ms` includes the runtime's
intentional pacing. GPU commands are asynchronous, so callback time measures
CPU submission. A GPU-completion benchmark or external GPU profiler is needed
to measure completed GPU work. The file is flushed every 120 submitted frames.

The XR thread owns session events, frame waits, predicted-time view location,
image acquire/wait/release and layer submission. An immutable mailbox holds one
scene across both eyes while the simulation and SDL2 audio continue separately.
The desktop uses an indexed mirror with immediate presentation. Its keyboard
and gamepad remain the input devices. XR focus loss releases controls and pauses
playback. Press P after focus returns, including an initially paused startup.

Spatial cockpit flight submits one stereo projection layer containing the
world, surrounding geometry and live instrument/HUD textures. Head rotation and
translation move within the front crew station. Both eyes share one canonical
observation. Flat cockpit presentation uses the separate native overlay quad.
Menus and crash scenes use a head-locked 4:3 screen. Invalid tracking suppresses the world
layer. Local reference-space changes reanchor tracked poses at their effective
predicted display time. Screen transitions retain original indexed artwork.

Synthetic tests cover session restart, hidden frames, tracking loss, reference
changes, frame ordering, waited-image ownership and exception cleanup. Real
SDL2/OpenGL checks cover texture orientation, channels, alpha and color space.
Physical headset validation, frame-rate/comfort qualification, XR actions and
3D cockpit interaction remain open. Flight commands use SDL2 keyboard/gamepad
input. The new mesh and rear crew figure are visual presentation geometry. The XR spatial renderer uses OpenGL 3.2 through SDL2 to rasterize sky, terrain,
SG sprites, weather, mirrored water views and the surrounding cockpit directly
into eye images. GPU terrain uses fixed world-aligned tiles at native map-cell spacing. Vertex
shaders fetch the original height map, avoiding a camera-dependent moving LOD
mesh. Frustum-culling and instanced batches bound submission work. Sprite,
particle and cockpit geometry share the software renderer's emission path. Native instrument pixels remain dynamic textures.
`--xr-renderer cpu` selects the software diagnostic path. Both choices are
launch-only. The desktop enhanced player shares the GPU renderer and offers
its own automatic/GPU/CPU selection through `--renderer`.
[Khronos frame submission](https://github.com/KhronosGroup/OpenXR-Guide/blob/main/chapters/frame_submission.md)

## Compatibility and known limits

- SDL2 prebuffers 100 ms of audio at startup and after clearing its queue.
  This host playback latency protects against renderer waits. The recovered
  CPU clock and generated PCM retain their original ordering.
- Flight pacing has a 20 Hz ceiling and accounts for longer recovered CPU/device
  work. Each frame drains its complete generated audio block. Presentation
  queue resets discard unplayed transition audio, including buffered loading
  music.
- The five completed comparison routes match their declared mixed-audio
  intervals. Siberian Chill matches all 2,296 observed IRQ0 entry timestamps
  from first flight loop through first debrief. These comparisons condition
  the initial clock state and retain their recorded input calendars.
- Native campaign checks cover locks, controlled success debriefs and
  launch/abort returns for all 100 missions.
- An automated pilot flew all ten Comanche Training missions to victory on
  Windows and Linux under WSL. Two fresh profiles per platform covered a
  loss and retry in Mayan Malay and a second run with ten straight wins.
  Saves, backups and per-tick mixed audio matched across platforms after
  each mission. These runs start at the pilot menu and reload between missions.
  DOS comparisons of final unlocks remain open. The Kilauea loss comparison
  uses an initial progress fixture.
- Maximum Afterburn uses the CD's matching .DTA debrief pictures if its two
  requested .RLE pictures are missing. Original DOS handling is unverified.
- Continuous cold-entry audio in Oil Tank Holiday and broader cold-menu
  timing remain unqualified.
- Keyboard bindings above describe the desktop players. Original command and
  modal coverage is incomplete. Some settings effects remain unverified.
- Rendering fidelity outside retained routes and broader hardware testing
  remain open.

When reporting a problem, include the archive version, OS, selected campaign
and mission, steps, and the console error. Keep original assets and personal
pilot files local.

## Source and notices

Each desktop archive includes matching source under `source/`, a per-file
manifest and license notices. Its `manifest.json` identifies the build
version and source snapshot. `source/SOURCE_MANIFEST.json` records source hashes.
Build with CMake 3.16+,
a C++17 compiler and SDL2 development files.

```sh
cmake -S source -B build -DCMAKE_BUILD_TYPE=Release -DCOMANCHECD_BUILD_DIAGNOSTICS=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

When SDL2 is outside CMake's search path, add
`-DSDL2_DIR=/path/to/SDL2/cmake` to the configure command. Use the development
package matching your compiler and architecture.

Original project code retains the MIT notice in LICENSE-MIT. The application
links GPL-2.0-or-later DBOPL and adapted DOSBox-X audio code. COPYING and
`source/THIRD_PARTY.md` describe those components. SDL2's notice is SDL2-LICENSE.txt.
Source includes the retained third-party notices and build files.

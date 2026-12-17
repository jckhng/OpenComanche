# OpenComanche

## Voxel HD · v0.3.1

**Fly the original Comanche terrain in widescreen at modern resolutions.**
Voxel HD draws columns directly from the CD's height and color maps on the
CPU, without converting the landscape to a triangle mesh. It's the default
for new Enhanced profiles on Windows and Linux.

**Fixed in v0.3.1** — Voxel HD and the enhanced cockpit now stay active
from the last objective through the victory flyout, right up to debrief.

[Windows x64 ZIP](https://github.com/jckhng/OpenComanche/releases/download/v0.3.1/comanche-0.3.1-windows-x64.zip) · [Linux x86-64 ZIP](https://github.com/jckhng/OpenComanche/releases/download/v0.3.1/comanche-0.3.1-linux-x86_64.zip) · [SHA-256 checksums](https://github.com/jckhng/OpenComanche/releases/download/v0.3.1/SHA256SUMS.txt)

[Release notes](https://github.com/jckhng/OpenComanche/releases/tag/v0.3.1) · [Build from source](BUILDING.md)

[![Oil Tank Holiday over the river, with the DOS original on the left and Voxel HD on the right](https://github.com/jckhng/OpenComanche/releases/download/v0.3.0/DOS-vs-Voxel-HD-preview.jpg)](https://github.com/jckhng/OpenComanche/releases/download/v0.3.0/OpenComanche-v0.3.0-DOS-vs-Voxel-HD.mp4)

**[Watch DOS vs Voxel HD](https://github.com/jckhng/OpenComanche/releases/download/v0.3.0/OpenComanche-v0.3.0-DOS-vs-Voxel-HD.mp4)** · 25 seconds · MP4 · 19.5 MB

Watch the river bend come into view as you crest the ridge in *Oil Tank Holiday*.
The left side shows the original game running in DOSBox-X at 4:3. On the right,
Voxel HD renders the same flight at 16:9 and 100% world scale. This offline
60 fps replay uses the recorded camera, combat events, instruments and DOS audio.

**First flight** — Extract the ZIP, open `Play.cmd` or run `./play.sh`, and
press Enter for Enhanced. Supply your own installed game and CD data.
Choose **Begin a Mission → Comanche Training → Oil Tank Holiday**.

**Already playing v0.2.0?** Your existing Enhanced profile keeps its renderer.
Press **Ctrl+F5**, choose **Voxel HD → Apply and Save**, then restart.
Try **75% world scale** to reduce CPU load while keeping the cockpit and HUD
at full resolution. Enable **River Water → Ripples** to see the effect in
Oil Tank Holiday.

## Earlier footage · Mesh and experimental OpenXR

These clips predate Voxel HD. The desktop comparison shows the Mesh option
still available in Ctrl+F5.

[![DOSBox-X original and enhanced desktop comparison](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/DOS-vs-Enhanced-preview.jpg)](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/OpenCommanche-RC1-DOS-vs-Enhanced.mp4)

**DOS vs enhanced · 25 seconds.** Original DOSBox-X footage alongside the same
recorded flight replayed through the RC1 enhanced GPU renderer. Widescreen,
terrain, cockpit and interpolation differences share recorded scene states and
original DOS audio. [Watch or download the MP4](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/OpenCommanche-RC1-DOS-vs-Enhanced.mp4)

[![Experimental OpenXR scripted stereo preview](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/OpenXR-Stereo-preview.jpg)](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/OpenCommanche-RC1-OpenXR-Stereo-Preview.mp4)

**Experimental OpenXR · 36 seconds.** Scripted stereo head tracking through the
GPU eye renderer shows the surrounding cockpit and rear crew station. Both
clips are offline 60 fps captures with checked audio alignment. Full physical
headset testing, terrain stability, performance and comfort remain open.
[Watch or download the stereo MP4](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0-preview1-rc1/OpenCommanche-RC1-OpenXR-Stereo-Preview.mp4)

## Choose a player

| Executable | Role |
|---|---|
| `comanche_enhanced` | Voxel HD by default, optional Mesh and Indexed modes, configurable SDL2 controls |
| `comanche_faithful` | Recovered indexed presentation, DOS keyboard routing and native audio settings |
| `comanche_openxr` | Experimental stereo cockpit with a separate spatial renderer and head tracking |

Windows adds `.exe`. Both archives include all three players, buildable source
and notices. Only the headset player needs an OpenXR loader and runtime.
Each executable fixes its mode.
The players share the canonical simulation, recovered CPU/device work and audio.
The faithful player has a dedicated indexed SDL2 host and link graph.

## Extract and play

Extract the full ZIP. Linux users need SDL2 and the OpenGL runtime
(`libsdl2-2.0-0` and `libopengl0` on Ubuntu). Use **Play.cmd** on Windows
or **./play.sh** on Linux. Choose **1** for Enhanced, **2** for Faithful or
**3** for experimental OpenXR. The launcher asks for two folders.

1. The installed DOS game containing `COMANCHE.EXE`, `COMANCHE.NAM` and the campaign MIS files.
2. The CD's `COMANCHE` folder containing `C1.DTA`. Keep uppercase names on Linux.

The launchers keep separate profiles under `%LOCALAPPDATA%\OpenComanche` on
Windows or `$XDG_DATA_HOME/OpenComanche` on Linux (normally
`~/.local/share/OpenComanche`). To keep existing progress, back up your
native profile and use a copy as the third argument below.

The supported packed CD executable is 67,221 bytes with SHA-256
`1fb8ec4023d8727a644685d49be64ca608bc2bdc12431cb4a00d6a0e8e653f4d`.

From PowerShell in the extracted Windows package, substitute your own paths.

```powershell
./comanche_enhanced.exe "D:/Games/Comanche" "E:/COMANCHE" "./enhanced-profile"
```

On Linux, install the SDL2 runtime and use the corresponding directories.

```sh
./comanche_enhanced /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./enhanced-profile
```

Use `comanche_faithful` with the same three path arguments for faithful mode.
Windows uses the supplied SDL2.dll and Windows Universal C Runtime. Linux
requires SDL2 2.0.10+, glibc 2.29 and libstdc++ providing GLIBCXX_3.4.26.
Mesh mode supports OpenGL 3.2 with automatic CPU fallback.

The earlier keyboard preview remains available as RC10, using the
`comanche_viewer` filename. [RC10 downloads](https://github.com/jckhng/OpenComanche/releases/tag/v0.1.0-preview1-rc10)

## Controls

| Context | Keys | Action |
|---|---|---|
| Menus | Arrows, Enter, Escape | Navigate, accept, return/settings |
| Flight | Arrows | Steer |
| Flight | E / D | Increase / decrease throttle |
| Flight | Tab / Enter | Acquire or cycle target |
| Flight | [ / ] | Select weapon |
| Flight | Space | Fire |
| Flight | Escape | In-flight settings |
| Flight | Alt-A | Abort to debrief |
| Session | P | Pause/resume outside pilot name entry |
| Enhanced | Right mouse drag / middle mouse | Look around / recenter |
| Enhanced | Alt+Enter | Toggle desktop fullscreen |
| Enhanced | Ctrl+F1 / Ctrl+F2 | Cycle FPS limit / toggle vsync request |
| Enhanced | Ctrl+F3 | Controller bindings, calibration and prompts |
| Enhanced | Ctrl+F4 | Master, music and effects/voice volume |
| Enhanced | Ctrl+F5 | Renderer, aspect, voxel scale, river water, FPS and VSync |
| Debrief | Escape | Return to operations |

Focus loss pauses flight and releases held controls. Resume with P after
returning. Controller and audio pages pause the session. Choose Apply and Save
to commit edits. Audio levels default to 100% and cover startup playback.
Enhanced imports `host-preferences.cfg` and saves to `host-preferences-v2.cfg`
in the same profile. The v0.2.0 preferences file stays intact.
[Full controls, presentation options and limits](PREVIEW.md)

## Desktop features and limits

Enhanced desktop adds widescreen terrain/model rendering, a look-around
cockpit, camera/entity interpolation, configurable controllers, button prompts,
saved window layout, FPS/vsync settings and independent audio levels. Flight
retains nominal 20 Hz pacing and recovered DOS CPU/device timing. Presentation
interpolation adds approximately one simulation interval of visual delay.

Voxel HD, Mesh and Indexed share the simulation. Scale and water changes
apply immediately after saving. Renderer and aspect changes require a restart.

Automated pilots completed all ten Comanche Training missions on Windows
and Linux under WSL. Pilot saves, backups and mixed audio matched across
platforms. All 100 missions have launch, abort and controlled progression
checks. Full playthroughs beyond Training remain unverified. Retained
DOSBox-X comparisons cover specific intervals on six completed routes.

The v0.3.0 Windows playtest covered Voxel HD movement, cockpit look-around,
fullscreen, river ripples, weapon audio, pause, victory and restart.
Dedicated high-DPI and physical Linux desktop testing remain open.
See [compatibility and known limits](PREVIEW.md#compatibility-and-known-limits).

**Experimental OpenXR** uses GPU terrain by default. It supports head tracking
and a surrounding cockpit. Use a keyboard or gamepad to fly. Headset performance,
terrain stability and comfort still need physical testing.
[OpenXR setup](PREVIEW.md#experimental-openxr-headset-host) · [Changelog and test coverage](CHANGELOG.md)

## Build and licensing

Use CMake 3.16+, a C++17 compiler and SDL2 development files. An extracted
runtime archive contains its source under `source/`.
[Windows and Linux build instructions](BUILDING.md)

[Runtime ownership and maintenance](ARCHITECTURE.md)

Developed with DOS RE Harness and DOSBox-X original comparisons. The native
runtime builds independently of the reverse-engineering tools.
[DOS RE Harness](https://github.com/jckhng/dos-re-harness)

Original project code retains the MIT grant in LICENSE-MIT. DBOPL and adapted
DOSBox-X audio/timing components use GPL-2.0-or-later, with license text in
COPYING. Original game data and trademarks remain subject to their owners'
rights. [Third-party notices](THIRD_PARTY.md)

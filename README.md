# OpenComanche

**v0.2.0 is the stable desktop release for Windows and Linux.** Each ZIP
includes both SDL2 players, buildable C++17 source and license notices.
You need your own supported Comanche CD installation and CD data. No game
files are included.

[Windows x64 ZIP](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0/comanche-0.2.0-windows-x64.zip) · [Linux x86-64 ZIP](https://github.com/jckhng/OpenComanche/releases/download/v0.2.0/comanche-0.2.0-linux-x86_64.zip) · [Release notes and checksums](https://github.com/jckhng/OpenComanche/releases/tag/v0.2.0)

Start with **Begin a Mission → Comanche Training → Oil Tank Holiday**.

## Development on main

[Build from source](BUILDING.md#cpu-voxel-terrain) for **Voxel HD** and the
**Ctrl+F5** graphics page. These changes are in development for v0.3.0.
The v0.2.0 downloads above use mesh terrain for enhanced flight.
[Stable source and instructions](https://github.com/jckhng/OpenComanche/tree/v0.2.0)

## Gameplay footage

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
| `comanche_enhanced` | Widescreen GPU/CPU desktop rendering, interpolated presentation and configurable SDL2 controls |
| `comanche_faithful` | Recovered indexed presentation, DOS keyboard routing and native audio settings |
| `comanche_openxr` | Experimental headset player available through an optional source build |

Windows adds `.exe`. The desktop archives contain the faithful and enhanced
players, matching source and license notices. Each executable fixes its mode.
The players share the canonical simulation, recovered CPU/device work and audio.
The faithful player has a dedicated indexed SDL2 host and link graph.

## Extract and play

Extract `comanche-0.2.0-windows-x64.zip` or
`comanche-0.2.0-linux-x86_64.zip` fully. Supply the installed DOS
directory containing `COMANCHE.EXE`, `COMANCHE.NAM` and campaign MIS files,
plus the `COMANCHE` payload directory from your CD. Use a separate writable
native profile directory. Keep uppercase resource filenames on Linux.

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
Enhanced GPU rendering uses OpenGL 3.2, with automatic CPU fallback.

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
| Enhanced source build | Ctrl+F5 | Renderer, aspect, voxel scale, river water, FPS and VSync |
| Debrief | Escape | Return to operations |

Focus loss pauses flight and releases held controls. Resume with P after
returning. Controller and audio pages pause the session. Choose Apply and Save
to commit edits. Audio levels default to 100% and cover startup playback.
Source builds import `host-preferences.cfg` and save to `host-preferences-v2.cfg`
in the same profile. The stable player's settings remain available.
[Full controls, presentation options and limits](PREVIEW.md)

## Desktop features and limits

Enhanced desktop adds widescreen terrain/model rendering, a look-around
cockpit, camera/entity interpolation, configurable controllers, button prompts,
saved window layout, FPS/vsync settings and independent audio levels. Flight
retains nominal 20 Hz pacing and recovered DOS CPU/device timing. Presentation
interpolation adds approximately one simulation interval of visual delay.

New Enhanced profiles on `main` use Voxel HD. It draws columns directly
from the original height and color maps on the CPU. Existing profiles keep
their renderer. Use **Ctrl+F5** to select Voxel HD, Mesh or Indexed, choose
**Apply and Save**, then restart. For slower CPUs try 75% world scale.
The cockpit and HUD retain the full viewport resolution.

Automated pilots completed all ten Comanche Training missions on Windows
and Linux under WSL. Pilot saves, backups and mixed audio matched across
platforms. All 100 missions have launch, abort and controlled progression
checks. Full playthroughs beyond Training remain unverified. Retained
DOSBox-X comparisons cover specific intervals on six completed routes.

A Windows playtest covered fullscreen, cockpit movement, controller
calibration and reconnect, audio levels, mission completion and restart.
Dedicated high-DPI testing and a physical Linux desktop test remain open.
See [compatibility and known limits](PREVIEW.md#compatibility-and-known-limits).

OpenXR has synthetic session/frame and SDL2/OpenGL tests. Headset performance,
terrain stability and comfort require further physical testing. VR development
is deferred. The experimental source-build option remains available.
[Changelog and test coverage](CHANGELOG.md)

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

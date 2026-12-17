# Building OpenComanche

Use CMake 3.16+, a C++17 compiler and SDL2 2.0.10+ development files. Obtain
dependencies separately through your toolchain or package manager.
The source root contains CMakeLists.txt. In a runtime archive, enter `source/`
before following these commands. CMake uses local dependencies.
Enhanced desktop GPU rendering requires OpenGL 3.2 at runtime. CMake enables
it when system OpenGL development files are available. Set
`COMANCHECD_BUILD_OPENGL=OFF` for a CPU-only desktop build. OpenXR SDK headers
are required only for `COMANCHECD_BUILD_OPENXR=ON`.

## Windows x64

The v0.3.0 Windows toolchain is MinGW-w64 GCC 13.2.0 with SDL2 2.32.10.
Use the SDL2 development package matching your compiler and architecture.
Place CMake and the compiler tools on PATH. Set `SDL2_DIR` to your SDK's
directory containing SDL2Config.cmake.

```powershell
cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DSDL2_DIR="$env:SDL2_DIR" `
  -DCOMANCHECD_BUILD_DIAGNOSTICS=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CMake copies SDL2.dll beside each player when using its imported SDL2 target. The MinGW player statically links its compiler runtimes. Keep the
shared SDL2 DLL beside the player.

```powershell
./build/comanche_faithful.exe "D:/Games/Comanche" "E:/COMANCHE" "./profile"
```

## Linux x86-64

Linux testing for v0.3.0 used GCC 9.4 and SDL2 2.0.10 on Ubuntu 20.04 under WSL.
Install your distribution's C++ toolchain, CMake, pkg-config and SDL2 development
package. On Debian/Ubuntu, the package names are build-essential, cmake,
pkg-config, libsdl2-dev and libgl1-mesa-dev for GPU desktop rendering.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCOMANCHECD_BUILD_DIAGNOSTICS=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/comanche_faithful /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./profile
```

The runtime uses the installed SDL2 and C++ libraries. Original resources keep
their uppercase filenames on case-sensitive filesystems.

## Player targets

Default desktop builds provide `comanche_faithful` and `comanche_enhanced`.
The enhanced player selects enhanced controls/preferences on launch.

```sh
./build/comanche_enhanced /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./enhanced-profile
```

A faithful-only build excludes enhanced sources, OpenGL discovery and OpenXR.

```sh
cmake -S . -B build-faithful -DCMAKE_BUILD_TYPE=Release \
  -DCOMANCHECD_BUILD_ENHANCED=OFF -DCOMANCHECD_BUILD_OPENXR=OFF \
  -DCOMANCHECD_BUILD_DIAGNOSTICS=OFF
cmake --build build-faithful --target comanche_faithful
```

Set `COMANCHECD_BUILD_OPENXR=ON` and provide
`COMANCHECD_OPENXR_INCLUDE_DIR` to add `comanche_openxr`. That executable
selects headset presentation automatically. `COMANCHECD_BUILD_ENHANCED=OFF`
can omit the enhanced desktop executable while building XR support.
Install copies each configured player, notices and buildable source. Release
archives include the complete source snapshot and per-file manifests.

The executable determines its mode. Matching legacy `--mode`/`--xr on`
arguments remain accepted. Cross-mode selections fail before resource loading
or profile writes. The published RC10 executable keeps its original name.

## Tests and installation

CTest runs resource-free suites, including desktop layout, CPU fallback and
real OpenGL checks. OpenGL checks skip under SDL dummy video.
Linux retains an existing controller test skip on SDL2 versions lacking its virtual
controller support.

Optional integration checks read your own supported game data. Run from the
repository root, substituting your directories. Use `.exe` on Windows.

```sh
./build/viewer_tests /path/to/installed/COMANCHE /path/to/cd/COMANCHE
./build/session_tests /path/to/installed/COMANCHE /path/to/cd/COMANCHE
./build/campaign_tests /path/to/installed/COMANCHE /path/to/cd/COMANCHE ./fresh-test-profile
```

The campaign check needs a new directory under an existing parent. It drives
all 100 briefings and success debriefs with controlled flight results, checks
locks and saves, then launches and aborts missions with the completed profile.
These checks cover progression separately from flying the missions to victory.

Installation produces the player, notices and matching source.

```sh
cmake --install build --prefix dist/OpenComanche
```

Use `-DBUILD_TESTING=OFF` for a player-only build. Set
`COMANCHECD_BUILD_DIAGNOSTICS=ON` to build the retained diagnostic tools.
Build and test artifacts belong in ignored output directories.

## Enhanced input and experimental OpenXR

Run `comanche_enhanced` to enable SDL2 GameController input
and presentation options. PREVIEW.md describes stick
tuning, high-resolution terrain/model presentation, camera interpolation,
integer/filtered scaling and the fullscreen shortcut. The Windows hardware
playtest covered controller calibration, reconnect and fullscreen. Dedicated
high-DPI and physical Linux desktop tests remain open.

The optional OpenXR host supports tracked stereo rendering, frame submission
and a spatial cockpit through SDL2/OpenGL. It requires independently installed
Khronos SDK headers to build. Both release archives include the experimental
player. See [headset setup](PREVIEW.md#experimental-openxr-headset-host)
for runtime requirements and limitations.

## Keyboard mission smoke test

The `sdl_keyboard_route` diagnostic exercises pilot entry, pause/focus recovery,
settings, a training mission, debrief and profile persistence using SDL2 key
events. Keep its window focused. Use fresh profile/output directories for play.

```sh
./build/sdl_keyboard_route INSTALLATION PAYLOAD_DIRECTORY TEST_PROFILE PLAY_OUTPUT play --mode enhanced --renderer gpu --fps 75
./build/sdl_keyboard_route INSTALLATION PAYLOAD_DIRECTORY TEST_PROFILE RESTART_OUTPUT restart --mode enhanced --renderer gpu --fps 75
```

Its test-only pilot samples completed flight frames, retains a live objective
and brakes toward a stand-off range even without a target lock. Unit regressions
cover lost-lock braking, pursuit changes and keyboard press/release scheduling.
Keep generated profiles and traces outside the source tree.

## CPU voxel terrain

Build `main` in Release mode with enhanced desktop and
`BUILD_TESTING` enabled. CPU voxels work with OpenGL disabled. Use your
own installation and CD directories and a separate writable profile.

```sh
./build/comanche_enhanced INSTALL CD PROFILE --scene-renderer voxel --renderer cpu --aspect widescreen --window-size 1920x1080 --fps 60
./build/voxel_tests INSTALL CD
./build/voxel_benchmark INSTALL CD spatial paced
./build/voxel_benchmark INSTALL CD spatial paced ripples
./build/voxel_benchmark INSTALL CD spatial river paced ripples 75
./build/voxel_benchmark INSTALL CD flat paced
```

`voxel_tests` runs synthetic checks without arguments. Supplying the paths
adds training data. A test-only reconstruction of the original distance
slices checks map sampling, colors and occlusion against faithful output.
The HD renderer uses world-grid crossings. Its tests measure ridge motion,
per-pixel depth and map colors through banked turns, wraparound, widescreen
framing and live cockpit pixels. The river tests check pause, shoreline
shading, map wrap, unchanged depth and exclusion of dry terrain.

An optional final `50`, `75` or `100` selects the voxel world scale in percent.
The benchmark uses a hidden 1920×1080 SDL2 window and 120 training snapshots.
Add `river` before `paced` for a synthetic low pass over the C1 river using
a fixed training snapshot and a moving camera.
After warm-up, `paced` presents 360 frames at 60 Hz. Check
`wall_fps` for actual pacing and `on_time` for submissions by their deadlines.
Omit `paced` to render the snapshots three times uncapped. Stage times include
scene rendering, cockpit composition and SDL2 submission. They exclude
snapshot capture, simulation, audio, display scanout and any frame limiter
sleep. Results depend on the SDL2 video driver and host load.

## Reproducing the v0.3.0 players

Use the `v0.3.0` tag or the extracted `source/` folder and the toolchains
above. Configure Release with diagnostics off, OpenXR on and the OpenXR
1.1.49 headers. Use Ninja on Windows or Unix Makefiles on Linux. Set
`SOURCE_DATE_EPOCH=1797098970` in the environment before configuring and
building. This fixes MinGW's executable link timestamp to the tested build.

```sh
cmake --build build --parallel --target comanche_enhanced comanche_faithful comanche_openxr
```

The launchers in `release/` go beside the three players in the ZIPs.
To check a full extraction with Python 3 and g++ on PATH, run
`python release/check_launcher.py /path/to/extracted/OpenComanche-0.3.0`.

Compare each executable with its entry in the ZIP's `manifest.json`.
The release checksums cover the packaged ZIPs.

## Source and redistribution

SOURCE_MANIFEST.json identifies the build version and source-file hashes,
excluding the manifest itself. Its baseline release and archive hashes
identify the earlier RC10 snapshot. Each runtime ZIP has a separate
`manifest.json` identifying its source snapshot and file hashes.
Canonical work accounting and simulation are shared across host modes.
Spatial observation hooks are opt-in. Release ZIPs contain matching source
and notices. The published RC10 tag retains its earlier source snapshot.

Player-supplied game files, native profiles, captures, SDKs and local build
configuration stay outside the published tree. Preserve LICENSE-MIT, COPYING
and the third-party notices when redistributing source or binaries.

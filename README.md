# xmesh

<p align="center">
  <img alt="Version" src="https://img.shields.io/github/v/release/TsukiNi22/xmesh">
  <img alt="CI" src="https://github.com/TsukiNi22/xmesh/actions/workflows/ci.yml/badge.svg">
  <img alt="Last commit" src="https://img.shields.io/github/last-commit/TsukiNi22/xmesh">
  <img alt="License" src="https://img.shields.io/github/license/TsukiNi22/xmesh">
</p>

> [!TIP]
> Documentation [TsukiNi22/xmesh](https://tsukini22.github.io/xmesh/docs/) (v1.2.0).

Turns photos or a phone walk-through into a 3D file in real units.
Sizes come from a marker, object, distance or phone; accuracy not yet verified.

> [!NOTE]
> Early version: the author never ran the engines or the Android app yet ([spike](docs/dev/SPIKE.md)).

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Windows](#windows)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [Workflows/Release](#workflowsrelease)
 - [License](#license)

## Features
- **Capture:** photos, video, computer camera, Android phone, ARCore room walk
- **Real scale:** printed marker, card or A4 sheet, measured distance, phone positions
- **Model:** cleanup, watertight solid, second pass merge, gaussian splats
- **Results:** GLB, OBJ, PLY, STL, measures, floor plan, scan comparison
- **Interfaces:** command line, terminal, Qt window, web viewer
- **Private:** everything stays on your machines, paired with a code

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xmesh`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Programs run by xmesh, installed by you (`xmesh --doctor` checks them):

| Program | Used for |
| ------- | -------- |
| [COLMAP](https://colmap.github.io) | every rebuild |
| [OpenMVS](https://github.com/cdcseacave/openMVS) | mesh and texture (default engine) |
| [AliceVision](https://alicevision.org) | other engine |
| [FFmpeg](https://ffmpeg.org) | videos, cameras |
| [Brush](https://github.com/ArthurBrussee/brush) | gaussian splats |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| clang | C++20 | `clang` | `clang` |
| CMake | 3.20 | `cmake` | `cmake` |
| libutils | 5.0 | `libutils-dev` | `libutils-dev` |
| libx | 0.8 | `libx libx-ui-dev` | `libx libx-ui-dev` |
| OpenSSL | 3 | `openssl-devel` | `libssl-dev` |
| nlohmann/json | 3 | `json-devel` | `nlohmann-json3-dev` |
| toml++ | 3 | `tomlplusplus-devel` | `libtomlplusplus-dev` |
| Qt, optional (window) | 6.4 | `qt6-qtbase-devel` | `qt6-base-dev` |
| OpenCV, optional (markers, masks) | 4.7 | `opencv-devel` | `libopencv-dev` |

## Packages
> [!NOTE]
> `xmesh-pre` is the pre-release channel.

| File Name | Content |
| --------- | ------- |
| `xmesh` | program, desktop entry, completions |
| `mingw64-xmesh` | Windows program, MinGW sysroot |
| `xmesh-windows-x64.zip` | Windows program with its DLLs |
| `xmesh-windows-x64-setup.exe` | Windows installer |
| `xmesh.apk` | Android application |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xmesh.git
cd xmesh
```

### Build & install
```bash
export BUILD_DIR=build
cmake -S . -B $BUILD_DIR -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build $BUILD_DIR --target install --parallel $(nproc)
```

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Limited to fedora-based (rpm), debian-based (deb) and arch-based (pacman) systems.

The script adds the package repository, imports its key, then installs.

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xmesh/main/setup.sh | bash -s -- --install
```
or with `wget`:
```bash
wget -qO- https://raw.githubusercontent.com/TsukiNi22/xmesh/main/setup.sh | bash -s -- --install
```

| Argument | Effect |
| -------- | ------ |
| `--install` | installs after adding the repository |
| `--no-sudo` | runs without `sudo`, as root |

## Windows

**Install:** from the [latest release](https://github.com/TsukiNi22/xmesh/releases/latest), checked against `SHA256SUMS` (`Get-FileHash`).

| File | Use |
| ---- | --- |
| `xmesh-windows-x64-setup.exe` | installs: Start menu, uninstaller, firewall (`/S`: silent) |
| `xmesh-windows-x64.zip` | unzip, run `xmesh.exe` there |

The firewall rule opens TCP 47290 on private and domain networks, for `xmesh serve`. Projects stay in `%LOCALAPPDATA%\xmesh` after an uninstall.

`/D=<folder>` installs into another, empty folder. An update is refused while xmesh runs.
The uninstaller removes only its own files.

> [!NOTE]
> Nothing is signed: SmartScreen warns on the first start (*More info*, then *Run anyway*).

**Cross build from Linux:** MinGW-w64 toolchain, `mingw64-libx*` and the `mingw64-` packages of the [dependencies](#dependencies).

```bash
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized
cmake --build build-win --parallel 4

# zip and setup with the scripts of a libx checkout (zip, mingw32-nsis, mingw64-qt6-qtsvg)
export BUNDLE_QT_PLUGINS=imageformats/qjpeg.dll
../libx/ci/scripts/bundle-windows.sh xmesh.exe build-win/xmesh-windows-x64.zip LICENSE THIRD_PARTY_NOTICES.md
../libx/ci/scripts/make-setup.sh --name xmesh --icon cmake/windows/xmesh.ico --license LICENSE \
    --shortcut 'xmesh|--gui' --firewall TCP:47290 build-win/xmesh-windows-x64.zip
```

**Limits on Windows:**
- Built without OpenCV: no printed markers, no turntable masks.
- Greyed with the reason: markers and turntable (window), markers (web).

## Usage
```bash
xmesh new cube                          # a project
xmesh import cube ~/photos/cube         # photos, a video or a folder
xmesh build cube --quality normal
xmesh scale cube --marker 100           # side of the printed markers, in mm
xmesh clean cube --floor --solid        # closed, ready to print
xmesh export cube cube.stl
xmesh measure cube                      # surface and volume
xmesh view cube --web
xmesh serve                             # builds for a phone or another computer
```

### Good capture
1. Print the marker at 100 %: 100 mm, 150 mm+ for rooms; check it.
2. Lay it flat, matte, unbent, fully visible; on a turntable, turning along.
3. 40 to 80 photos, two heights, 70 % overlap; marker 120 px+ on 8.
4. Soft light, sharp unburnt marker, nothing moving, same zoom, locked focus.
5. Measure a second known length (A4 sheet): the only proof of scale.

`serve` shows a pairing code. A device typing it also needs a `y` on that terminal within 60 s.
`--no-confirm` accepts the code alone.

| Command | Opens |
| ------- | ----- |
| `xmesh` | Qt window, terminal interface without display |
| `xmesh --tty` | terminal interface |
| `xmesh --help` | every command and option |

Settings are in `~/.config/xmesh/settings.toml`, projects in `~/.local/share/xmesh/projects`.

More: [turntable, rooms, splats](readme/usage.md), [compute on another machine](readme/link.md), [Android app](readme/android.md).

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
android/check.sh                        # Java of the Android app
```

## Workflows/Release
### Workflows
- `ci.yml`: lint, tests, packages, APK, release and docs, on the workflows of libx

### Pre-Release (unstable)
Tag `vX.Y.Z-pre`, or `[build]` in the commit message.
`[windows]` in the commit message builds and tests the packages and the APK, nothing is published.

### Release (stable)
Tag `vX.Y.Z`.

## License
[MIT](LICENSE), [third party notices](THIRD_PARTY_NOTICES.md).

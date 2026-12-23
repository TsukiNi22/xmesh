# xmesh: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
Scan an object or a place with a camera or a phone.
Get a 3D file with colours and real dimensions, without any cloud service.

## Users
Makers (3D printing, measuring a part), people recording a room, game or 3D hobbyists.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| Polycam, KIRI Engine, RealityScan (phone apps) | easy capture | paid tiers or cloud, no own compute |
| Scaniverse | free, on device | closed, phone only |
| Meshroom, COLMAP, OpenMVS | open, high quality | expert tools, no capture, no scale help |
| Brush | open splat trainer, desktop and Android | not a mesh tool |

Gap: one open tool doing capture, scale, deferred compute on your own machine and export.

## Honest limits first
- Without a depth sensor, a phone scan is photogrammetry: shiny, transparent and uniform surfaces fail.
- One camera alone has no scale: it comes from poses, a known object or a measure.
- It is not a metrology tool; accuracy is to be measured and shown, not promised.
- This is the riskiest project of the set.

## Capture and compute are separate
A capture is one file `(assumed: .xcap, a zip)`:
```text
manifest.toml      version, device, mode
images/            frames or video
camera.json        intrinsics
poses.json         ARCore poses and IMU, when the device has them
scale.json         marker, reference object or measured distances
```
It can be rebuilt later, with a newer engine, or on another machine.
Copy the file, or send it through a built-in link (libx pairing code, TLS). The model and its log come back.

## Modes

| Mode | How | Note |
| ---- | --- | ---- |
| Object | walk around it, or turn it in front of a fixed camera | fixed camera needs the background removed |
| Place | walk through with the phone | ARCore gives poses and scale (Android) |
| Import | existing photos or video, webcam | no sensor data |

## Scale

| Source | When | Set by |
| ------ | ---- | ------ |
| ARCore poses | supported Android phone | automatic |
| Printed marker (ArUco) | marker in the scene, can be moved between passes | size by slider or typed value |
| Reference object | bank card, A4 sheet | pick the object, click its corners |
| Measured distance | always | click two points, type the length |
| None | always | allowed, file marked "unscaled" |

The app offers what the capture allows and can correct the scale afterwards.

## Features

| Feature | Milestone |
| ------- | --------- |
| Import photos / video, rebuild an object on the PC | M1 |
| Scale tools, GLB / OBJ / PLY / STL export, 3D viewer | M1 |
| Android capture with live guide (coverage, blur) | M2 |
| Secure transfer to a compute machine, job queue, resume | M2 |
| Turntable mode with masks, merge of several passes | M3 |
| Cleanup: crop, floor removal, holes, decimation, printable mesh | M3 |
| Place mode with ARCore | M4 |
| Measure distances, areas, volumes | M4 |
| Gaussian splat output | M5 |
| 2D floor plan (SVG / PDF), comparison of two scans | M6 |

Every feature is wanted; "both modes in the first version" means M1 to M4 before calling it `v1.0.0`.

## Engines
Best result usable commercially, in a reasonable time. Heavy set on desktop, reduced set in the APK.

| Stage | Desktop | APK | Licence |
| ----- | ------- | --- | ------- |
| Camera poses | COLMAP | ARCore | BSD / ARCore terms |
| Dense + mesh + texture | OpenMVS as a separate, optional program; COLMAP dense | preview mesh from poses and depth `(assumed)` | AGPL / BSD |
| Fallback without AGPL | AliceVision | - | MPL 2.0 |
| Splats | Brush | Brush on strong phones `(to check)` | Apache 2.0 |
| Markers, image tools | OpenCV | OpenCV | Apache 2.0 |

- OpenMVS stays outside the binary (no linking): xmesh stays MIT. Its AGPL applies to who distributes it.
- Models with non-commercial licences (ex: some VGGT releases) are excluded.
- Dense stereo of COLMAP needs CUDA; on a small GPU (4 GB) the image size must be capped.
- Brush calls itself a proof of concept: keep it replaceable.

## Platforms

| Part | Linux | Windows | Android | Web | macOS |
| ---- | :---: | :-----: | :-----: | :-: | :---: |
| Compute | first | next | preview only | - | not a target |
| Capture | webcam, import | next | M2 | import only | not a target |
| GUI / viewer | first | next | M2 | M2 | - |
| TTY | jobs and export | next | - | - | - |

## Architecture
```text
include/xmesh/ and src/xmesh/
  core/        project, capture file, settings
  capture/     camera/, import/, sensors/, guide/
  recon/       engine interface, colmap/, openmvs/, alicevision/, splat/
  scale/       marker/, reference/, measure/
  mesh/        clean/, merge/, measure/, plan/, compare/
  export/      glb/, obj/, ply/, stl/, splat/
  compute/     jobs/, node/, transfer/
  ui/{gui,tty}/
web/           viewer (three.js, as xnote)
android/       camera + ARCore
tests/
```
Reused: libx (security, net, ui, web, apk, app), 3D viewer approach of xnote.

## Security and privacy
- A scan of a home is private: everything stays on your machines, no telemetry, no upload service.
- Compute link: pairing code, trust list, jobs accepted only from paired devices.
- A compute node parses files received from others: strict checks, size limits, no paths from the archive.
- Camera permission shown; no capture without a visible indicator.

## Risks

| Risk | Answer |
| ---- | ------ |
| Small GPU and shared RAM on a normal PC | memory caps, resumable stages, remote compute |
| Very heavy dependencies to package and cross-compile | engines as downloadable add-ons `(assumed)` |
| Mixed quality | live guide, quality report, clear failure reasons |
| ARCore only on some phones, needs Google services | photo mode always available |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xmesh`; capture file and deferred compute, local or remote by code |
| 1 | Both modes; best free engines; heavier on desktop, reduced in the APK |
| 1 | Scale by every available method; GLB, OBJ, PLY, STL, splat |
| 2 | All seven extra tools kept |

## Open points
- `xmesh` exists on PyPI and on GitHub (unrelated).
- USDZ export: not chosen, parked.
- Windows compute: which engines ship as binaries.

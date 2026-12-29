# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## v1.2.0 - 2026-12-25
### Added
- `xmesh serve --no-confirm`: the pairing code alone is enough
- Floor plan of a scanned room, as SVG or PDF at a round scale (`xmesh plan`, terminal menu, Qt window, web viewer)
- Comparison of two scans of one place: what appeared, moved or is gone, as figures and as coloured models (`xmesh compare`, terminal menu, Qt window, web viewer)
- Packages (RPM, DEB, MinGW, Windows zip), CI workflows, `setup.sh`, shell completions, desktop entry, HTML documentation
- Windows installer `xmesh-windows-x64-setup.exe` (made by libx): Start menu, firewall rule of the private networks; refuses a folder holding other files, its uninstaller removes only what it installed
- Windows zip with every DLL, Qt plugins and licences; an unresolved DLL fails the build
- CI: setup and zip cross built, then installed, run and uninstalled on a real Windows before anything is published
- Windows: UTF-8 console; without OpenCV the markers and the turntable are greyed with the reason; without OpenGL 3.3 the 3D view stays empty

### Changed
- Marker sheet: a 150 mm check bar with its length, to verify the print
- Marker side proposed by default: 100 mm in the window, the web page and the examples
- README: how to capture for a right scale; accuracy not yet verified
- Real scale: a doubted scale is told with the value, the limit and what to do (CLI, window, web page): few or clustered phone positions, a small or uneven marker, measures or object corners that disagree
- Real scale: phone positions far from the others are left out of the fit
- Printed markers: used when seen well on 4 photos or more; a photo that does not agree with the others is not used
- Comparison of two scaled scans: tells their size difference, neither is resized
- Compute link: a new device needs a yes on the terminal of `serve` by default; refused after 60 s, without a terminal or while another one waits; an accepted device opens with its secret without a question, a typed code is asked again
- Compute link: tighter limits until a link is paired; open links and waiting jobs follow the changes of `xmesh devices`
- Compute link: a cut upload, download or connection is retried by itself (phone, web, command line) and goes on at its offset for 1 hour; sending twice makes one job
- Compute link: models and logs are fetched by pieces of 1 MiB (`?offset=`, `X-File-Size`)
- Empty views say what to do first; panels that need a model stay hidden until there is one
- Window: photos and a capture file are dropped in, projects are searched, size and place are remembered
- Web page: projects are searched; an unbuilt project says what to do next
- Terminal: an empty list says how to start, a wrong choice is told, menus fit 80 columns
- Phone: the capture screen says how to start, its buttons fit a narrow screen
- Requires libx 0.8: its worker thread, SHA-256, async routes and pinned connection
- Printed markers: read by a task with progress and cancel (window, web, terminal); reading the photos takes longer
- Android app: a scanned code reaches the web page without passing by its address

### Fixed
- Printed markers: sides no longer read too short on soft or bright photos
- Printed markers: a declared marker wins over the positions of the phone
- Printed markers: when they are not found, an error says so and the scale is kept
- Compute node: hashing and file reads left the network loop (worker thread)
- Compute node: HTTP requests of the API are answered off the network loop too
- Compute node: digest advanced per piece, reads and queued bytes bounded
- Compute node: partial uploads removed on error, disconnect or 1 hour idle
- Android app: a download that fails leaves no half written model

## v1.1.0 - 2026-12-23
### Added
- Gaussian splats: `xmesh splat` trains them with Brush from the cameras of a built model; shown as points in the Qt window and the web viewer, exported as `.splat` or `.ply`, in the scale of the model
- Android room walk: what the depth sensor already saw shows as points over the camera, and its coarse mesh goes into the capture (`preview.ply`)

## v1.0.0 - 2026-12-23
### Added
- Room mode of the Android app with ARCore (phones that have it): photos taken while walking, the walked positions saved with them, the model scaled from these positions without any measure
- Measures: length, perimeter, area, height and volume of picked points, surface and volume of a model (`xmesh measure`, Qt window, web viewer)
- `android/fetch_arcore.sh`: the ARCore library, checked against its published sum
### Changed
- The Android app needs a shell of libx that takes `.aar` libraries (`AARS` of `app.conf`)

## v0.3.0 - 2026-12-23
### Added
- Turntable captures: the object turns in front of a still camera; masks of the photos from a picture of the empty scene, or without one (`xmesh masks`, needs OpenCV)
- Second pass: `xmesh merge` aligns the model of another capture and adds what it saw, with points picked by hand when the automatic fit fails
- Cleanup: crop, floor removal, loose pieces, holes, smoothing, fewer triangles, closed solid for printing (`xmesh clean`), undone with `--reset`
- The same in the Qt window and the web viewer, turntable mode in the Android app

## v0.2.0 - 2026-12-23
### Added
- Capture file `.xcap`: `xmesh import` reads it, `xmesh export` writes it
- Compute link: `xmesh serve` on the machine that builds, `send`, `jobs` and `devices` on the others; pairing code, pinned certificate, trust list, resumed uploads, one job at a time, the queue kept on the disk
- Web page of a node: send a capture file, follow the jobs, see and download the models
- Android app: capture with a live guide (coverage, blur), object or place, visible capture indicator; sending to a node, resumed

## v0.1.0 - 2026-12-23
### Added
- Projects: import of photos, a video or a folder; capture with a camera of the computer
- Rebuild: COLMAP camera poses, then OpenMVS, COLMAP dense or AliceVision, behind one engine interface; an interrupted build goes on where it stopped
- Scale: printed ArUco markers, reference object (card, A4), measured distance; a model without one is marked `unscaled`
- Export: GLB, OBJ, PLY, STL
- Interfaces: command line, terminal menu, Qt window, web viewer (loopback, one-time link)
- `--doctor`, `--json`, completions of bash, zsh and fish
- Spike script of the engines ([`docs/dev/SPIKE.md`](docs/dev/SPIKE.md)), not run yet

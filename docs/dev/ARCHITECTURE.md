# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xmesh/
├── include/xmesh/ · src/xmesh/ · tests/
│   ├── core/                 no interface
│   │   ├── capture/          capture file, import, quality guide
│   │   ├── scale/            marker, reference object, measured distance, poses
│   │   ├── recon/            engine interface: colmap, openmvs, alicevision, splat
│   │   ├── mesh/             cleanup, merge, measure, floor plan, comparison
│   │   ├── export/           GLB, OBJ, PLY, STL, splat
│   │   └── compute/          job queue, resume, remote node, transfer, worker thread
│   ├── platform/             linux/, windows/: camera, engine processes
│   └── ui/
│       ├── tty/              jobs and exports
│       └── gui/              Qt window and viewer
├── web/                      3D viewer
├── android/                  camera, ARCore, capture guide, preview
├── cmake/                    packaging, desktop entry, completions
├── docs/ · readme/           pages, detail of the README
└── setup.sh · xsuite.toml    package repository, entry of the suite
```

| Replaced by libx | In xmesh |
| ---------------- | -------- |
| `security` + `net` | pairing and transfer of `compute/` |
| `web`, `ui` | viewer pages, theme |
| `apk` shell | base of `android/` (camera and QR hooks) |
| `app`, `suite` | settings, logs, worker of the node, packaging |

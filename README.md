# xmesh

Turns photos or a phone walk-through into a 3D file at real scale.

> [!NOTE]
> Early version: not released, the engines and the Android app were never run by the author yet (see [the spike](docs/dev/SPIKE.md)).

## Features
- **Sources:** photos, a video, a folder, a camera of the computer or of an Android phone
- **Rooms:** walk with an ARCore phone, the model comes out at real scale
- **Measures:** lengths, areas and volumes on the model, indications rather than surveying
- **Floor plan:** walls of a room cut at a chosen height, SVG or PDF at a round scale
- **Comparison:** what appeared, moved or is gone between two scans of one place
- **Splats:** gaussian splats trained with Brush from the same cameras, for the looks of a scene
- **Preview on the phone:** during a room walk, what the depth sensor already covered
- **Turntable:** masks of a turning object, merge of a second pass (object laid another way)
- **Cleanup:** floor, loose pieces, holes, decimation, watertight solid to print
- **Compute link:** send a scan to a stronger machine, fetch the model and its log back
- **Scale:** printed marker, reference object (card, A4) or measured distance
- **Rebuild:** COLMAP with OpenMVS, COLMAP dense or AliceVision, resumed after an interruption
- **Export:** GLB, OBJ, PLY, STL
- **Interfaces:** command line, terminal, Qt window, web viewer
- **Private:** everything stays on your machines, paired with a code, no telemetry

## Usage
```bash
xmesh new cube                          # a project
xmesh import cube ~/photos/cube         # photos, a video or a folder
xmesh build cube --quality normal
xmesh scale cube --marker 40            # side of the printed markers, in mm
xmesh clean cube --floor --solid        # closed, ready to print
xmesh export cube cube.stl
xmesh measure cube                      # surface and volume, --points for picked places
xmesh view cube --web
```

Gaussian splats of a built model (needs [Brush](https://github.com/ArthurBrussee/brush) and a model built with the `openmvs` or `colmap-dense` engine):

```bash
xmesh splat cube
xmesh export cube cube.splat
```

Floor plan of a room, then what changed since another scan of it:

```bash
xmesh plan room room.pdf                # cut 1.2 m above the floor, --cut to choose
xmesh compare room room-later           # --tolerance to choose what counts as a change
```

A small object on a turntable, then a second pass laid on its side:

```bash
xmesh new cup --mode turntable
xmesh import cup ~/photos/cup
xmesh masks cup --background empty.jpg  # the scene without the object
xmesh build cup
xmesh merge cup cup-side                # another project, built the same way
xmesh clean cup --reset                 # back to the model of the build
```

Build on another machine:

```bash
xmesh serve                             # on the machine that builds: shows its link and pairing code
xmesh send cube node --code K7F-29Q-XM4 # on yours: upload, follow, fetch cube.glb and its log
xmesh jobs node                         # later: list, get, cancel or remove the jobs
```

The Android app is built on the shell of [libx](https://github.com/TsukiNi22/libx) from [`android/app.conf`](android/app.conf):

```bash
android/fetch_arcore.sh                 # once: the ARCore library, from Google
build_apk.sh android/app.conf           # script of the libx shell
```

The room walk uses [Google Play Services for AR](https://play.google.com/store/apps/details?id=com.google.ar.core), under Google's terms and privacy policy. Without it, the photo modes work the same.

`xmesh --help` lists every command, `xmesh --doctor` checks the programs it needs: COLMAP, OpenMVS or AliceVision, FFmpeg, Brush for the splats.

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)

## License
[MIT](LICENSE)

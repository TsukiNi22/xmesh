# xmesh

Turns photos or a phone walk-through into a 3D file at real scale.

> [!NOTE]
> Early version: not released, the engines were never run by the author yet (see [the spike](docs/dev/SPIKE.md)).

## Features
- **Sources:** photos, a video, a folder, or a camera of the computer
- **Scale:** printed marker, reference object (card, A4) or measured distance
- **Rebuild:** COLMAP with OpenMVS, COLMAP dense or AliceVision, resumed after an interruption
- **Export:** GLB, OBJ, PLY, STL
- **Interfaces:** command line, terminal, Qt window, web viewer
- **Private:** everything stays on your machines, no telemetry

## Usage
```bash
xmesh new cube                          # a project
xmesh import cube ~/photos/cube         # photos, a video or a folder
xmesh build cube --quality normal
xmesh scale cube --marker 40            # side of the printed markers, in mm
xmesh export cube cube.stl
xmesh view cube --web
```

`xmesh --help` lists every command, `xmesh --doctor` checks the programs it needs: COLMAP, OpenMVS or AliceVision, FFmpeg.

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)

## License
[MIT](LICENSE)

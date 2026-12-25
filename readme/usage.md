# Usage by case

## Turntable
A small object turns, the camera stays. A second pass, object laid another way, adds what was hidden.

```bash
xmesh new cup --mode turntable
xmesh import cup ~/photos/cup
xmesh masks cup --background empty.jpg  # the scene without the object
xmesh build cup
xmesh merge cup cup-side                # another project, built the same way
xmesh clean cup --reset                 # back to the model of the build
```

## Rooms
Walk the room with an ARCore phone ([Android app](android.md)): the model comes out at real scale.

```bash
xmesh plan room room.pdf                # cut 1.2 m above the floor, --cut to choose
xmesh compare room room-later           # --tolerance: what counts as a change
```

## Doubted scale
`scale`, `show`, the window and the web page print `warning:` lines: value, limit, what to do.

| Scale from | Warned when |
| --- | --- |
| phone | under 10 positions, over 20 % left out, under 0.5 m walked |
| marker | under 4 good photos, under 60 px, sides over 1 % apart |
| measures, card, A4 | over 1 % apart |
| `compare`, both scaled | sizes over 1 % apart, neither resized |

## Splats
Needs [Brush](https://github.com/ArthurBrussee/brush) and a model built with `openmvs` or `colmap-dense`.

```bash
xmesh splat cube
xmesh export cube cube.splat
```

## Measures
Lengths, areas and volumes are indications, not surveying.

```bash
xmesh measure cube                      # whole model
xmesh measure cube --points '0,0,0;1,0,0;1,1,0' --height '0,0,1'
```

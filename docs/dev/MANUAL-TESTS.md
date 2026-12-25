# Manual tests

What no unit test covers. None was done yet.

## Engines
- Run [the spike](SPIKE.md) on real photos, then `xmesh build` with each engine installed
- Interrupt a build with Ctrl+C, run it again: it goes on

## Interfaces
- `xmesh` menu and `xmesh view <name>` (Qt window, then `--web`): import, build, measure, export
- Open the four exports in a viewer: size in metres, upright

## Compute link
- `xmesh serve` on one machine, `xmesh send` from another: pairing, upload, progress, model and log
- Cut the network during `xmesh send`: the node drops the partial file in `uploads/`, sending again starts over
- Stop `xmesh send` with Ctrl+C during the upload: no `.part` file stays on the node
- Upload a capture of several GB while a second client lists the jobs: answers stay immediate
- Stop `serve` during a job, start it again: the job goes on
- `serve`: a new device is asked on the terminal (y accepts, Enter or 60 s of silence refuses), a second `send` without `--code` is not asked again
- `serve` while a question is open: a second device is refused; without a terminal (`serve < /dev/null`): every new device is refused
- `serve --no-confirm`: the code alone; `devices revoke <id>` closes its access
- Web page of the node in a browser: pair, send a `.xcap`, show and download the model; typing the code again asks again on the terminal

## Marker scale
- Print `xmesh marker` at 100 %: the check bar is 150 mm on the ruler
- Scan in soft light, then in dim light: the marker is found, a second known length matches the tape

## Turntable, merge and cleanup
- Turntable scan of a small object, masks with and without the empty shot: the object alone is rebuilt
- Two passes of it (standing, on its side), `xmesh merge`; when the fit fails, again with `--points` and `--onto`
- `xmesh clean --floor --solid`, export STL, open it in a slicer: watertight, right size, print it

## Android
- Turntable mode: empty shot first, one photo every 1.5 s while the object turns
- Install the APK built by CI (needs the keystore secrets)
- Scan an object, then a room: coverage and blur guide, indicator visible while capturing
- Leave with the back gesture: keep, delete or continue
- Deny the camera permission
- Pair by QR code, send the capture, cut the Wi-Fi mid upload, send again: it resumes
- Phone: download a model larger than 100 MiB
- Save a model to the downloads of the phone

## Splats
- `xmesh splat <name>` with a current Brush release: the arguments of `programs.brush_arguments` are accepted, `model/splat.ply` is written; interrupt and run again
- Splats shown in the window and the web viewer match the model (same place, same size); export `.splat`, open it in a web splat viewer

## Room walk (ARCore)
- Phone with ARCore: the "ARCore" button shows on an empty room capture; photos are taken while walking, none while standing still or turning fast
- Phone without it, or install refused: the message, and the photo mode still works
- Build the capture: scale `poses`, a known wall within a few cm of the tape
- Leave with back: keep, delete or continue
- Phone with depth: green points stay on the walls while walking around them; save, open `capture/preview.ply`: the room, triangles facing inwards
- Phone without depth: no points, the walk works the same

## Measures
- Window and web viewer: points around a table top (length, perimeter, area), one above it (height, volume), "Whole model" on an open and on a closed model
- Compare three measures with a tape and write the gap down

## Floor plan and comparison
- `xmesh plan` of a scanned room, SVG and PDF: printed at 100 %, the scale bar and two walls match the tape; a cut through furniture, then one above it
- Scan a room twice, move a chair and remove a box between them, `xmesh compare`: the chair and the box are red, the walls green; same from the Qt window and the web viewer

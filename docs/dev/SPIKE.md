# M0: spike of the engines

**Not run yet.** It needs your photos and your computer. The code of M1 and later does not depend on the
result: the engines are behind one interface ([`Engine.hpp`](../../include/xmesh/core/recon/Engine.hpp)), so a
no-go changes `core/recon/` only.

## Photos to take

- One matte, textured object (no glass, no chrome, no uniform plastic).
- A calibration cube of a known size next to it, or the object itself measured with a caliper.
- 60 to 120 photos: two full turns at two heights, neighbours overlapping by 70 % or more.
- Same zoom for every photo, object lit evenly, no motion blur.

## Run

```bash
python3 scripts/spike.py ~/photos/cube --out /tmp/spike-cube
```

The work folder must be new or empty. Add `--openmvs-bin <folder>` when the OpenMVS programs are not in
`PATH`, `--no-gpu` without an NVIDIA card (densification then dominates the time).

It writes `report.md`, `report.json` and `spike.log` in the work folder.

## What is measured

| Measure | How |
| ------- | --- |
| Time of each step | wall clock |
| Peak memory of each step | resident memory of the whole process tree, sampled twice a second |
| Peak GPU memory | `nvidia-smi`, minus what was used before the step |
| Registered images | `colmap model_analyzer` |
| Mesh size | faces of the textured PLY |

## Thresholds

| Criterion | GO when | Checked by |
| --------- | ------- | ---------- |
| Registered photos | 80 % or more | script |
| Whole chain | 60 minutes or less for 100 photos | script |
| Peak memory | 75 % of the physical memory or less | script |
| Peak GPU memory | no out of memory failure | script (the step fails) |
| Textured mesh | 100 000 faces or more | script |
| Size after scale by one measured distance | error of 1 % or 0.5 mm at most on a second distance | by hand |
| Visual quality | no hole on the matte surfaces, texture readable | by hand |

The values live in the constants of `scripts/spike.py`: change both together.

## If it is a no-go

| Cause | First thing to try |
| ----- | ------------------ |
| Memory or time of the dense step | `--max-image-size 1600`, then the `preview` quality of xmesh |
| Few registered photos | more overlap, more texture around the object, a second pass |
| No NVIDIA card | OpenMVS on the processor, or a second computer as compute node (M2) |
| OpenMVS unusable | the COLMAP dense backend (CUDA) or AliceVision, both already behind the interface |

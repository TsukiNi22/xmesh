#!/usr/bin/env python3
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  23/12/2026 by Tsukini

File Name:
##  spike.py

File Description:
##  M0 spike: COLMAP + OpenMVS on a folder of photos, times and memory measured, go / no-go
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

##### Import #####
# Import that can't be in the try
from sys import exit, stderr

# Import that can be checked
try:
    from argparse import ArgumentParser, Namespace # Used to read the arguments
    from subprocess import Popen, run, STDOUT, DEVNULL # Used to run the engines
    from threading import Event, Thread # Used to sample the memory while a step runs
    from dataclasses import dataclass, asdict # Used for the measures
    from time import monotonic # Used to time the steps
    from shutil import which # Used to find the programs
    from pathlib import Path # Used for the files
    from typing import Any # Used for the report
    import json # Used to write the report
    import os # Used to read /proc
except ImportError as e:
    stderr.write(f"Import Error ({__file__}): {e}\n")
    exit(255)

# Check if the program is call and not imported
if __name__ != "__main__":
    stderr.write(f"The {__file__} can only be executed and not imported!\n")
    exit(255)

##### Const #####
OK: int = 0
KO: int = 1
# Thresholds of docs/dev/SPIKE.md, keep both in step
MIN_REGISTERED: float = 0.80 # registered images / photos
MAX_MINUTES_PER_100: float = 60.0 # whole chain, for 100 photos
MAX_RAM_SHARE: float = 0.75 # peak resident memory / physical memory
MIN_FACES: int = 100_000 # faces of the textured mesh
SAMPLE_SECONDS: float = 0.5
EXTENSIONS: tuple[str, ...] = (".jpg", ".jpeg", ".png")

##### Class #####
@dataclass
class Measure():
    """
        One step of the chain
    """
    name: str
    seconds: float = 0.0
    ram_mib: float = 0.0 # peak of the process tree
    gpu_mib: float = 0.0 # peak of the card, minus what was used before
    code: int = 0

##### Tools #####
def tree_rss_mib(root: int) -> float:
    children: dict[int, list[int]] = {}
    rss: dict[int, int] = {}

    for entry in Path("/proc").iterdir():
        if not entry.name.isdigit():
            continue
        try:
            fields = (entry / "stat").read_text(encoding="utf-8").rsplit(")", 1)[1].split()
            pages = int((entry / "statm").read_text(encoding="utf-8").split()[1])
        except (OSError, IndexError, ValueError):
            continue # the process ended while being read
        children.setdefault(int(fields[1]), []).append(int(entry.name))
        rss[int(entry.name)] = pages

    total = 0
    pending = [root]
    while pending:
        pid = pending.pop()
        total += rss.get(pid, 0)
        pending.extend(children.get(pid, []))
    return total * os.sysconf("SC_PAGE_SIZE") / (1024 * 1024)

def gpu_used_mib() -> float:
    if which("nvidia-smi") is None:
        return 0.0
    result = run(["nvidia-smi", "--query-gpu=memory.used", "--format=csv,noheader,nounits"], capture_output=True, text=True, check=False)
    values = [float(line) for line in result.stdout.split() if line.replace(".", "", 1).isdigit()]
    return max(values, default=0.0)

def run_step(name: str, command: list[str], log: Path) -> Measure:
    measure = Measure(name)
    done = Event()
    baseline = gpu_used_mib()
    start = monotonic()

    print(f"== {name}", flush=True)
    with open(log, "ab") as output:
        output.write(f"== {name}: {' '.join(command)}\n".encode())
        output.flush()
        process = Popen(command, stdout=output, stderr=STDOUT, stdin=DEVNULL)

        def sample() -> None:
            while not done.wait(SAMPLE_SECONDS):
                measure.ram_mib = max(measure.ram_mib, tree_rss_mib(process.pid))
                measure.gpu_mib = max(measure.gpu_mib, gpu_used_mib() - baseline)

        sampler = Thread(target=sample, daemon=True)
        sampler.start()
        try:
            measure.code = process.wait()
        except KeyboardInterrupt:
            process.terminate()
            process.wait()
            raise
        finally:
            done.set()
            sampler.join()
    measure.seconds = monotonic() - start
    return measure

def chain(args: Namespace, out: Path) -> list[tuple[str, list[str]]]:
    database = out / "database.db"
    sparse = out / "sparse"
    dense = out / "dense"
    mvs = out / "mvs"
    gpu = "0" if args.no_gpu else "1"
    size = str(args.max_image_size)

    def openmvs(program: str) -> str:
        return str(Path(args.openmvs_bin) / program) if args.openmvs_bin else program

    # The option names changed in COLMAP 3.13
    helped = run(["colmap", "feature_extractor", "-h"], capture_output=True, text=True, check=False)
    renamed = "FeatureExtraction.use_gpu" in helped.stdout + helped.stderr
    extraction = "FeatureExtraction" if renamed else "SiftExtraction"
    matching = "FeatureMatching" if renamed else "SiftMatching"

    return [
        ("features", ["colmap", "feature_extractor", "--database_path", str(database), "--image_path", str(args.photos),
                      "--ImageReader.single_camera", "1", f"--{extraction}.use_gpu", gpu]),
        ("matching", ["colmap", "exhaustive_matcher", "--database_path", str(database), f"--{matching}.use_gpu", gpu]),
        ("mapping", ["colmap", "mapper", "--database_path", str(database), "--image_path", str(args.photos), "--output_path", str(sparse)]),
        ("undistort", ["colmap", "image_undistorter", "--image_path", str(args.photos), "--input_path", str(sparse / "0"),
                       "--output_path", str(dense), "--output_type", "COLMAP", "--max_image_size", size]),
        ("convert", [openmvs("InterfaceCOLMAP"), "-i", str(dense), "-o", str(mvs / "scene.mvs"), "--image-folder", str(dense / "images"),
                     "-w", str(mvs)]),
        ("densify", [openmvs("DensifyPointCloud"), str(mvs / "scene.mvs"), "-w", str(mvs), "--max-resolution", size]),
        ("mesh", [openmvs("ReconstructMesh"), str(mvs / "scene_dense.mvs"), "-w", str(mvs)]),
        ("texture", [openmvs("TextureMesh"), str(mvs / "scene_dense.mvs"), "-m", str(mvs / "scene_dense_mesh.ply"), "-w", str(mvs),
                     "-o", str(mvs / "textured.mvs"), "--export-type", "ply"]),
    ]

def ply_faces(path: Path) -> int:
    if not path.is_file():
        return 0
    with open(path, "rb") as stream:
        for _ in range(100):
            line = stream.readline().strip()
            if line.startswith(b"element face "):
                return int(line.split()[2])
            if line == b"end_header":
                break
    return 0

def registered_images(sparse: Path) -> int:
    model = sparse / "0"
    if not model.is_dir():
        return 0
    result = run(["colmap", "model_analyzer", "--path", str(model)], capture_output=True, text=True, check=False)
    for line in (result.stdout + result.stderr).splitlines():
        if "Registered images" in line:
            return int(line.rsplit(":", 1)[1].strip())
    return 0

def verdict(report: dict[str, Any], complete: bool) -> list[str]:
    reasons: list[str] = []

    if not complete:
        reasons.append("the chain did not finish")
    if report["registered_share"] < MIN_REGISTERED:
        reasons.append(f"only {report['registered_share']:.0%} of the photos registered (< {MIN_REGISTERED:.0%})")
    if complete and report["minutes_per_100"] > MAX_MINUTES_PER_100:
        reasons.append(f"{report['minutes_per_100']:.0f} min for 100 photos (> {MAX_MINUTES_PER_100:.0f})")
    if report["ram_share"] > MAX_RAM_SHARE:
        reasons.append(f"peak memory is {report['ram_share']:.0%} of the computer (> {MAX_RAM_SHARE:.0%})")
    if complete and report["faces"] < MIN_FACES:
        reasons.append(f"mesh of {report['faces']} faces (< {MIN_FACES})")
    return reasons

def markdown(report: dict[str, Any]) -> str:
    lines = [f"# Spike: {report['verdict']}", "", "| Step | Time (s) | RAM (MiB) | GPU (MiB) | Exit |", "| ---- | -------: | --------: | --------: | ---: |"]

    for step in report["steps"]:
        lines.append(f"| {step['name']} | {step['seconds']:.0f} | {step['ram_mib']:.0f} | {step['gpu_mib']:.0f} | {step['code']} |")
    lines += ["", f"- Photos: {report['photos']}, registered: {report['registered']}", f"- Faces: {report['faces']}",
              f"- Minutes for 100 photos: {report['minutes_per_100']:.1f}"]
    lines += [f"- NO-GO: {reason}" for reason in report["reasons"]]
    return "\n".join(lines) + "\n"

##### Program #####
def main() -> int:
    parser = ArgumentParser(description="Measure COLMAP + OpenMVS on a folder of photos (M0 of xmesh)")
    parser.add_argument("photos", type=Path, help="folder of JPEG / PNG photos of one object")
    parser.add_argument("--out", type=Path, default=Path("spike-out"), help="work folder, new or empty")
    parser.add_argument("--max-image-size", type=int, default=2000, help="longest side of the dense images")
    parser.add_argument("--openmvs-bin", default="", help="folder of the OpenMVS programs when not in PATH")
    parser.add_argument("--no-gpu", action="store_true", help="features and matching on the processor")
    args = parser.parse_args()

    if not args.photos.is_dir():
        stderr.write(f"Error: not a folder ({args.photos})\n")
        return KO
    photos = sum(1 for path in args.photos.iterdir() if path.suffix.lower() in EXTENSIONS)
    if photos < 10:
        stderr.write(f"Error: {photos} photos, at least 10 are needed ({args.photos})\n")
        return KO
    out = args.out.resolve()
    if out.exists() and any(out.iterdir()):
        stderr.write(f"Error: the work folder is not empty, nothing is overwritten ({out})\n")
        return KO
    args.photos = args.photos.resolve()
    for folder in (out / "sparse", out / "dense", out / "mvs"):
        folder.mkdir(parents=True, exist_ok=True)

    steps = chain(args, out)
    missing = sorted({command[0] for _, command in steps if which(command[0]) is None})
    if missing:
        stderr.write(f"Error: programs not found: {', '.join(missing)}\n")
        return KO

    measures: list[Measure] = []
    complete = True
    for name, command in steps:
        measures.append(run_step(name, command, out / "spike.log"))
        if measures[-1].code != 0:
            stderr.write(f"Error: step '{name}' failed, see {out / 'spike.log'}\n")
            complete = False
            break

    registered = registered_images(out / "sparse")
    total_ram = os.sysconf("SC_PHYS_PAGES") * os.sysconf("SC_PAGE_SIZE") / (1024 * 1024)
    report: dict[str, Any] = {
        "photos": photos,
        "registered": registered,
        "registered_share": registered / photos,
        "faces": ply_faces(out / "mvs" / "textured.ply"),
        "minutes_per_100": sum(m.seconds for m in measures) / 60 * 100 / photos,
        "ram_share": max(m.ram_mib for m in measures) / total_ram,
        "steps": [asdict(m) for m in measures],
    }
    reasons = verdict(report, complete)
    report["reasons"] = reasons
    report["verdict"] = "NO-GO" if reasons else "GO (scale still to check by hand)"

    (out / "report.json").write_text(json.dumps(report, indent=4) + "\n", encoding="utf-8")
    (out / "report.md").write_text(markdown(report), encoding="utf-8")
    print(markdown(report))
    return KO if reasons else OK

exit(main())

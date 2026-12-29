#!/usr/bin/env python3
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

Edition:
##  29/12/2026 by Tsukini

File Name:
##  shots_linux.py

File Description:
##  Pictures of every screen of the installed package (window, terminal, web pages), in both themes,
##  both languages and several sizes, to be looked at. Only for a container thrown away.
##  Usage: shots_linux.py <folder of the pictures>
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

##### Import #####
# Import that can't be in the try
from sys import argv, exit, stderr

# Import that can be checked
try:
    from playwright.sync_api import Browser, sync_playwright # Used to drive the web pages
    from collections.abc import Callable # Used for the types of the scenarios
    from pathlib import Path # Used for the files and folders
    import itertools # Used to combine themes, languages and sizes
    import subprocess # Used to start the application and the tools
    import tempfile # Used for the homes of the demo data
    import time # Used to wait for what is drawn
    import traceback # Used to tell why a scenario failed
    import shutil # Used to copy the demo data
    import math # Used to make the demo model
    import os # Used for the environment
    import re # Used to read the printed links
except ImportError as e:
    stderr.write(f"Import Error ({__file__}): {e}\n")
    exit(255)

##### Const #####
DISPLAY = ":99"
THEMES = ("light", "dark")
LANGUAGES = ("en", "fr")
WINDOW_SIZES = {"large": (1280, 800), "small": (800, 600), "wide": (1900, 800)}
TERMINAL_SIZES = {"small": (80, 24), "large": (160, 45)}
PAGE_SIZES = {"large": (1280, 800), "phone": (390, 844)}
LONG_NAME = "a-project-with-a-very-long-name-to-see-how-it-is-cut-000001"
NODE_PORT = 47291
WEB_PORT = 47940

##### Variable #####
failures: list[str] = []

##### Tools #####
# One scenario failing does not hide the pictures of the others
def attempt(name: str, action: Callable[[], object]) -> None:
    print(f"--- {name}", flush=True)
    try:
        action()
    except Exception:
        traceback.print_exc()
        failures.append(name)

def run(env: dict[str, str], *args: str) -> str:
    done = subprocess.run(list(args), env=env, capture_output=True, text=True, timeout=120)
    if done.returncode != 0:
        raise RuntimeError(f"{' '.join(args)}: {done.returncode}: {done.stderr.strip()}")
    return done.stdout

def xdo(*args: str) -> str:
    return subprocess.run(["xdotool", *args], capture_output=True, text=True, timeout=30).stdout.strip()

def window_of(*search: str) -> str:
    end = time.monotonic() + 30
    while time.monotonic() < end:
        found = xdo("search", "--onlyvisible", *search).split()
        if found:
            return found[-1]
        time.sleep(0.2)
    raise RuntimeError(f"no window {' '.join(search)}")

def capture(file: Path) -> None:
    time.sleep(0.8) # What was asked is drawn
    subprocess.run(["import", "-window", "root", str(file)], check=True, timeout=30)

def keys(*names: str) -> None:
    for name in names:
        xdo("key", "--clearmodifiers", name)
        time.sleep(0.4)

def type_line(text: str) -> None:
    xdo("type", "--delay", "10", text)
    keys("Return")

def environment(home: Path) -> dict[str, str]:
    return dict(os.environ) | {"XMESH_HOME": str(home), "DISPLAY": DISPLAY, "LANG": "C.UTF-8", "LC_ALL": "C.UTF-8"}

# A box with a bump on top: enough to look at the viewer, the measures and the export
def write_model(file: Path) -> None:
    rings, segments = 12, 24
    vertices = [(0.0, 0.0, 0.0)]
    faces: list[tuple[int, int, int]] = []

    for ring in range(1, rings + 1):
        angle = math.pi * ring / (rings + 1)
        for segment in range(segments):
            turn = 2 * math.pi * segment / segments
            vertices.append((0.2 * math.sin(angle) * math.cos(turn), 0.2 * (1 - math.cos(angle)),
                             0.2 * math.sin(angle) * math.sin(turn)))
    vertices.append((0.0, 0.4, 0.0))
    for segment in range(segments):
        following = (segment + 1) % segments
        faces.append((1, 2 + segment, 2 + following))
        for ring in range(rings - 1):
            first = 2 + ring * segments
            second = first + segments
            faces.append((first + segment, second + segment, second + following))
            faces.append((first + segment, second + following, first + following))
        last = 2 + (rings - 1) * segments
        faces.append((len(vertices), last + following, last + segment))
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_text("".join(f"v {x:.5f} {y:.5f} {z:.5f}\n" for x, y, z in vertices)
                    + "".join(f"f {a} {b} {c}\n" for a, b, c in faces), encoding="utf-8")

def set_up(home: Path, theme: str, language: str) -> None:
    (home / "config").mkdir(parents=True, exist_ok=True)
    (home / "config" / "settings.toml").write_text(f'[interface]\nlanguage = "{language}"\ntheme = "{theme}"\n', encoding="utf-8")

# A built project, one with photos only, one empty, and enough of them to search
def demo(home: Path, photos: Path) -> None:
    env = environment(home)

    for name in ("box", "photos", "empty", LONG_NAME, *(f"scan-{index:02d}" for index in range(1, 9))):
        run(env, "xmesh", "new", name)
    for name in ("box", "photos"):
        run(env, "xmesh", "import", name, str(photos))
    write_model(home / "data" / "projects" / "box" / "model" / "model.obj")

##### Window #####
def window(out: Path, home: Path, name: str, size: tuple[int, int], args: list[str], steps: bool) -> None:
    program = subprocess.Popen(["xmesh", *args, "--gui"], env=environment(home))
    try:
        found = window_of("--pid", str(program.pid))
        xdo("windowsize", found, str(size[0]), str(size[1]))
        xdo("windowmove", found, "0", "0")
        xdo("windowactivate", "--sync", found)
        time.sleep(2)
        capture(out / f"{name}.png")
        if steps:
            keys("ctrl+n")
            capture(out / f"{name}-new.png")
            keys("Escape")
            keys("F1")
            capture(out / f"{name}-shortcuts.png")
            keys("Escape")
            keys("ctrl+f")
            xdo("type", "nothing like this")
            capture(out / f"{name}-search-nothing.png")
        if program.poll() is not None:
            raise RuntimeError(f"the window ended by itself with {program.returncode}")
    finally:
        program.kill() # The one started here
        program.wait(10)

##### Terminal #####
def terminal(out: Path, home: Path, name: str, theme: str, size: tuple[int, int], command: str, lines: list[str]) -> None:
    colours = ["-bg", "#ffffff", "-fg", "#1a1a1a"] if theme == "light" else ["-bg", "#101010", "-fg", "#e8e8e8"]
    program = subprocess.Popen(["xterm", "-geometry", f"{size[0]}x{size[1]}+0+0", "-fa", "DejaVu Sans Mono", "-fs", "11",
                                *colours, "-e", "sh", "-c", f"{command}; sleep 60"], env=environment(home))
    try:
        xdo("windowactivate", "--sync", window_of("--class", "xterm"))
        time.sleep(2)
        capture(out / f"{name}-0.png")
        for index, line in enumerate(lines, 1):
            type_line(line)
            capture(out / f"{name}-{index}.png")
    finally:
        program.kill()
        program.wait(10)

##### Web #####
def printed(program: subprocess.Popen, pattern: str) -> str:
    end = time.monotonic() + 30
    while time.monotonic() < end:
        line = program.stdout.readline() if program.stdout else ""
        found = re.search(pattern, line)
        if found:
            return found.group(1)
        if not line and program.poll() is not None:
            break
    raise RuntimeError(f"{pattern} never printed")

def local_page(browser: Browser, out: Path, home: Path, name: str, theme: str, language: str, size: tuple[int, int], project: str) -> None:
    program = subprocess.Popen(["xmesh", "view", *([project] if project else []), "--web", "-p", str(WEB_PORT)],
                               env=environment(home) | {"BROWSER": "true"}, stdout=subprocess.PIPE, text=True)
    context = browser.new_context(viewport={"width": size[0], "height": size[1]}, color_scheme=theme,
                                  locale={"en": "en-US", "fr": "fr-FR"}[language], has_touch=size[0] < 500)
    try:
        link = printed(program, r"(http://127\.0\.0\.1:\S+)")
        page = context.new_page()
        errors: list[str] = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.goto(link)
        time.sleep(3)
        page.screenshot(path=str(out / f"{name}.png"), full_page=True)
        if errors:
            raise RuntimeError(f"errors of the page: {errors}")
    finally:
        context.close()
        program.terminate()
        program.wait(10)

def link_page(browser: Browser, out: Path, home: Path, name: str, theme: str, language: str, size: tuple[int, int], archive: Path) -> None:
    program = subprocess.Popen(["xmesh", "serve", "--address", "127.0.0.1", "-p", str(NODE_PORT), "--no-confirm"],
                               env=environment(home), stdout=subprocess.PIPE, text=True)
    context = browser.new_context(viewport={"width": size[0], "height": size[1]}, color_scheme=theme, ignore_https_errors=True,
                                  locale={"en": "en-US", "fr": "fr-FR"}[language], has_touch=size[0] < 500)
    try:
        code = printed(program, r"^code (\S+)")
        page = context.new_page()
        errors: list[str] = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.goto(f"https://127.0.0.1:{NODE_PORT}/link.html")
        time.sleep(2)
        page.screenshot(path=str(out / f"{name}-1-pair.png"), full_page=True)
        page.fill(".code-input", "AAAA-AAAA")
        page.press(".code-input", "Enter")
        time.sleep(3)
        page.screenshot(path=str(out / f"{name}-2-wrong-code.png"), full_page=True)
        page.fill(".code-input", code)
        page.press(".code-input", "Enter")
        page.wait_for_selector("#work", state="visible", timeout=20000)
        time.sleep(2)
        page.screenshot(path=str(out / f"{name}-3-paired.png"), full_page=True)
        page.set_input_files("#file", str(archive))
        page.click("#upload")
        time.sleep(8) # No engine here: the job ends as failed, with its reason
        page.screenshot(path=str(out / f"{name}-4-sent.png"), full_page=True)
        program.terminate()
        program.wait(10)
        time.sleep(8)
        page.screenshot(path=str(out / f"{name}-5-offline.png"), full_page=True)
        if errors:
            raise RuntimeError(f"errors of the page: {errors}")
    finally:
        context.close()
        if program.poll() is None:
            program.terminate()
            program.wait(10)

##### Program #####
if len(argv) != 2:
    stderr.write("usage: shots_linux.py <folder of the pictures>\n")
    exit(1)

out = Path(argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
work = Path(tempfile.mkdtemp(prefix="xmesh-shots-"))
photos = work / "photos"
photos.mkdir()
for index in range(8):
    subprocess.run(["convert", "-size", "640x480", "-seed", str(index), "plasma:", str(photos / f"{index:02d}.jpg")], check=True, timeout=60)

os.environ["DISPLAY"] = DISPLAY
screen = subprocess.Popen(["Xvfb", DISPLAY, "-screen", "0", "1920x1080x24", "-nolisten", "tcp"])
time.sleep(2)
manager = subprocess.Popen(["openbox"])
time.sleep(1)

for theme, language in itertools.product(THEMES, LANGUAGES):
    tag = f"{theme}-{language}"
    home = work / f"home {tag} é"
    bare = work / f"bare {tag}"
    set_up(home, theme, language)
    set_up(bare, theme, language)
    attempt(f"demo {tag}", lambda: demo(home, photos))

    for size_name, size in WINDOW_SIZES.items():
        attempt(f"window empty {tag}", lambda: window(out, bare, f"window-{tag}-{size_name}-0-empty", size, [], False))
        for index, project in enumerate(("box", "photos", "empty", LONG_NAME), 1):
            attempt(f"window {project} {tag}", lambda: window(out, home, f"window-{tag}-{size_name}-{index}-{project[:12]}",
                                                             size, ["view", project], project == "box" and size_name != "wide"))

    for size_name, size in TERMINAL_SIZES.items():
        attempt(f"terminal empty {tag}", lambda: terminal(out, bare, f"tty-{tag}-{size_name}-empty", theme, size, "xmesh --tty", ["zz"]))
        attempt(f"terminal {tag}", lambda: terminal(out, home, f"tty-{tag}-{size_name}-project", theme, size, "xmesh --tty", ["1", "zz", "q", "q"]))

    local = home.parent / f"web {tag}"
    shutil.copytree(home, local)
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=shutil.which("chromium-browser"), args=["--use-gl=swiftshader", "--enable-unsafe-swiftshader"])
        for size_name, size in PAGE_SIZES.items():
            attempt(f"web empty {tag}", lambda: local_page(browser, out, bare, f"web-{tag}-{size_name}-0-empty", theme, language, size, ""))
            for index, project in enumerate(("box", "photos", "empty", LONG_NAME), 1):
                attempt(f"web {project} {tag}", lambda: local_page(browser, out, local, f"web-{tag}-{size_name}-{index}-{project[:12]}",
                                                                   theme, language, size, project))
            archive = work / f"capture-{tag}-{size_name}.xcap"
            attempt(f"archive {tag}", lambda: run(environment(local), "xmesh", "export", "photos", str(archive)))
            attempt(f"link {tag}", lambda: link_page(browser, out, work / f"node {tag} {size_name}", f"link-{tag}-{size_name}",
                                                     theme, language, size, archive))
        browser.close()

# The texts of the command line, once
home = work / "home light-en é"
for index, command in enumerate(("xmesh --help", "xmesh list", "xmesh show box", "xmesh --doctor",
                                  "xmesh build photos", "xmesh build nothing", "xmesh send box nowhere.invalid --code AAAA-AAAA")):
    attempt(f"cli {command}", lambda: terminal(out, home, f"cli-{index}-small", "dark", TERMINAL_SIZES["small"], command, []))
    attempt(f"cli {command}", lambda: terminal(out, home, f"cli-{index}-large", "light", TERMINAL_SIZES["large"], command, []))

manager.terminate()
screen.terminate()
if failures:
    stderr.write(f"Error: {len(failures)} scenarios failed: {', '.join(failures)}\n")
    exit(1)
exit(0)

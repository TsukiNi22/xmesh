#!/usr/bin/env python3
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

Edition:
##  29/12/2026 by Tsukini

File Name:
##  shots_android.py

File Description:
##  Pictures of the Android application on an emulator, connected to a computer which runs beside it.
##  shots_android.py host <file>           on the computer (thrown away): runs the node, writes its link in <file>
##  shots_android.py phone <file> <folder> drives the emulator with adb, takes the pictures
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

##### Import #####
# Import that can't be in the try
from sys import argv, exit, stderr

# Import that can be checked
try:
    from xml.etree import ElementTree # Used to read what the screen shows
    from pathlib import Path # Used for the files and folders
    import itertools # Used to combine themes and languages
    import subprocess # Used to run adb and the node
    import time # Used to wait for what is drawn
    import re # Used to read the link and the bounds
except ImportError as e:
    stderr.write(f"Import Error ({__file__}): {e}\n")
    exit(255)

##### Const #####
PACKAGE = "io.github.tsukini22.xmesh"
# The computer of the emulator, seen from inside it
HOST = "10.0.2.2"
LOCALES = {"en": "en-US", "fr": "fr-FR"}
NIGHT = {"light": "no", "dark": "yes"}
TEXTS = {
    "en": {"new": "New capture", "start": "Start", "pause": "Pause", "photo": "Photo", "save": "Save", "trust": "Trust"},
    "fr": {"new": "Nouvelle capture", "start": "Démarrer", "pause": "Pause", "photo": "Photo", "save": "Enregistrer", "trust": "Faire confiance"},
}

##### Tools #####
# Never returns: the container which runs it is thrown away
def serve(file: Path) -> None:
    node = subprocess.Popen(["xmesh", "serve", "--no-confirm"], stdout=subprocess.PIPE, text=True)
    for line in node.stdout or []:
        print(line, end="", flush=True)
        found = re.match(r"link (xmesh://)[^:]+(:\d+\?\S+)", line)
        if found:
            file.write_text(f"{found.group(1)}{HOST}{found.group(2)}", encoding="utf-8")

def adb(*args: str, check: bool = True) -> str:
    return subprocess.run(["adb", *args], capture_output=True, text=True, timeout=120, check=check).stdout

def screen(folder: Path, name: str, seconds: float = 3) -> None:
    time.sleep(seconds)
    picture = subprocess.run(["adb", "exec-out", "screencap", "-p"], capture_output=True, timeout=60, check=True).stdout
    (folder / f"{name}.png").write_bytes(picture)

# Taps the first thing showing this text, False when nothing does
def tap(text: str) -> bool:
    adb("shell", "uiautomator", "dump", "/sdcard/ui.xml", check=False)
    dump = adb("shell", "cat", "/sdcard/ui.xml", check=False)
    if not dump.startswith("<?xml"):
        return False
    for node in ElementTree.fromstring(dump).iter("node"):
        if text.lower() not in (node.get("text", "").lower(), node.get("content-desc", "").lower()):
            continue
        left, top, right, bottom = map(int, re.findall(r"\d+", node.get("bounds", "")))
        adb("shell", "input", "tap", str((left + right) // 2), str((top + bottom) // 2))
        return True
    return False

def views(link: str, folder: Path, theme: str, language: str) -> list[str]:
    name = f"phone-{theme}-{language}"
    texts = TEXTS[language]
    missed: list[str] = []

    # Taps and tells what could not be found
    def press(key: str) -> None:
        if not tap(texts[key]):
            missed.append(f"{name}: no {texts[key]}")

    adb("shell", "pm", "clear", PACKAGE)
    adb("shell", "pm", "grant", PACKAGE, "android.permission.CAMERA", check=False)
    adb("shell", "cmd", "locale", "set-app-locales", PACKAGE, "--locales", LOCALES[language])
    adb("shell", "cmd", "uimode", "night", NIGHT[theme])
    # Named: the application has a second icon, the capture
    adb("shell", "am", "start", "-n", f"{PACKAGE}/.MainActivity")
    screen(folder, f"{name}-01-connect", 6)
    adb("shell", f"am start -a android.intent.action.VIEW -d '{link}' {PACKAGE}")
    screen(folder, f"{name}-02-trust", 4)
    press("trust")
    screen(folder, f"{name}-03-page", 10)
    press("new")
    screen(folder, f"{name}-04-capture-ready", 6)
    adb("shell", "settings", "put", "system", "user_rotation", "1")
    screen(folder, f"{name}-05-capture-landscape", 4)
    adb("shell", "settings", "put", "system", "user_rotation", "0")
    time.sleep(3)
    press("start")
    screen(folder, f"{name}-06-capturing", 5)
    press("pause")
    press("photo")
    press("photo")
    screen(folder, f"{name}-07-photos", 3)
    adb("shell", "input", "keyevent", "KEYCODE_BACK")
    screen(folder, f"{name}-08-leave", 2)
    adb("shell", "input", "keyevent", "KEYCODE_BACK")
    press("save")
    screen(folder, f"{name}-09-save", 3)
    press("save")
    screen(folder, f"{name}-10-saved", 8)
    adb("shell", "svc", "wifi", "disable")
    adb("shell", "svc", "data", "disable")
    screen(folder, f"{name}-11-offline", 10)
    adb("shell", "svc", "wifi", "enable")
    adb("shell", "svc", "data", "enable")
    screen(folder, f"{name}-12-back", 10)
    return missed

def drive(file: Path, folder: Path) -> int:
    folder.mkdir(parents=True, exist_ok=True)
    adb("shell", "settings", "put", "system", "accelerometer_rotation", "0")
    missed: list[str] = []
    for theme, language in itertools.product(NIGHT, LOCALES):
        missed += views(file.read_text(encoding="utf-8"), folder, theme, language)
    (folder / "logcat.txt").write_text(adb("logcat", "-d", "-t", "2000", "*:W"), encoding="utf-8")
    crashes = adb("logcat", "-d", "-b", "crash")
    print("\n".join(missed))
    if PACKAGE in crashes:
        print(crashes[-4000:])
        return 1
    return 1 if missed else 0

##### Program #####
if len(argv) == 3 and argv[1] == "host":
    serve(Path(argv[2]))
    exit(0)
if len(argv) == 4 and argv[1] == "phone":
    exit(drive(Path(argv[2]), Path(argv[3])))
stderr.write("usage: shots_android.py host <file> | phone <file> <folder>\n")
exit(2)

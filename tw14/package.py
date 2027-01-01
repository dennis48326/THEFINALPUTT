"""Makes the release zip: python package.py <version> [<folder for the zip>]

Takes the program from out/build/win-amd64/Release (build.ps1 release: that build leaves the profiler out), Microsoft's
runtime DLLs from Visual Studio, and recomplauncher.json from here, and writes dist/The-Final-Putt-v<version>-Windows-x64.zip.
recomplauncher.json is at the top, beside the exe: RecompLauncher reads it only from there. Only the names below go in, so
no settings, saves, logs, keys or game files.
"""
import glob
import json
import os
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(HERE, "out", "build", "win-amd64", "Release")
SDK = os.path.join(HERE, "..", "sdk", "rexglue-sdk", "out", "install", "win-amd64")
RUNTIME = r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\*.CRT"
PROGRAM = ["tw14.exe", "SDL3.dll"] + ["rex%s.dll" % n for n in (
    "app", "apu", "apu-sdl3", "base", "filesystem", "gpu", "gpu-xenos-d3d12", "gpu-xenos-vulkan", "hid", "hid-sdl3",
    "hid-xinput", "kernel", "ppc", "ui", "ui-sdl3", "xam", "xbdm")]
MICROSOFT = ["msvcp140.dll", "msvcp140_atomic_wait.dll", "vcruntime140.dll", "vcruntime140_1.dll"]


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    version = sys.argv[1].lstrip("v")
    folder = sys.argv[2] if len(sys.argv) == 3 else os.path.join(HERE, "dist")
    out = os.path.join(folder, "The-Final-Putt-v%s-Windows-x64.zip" % version)
    runtime = sorted(glob.glob(RUNTIME))
    files = [(os.path.join(BUILD, n), n) for n in PROGRAM]
    files += [(os.path.join(runtime[-1] if runtime else RUNTIME, n), n) for n in MICROSOFT]
    files += [(os.path.join(HERE, "recomplauncher.json"), "recomplauncher.json"), (os.path.join(HERE, "..", "LICENSE"), "LICENSE")]
    licenses = os.path.join(SDK, "licenses")
    for place, _, names in os.walk(licenses):
        files += [(os.path.join(place, n), "licenses/" + os.path.relpath(os.path.join(place, n), licenses).replace("\\", "/"))
                  for n in names]
    missing = [path for path, _ in files if not os.path.isfile(path)]
    if missing:
        sys.exit("Missing: " + ", ".join(missing))
    with open(os.path.join(HERE, "recomplauncher.json"), encoding="utf-8") as f:
        json.load(f)  # one mistake in it and players get no setup at all
    if os.path.exists(out):
        sys.exit("There already: " + out)
    os.makedirs(folder, exist_ok=True)
    with zipfile.ZipFile(out + ".tmp", "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for path, name in files:
            z.write(path, name)
    os.replace(out + ".tmp", out)
    print(out, os.path.getsize(out), "bytes")


main()

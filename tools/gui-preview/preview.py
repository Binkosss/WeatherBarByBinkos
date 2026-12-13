"""Buduje i uruchamia firmware GUI z Arduino_Canvas na komputerze."""

import os
from pathlib import Path
import struct
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BUILD = ROOT / ".pio/gui-preview"
OUT = HERE / "rendered"
GFX = ROOT / ".pio/libdeps/weatherbar/GFX Library for Arduino/src"
GUI = ROOT / "src/gui.cpp"
sys.path.append(str(ROOT / ".pio/graphics_py"))
from PIL import Image, ImageChops

WIDTH, HEIGHT = 284, 76
FRAME_SIZE = WIDTH * HEIGHT * 2
CASES = ("no-data", "loading", "standard-day", "sunday", "night", "cold", "hot", "wind-humidity", "limits")


def build(debug):
    binary = BUILD / ("render.exe" if os.name == "nt" else "render")
    subprocess.run([
        "g++", "-std=gnu++14", "-DDEBUG_ICONS=0", f"-DDEBUG_HOME={debug}",
        "-I", HERE / "host", "-I", ROOT / "include", "-I", GFX,
        HERE / "host/render.cpp", GUI, GFX / "Arduino_G.cpp",
        GFX / "Arduino_GFX.cpp", GFX / "canvas/Arduino_Canvas.cpp", "-o", binary,
    ], check=True, cwd=BUILD)
    subprocess.run([binary], check=True, cwd=BUILD)


def save(frame, name, legacy):
    image = Image.new("RGB", (WIDTH, HEIGHT))
    image.putdata([((pixel >> 11) * 255 // 31, ((pixel >> 5) & 63) * 255 // 63,
                    (pixel & 31) * 255 // 31) for pixel, in struct.iter_unpack("<H", frame)])
    background = Image.new("RGB", image.size, image.getpixel((0, 0)))
    ink = ImageChops.difference(image, background)
    left, top, right, bottom = ink.getbbox()
    if legacy:
        # Starszy układ ma dwa separatory i komunikaty zaczynające się w wierszu 0.
        for x in (98, 202):
            assert ink.crop((x, 0, x + 1, HEIGHT)).getbbox() == (0, 10, 1, 66), name
        assert left >= 2 and right < WIDTH and bottom <= HEIGHT - 2, name
        gaps = (97, 99, 201, 203)
    else:
        assert min(left, top, WIDTH - right, HEIGHT - bottom) >= 2, name
        gaps = (78, 129, 205, 209)
    for x in gaps:
        assert not ink.crop((x, 0, x + 1, HEIGHT)).getbbox(), (name, x)
    if name == "standard-day" and not legacy:
        # Zegar, ikona, temperatura i małe napisy muszą zawierać odcienie pośrednie.
        for region in ((5, 24, 77, 48), (80, 14, 128, 62), (141, 15, 179, 40),
                       (20, 54, 75, 68), (227, 32, 281, 46)):
            assert len(image.crop(region).getcolors(512) or []) >= 8, region
    image.save(OUT / f"{name}-1x.png")
    image.resize((4 * WIDTH, 4 * HEIGHT), Image.Resampling.NEAREST).save(OUT / f"{name}-4x.png")


if __name__ == "__main__":
    if os.name == "nt":
        mingw = Path.home() / ".platformio/packages/toolchain-gccmingw32/bin"
        os.environ["PATH"] = str(mingw) + os.pathsep + os.environ["PATH"]
    BUILD.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(exist_ok=True)
    build(0)
    data = (BUILD / "home.rgb565").read_bytes()
    assert len(data) == len(CASES) * FRAME_SIZE
    legacy = "DEBUG_HOME" not in GUI.read_text(encoding="utf-8")
    if legacy:
        print("Uwaga: src/gui.cpp nie obsługuje DEBUG_HOME. Pominięto porównanie trybów.")
    else:
        build(1)
        start = CASES.index("standard-day") * FRAME_SIZE
        assert data[start:start + FRAME_SIZE] == (BUILD / "debug.rgb565").read_bytes()
        print("DEBUG_HOME = gui::update, RGB565 OK")
    for index, name in enumerate(CASES):
        save(data[index * FRAME_SIZE:(index + 1) * FRAME_SIZE], name, legacy)
    print("Zapisano podglądy:", OUT)

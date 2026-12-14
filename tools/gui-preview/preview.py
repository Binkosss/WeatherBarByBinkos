"""Build and run the firmware GUI on the host with Arduino_Canvas."""

import argparse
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
SRC = ROOT / "src"
sys.path.append(str(ROOT / ".pio/graphics_py"))
from PIL import Image, ImageChops

WIDTH, HEIGHT = 284, 76
FRAME_SIZE = WIDTH * HEIGHT * 2
CASES = ("no-data", "loading", "standard-day", "sunday", "night", "cold", "hot", "wind-humidity", "limits")


def build(screen, debug=0):
    binary = BUILD / ("render.exe" if os.name == "nt" else "render")
    subprocess.run([
        "g++", "-std=gnu++14", f"-DDEBUG_ICONS={int(screen == 'icons')}", f"-DDEBUG_HOME={debug}",
        "-I", HERE / "host", "-I", ROOT / "include", "-I", GFX,
        HERE / "host/render.cpp", SRC / "gui.cpp", SRC / "gui_common.cpp",
        *sorted((SRC / "screens").glob("*.cpp")), GFX / "Arduino_G.cpp",
        GFX / "Arduino_GFX.cpp", GFX / "canvas/Arduino_Canvas.cpp", "-o", binary,
    ], check=True, cwd=BUILD)
    return binary


def render(binary, screen):
    result = subprocess.run([binary, screen], cwd=BUILD)
    if result.returncode:
        raise SystemExit(result.returncode)


def check_home(image, name):
    background = Image.new("RGB", image.size, image.getpixel((0, 0)))
    ink = ImageChops.difference(image, background)
    left, top, right, bottom = ink.getbbox()
    assert min(left, top, WIDTH - right, HEIGHT - bottom) >= 2, name
    for x in (78, 129, 205, 209):
        assert not ink.crop((x, 0, x + 1, HEIGHT)).getbbox(), (name, x)
    if name == "standard-day":
        # Check for intermediate shades in the clock, icon, temperature and small labels.
        for region in ((5, 24, 77, 48), (80, 14, 128, 62), (141, 15, 179, 40),
                       (20, 54, 75, 68), (227, 32, 281, 46)):
            assert len(image.crop(region).getcolors(512) or []) >= 8, region


def save(frame, name, folder):
    image = Image.new("RGB", (WIDTH, HEIGHT))
    image.putdata([((pixel >> 11) * 255 // 31, ((pixel >> 5) & 63) * 255 // 63,
                    (pixel & 31) * 255 // 31) for pixel, in struct.iter_unpack("<H", frame)])
    if folder == OUT and name in CASES:
        check_home(image, name)
    image.save(folder / "1x" / f"{name}-1x.png")
    image.resize((4 * WIDTH, 4 * HEIGHT), Image.Resampling.NEAREST).save(folder / "4x" / f"{name}-4x.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--screen", default="home", help="nazwa ekranu z SCREENS (domyślnie home) lub icons / all")
    screen = parser.parse_args().screen
    if os.name == "nt":
        mingw = Path.home() / ".platformio/packages/toolchain-gccmingw32/bin"
        os.environ["PATH"] = str(mingw) + os.pathsep + os.environ["PATH"]
    BUILD.mkdir(parents=True, exist_ok=True)
    binary = build(screen)
    screens = [screen]
    if screen == "all":
        screens = ["home", "hourly", "temperature", "precipitation", "clouds", "daily", "wind", "details"]
    for name in screens:
        render(binary, name)
        folder = BUILD / name
        if name == "home":
            folder = OUT
        for scale in ("4x", "1x"):
            (folder / scale).mkdir(parents=True, exist_ok=True)
        if name == "icons":
            save((BUILD / "icons.rgb565").read_bytes(), "icons", folder)
            continue
        path = "home.rgb565" if name == "home" else "screen.rgb565"
        data = (BUILD / path).read_bytes()
        assert len(data) == len(CASES) * FRAME_SIZE
        for index, case in enumerate(CASES):
            frame = data[index * FRAME_SIZE:(index + 1) * FRAME_SIZE]
            save(frame, case, folder)
            if name != "home" and case == "standard-day":
                save(frame, name, OUT)
        print("Zapisano podglądy:", folder)
    if "home" in screens:
        render(build("home", debug=1), "home")
        start = CASES.index("standard-day") * FRAME_SIZE
        data = (BUILD / "home.rgb565").read_bytes()
        assert data[start:start + FRAME_SIZE] == (BUILD / "debug.rgb565").read_bytes()
        print("DEBUG_HOME = gui::update, RGB565 OK")

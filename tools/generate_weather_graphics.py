"""Generuje bitmapy RGB565 i glify zegara z lokalnych źródeł.

Wymaga: pip install "Pillow>=13" resvg-py
Uruchom: python tools/generate_weather_graphics.py --preview
         python tools/generate_weather_graphics.py
"""

import argparse
import io
from pathlib import Path

from PIL import Image, ImageFont
import resvg_py


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "meteocons-flat"
BACKGROUND = (8, 11, 16)
SIZES = (40, 24)
SAMPLES = ("clear-day", "partly-cloudy-night", "extreme-fog", "overcast-drizzle", "extreme-rain", "snow", "thunderstorms-hail", "not-available")
ICONS = (
    ("clear-day", "Bezchmurnie, dzień", "0"),
    ("clear-night", "Bezchmurnie, noc", "0"),
    ("mostly-clear-day", "Prawie bezchmurnie, dzień", "1"),
    ("mostly-clear-night", "Prawie bezchmurnie, noc", "1"),
    ("partly-cloudy-day", "Częściowe zachmurzenie, dzień", "2"),
    ("partly-cloudy-night", "Częściowe zachmurzenie, noc", "2"),
    ("overcast", "Całkowite zachmurzenie", "3"),
    ("fog", "Mgła", "45"),
    ("extreme-fog", "Mgła osadzająca szadź", "48"),
    ("drizzle", "Lekka mżawka", "51"),
    ("overcast-drizzle", "Umiarkowana mżawka", "53"),
    ("extreme-drizzle", "Silna mżawka", "55"),
    ("sleet", "Marznąca mżawka", "56"),
    ("overcast-sleet", "Silna marznąca mżawka / deszcz", "57, 66"),
    ("extreme-sleet", "Silny marznący deszcz", "67"),
    ("rain", "Lekki deszcz", "61"),
    ("overcast-rain", "Umiarkowany deszcz", "63"),
    ("extreme-rain", "Silny deszcz", "65"),
    ("snow", "Lekki śnieg", "71"),
    ("overcast-snow", "Umiarkowany śnieg", "73"),
    ("extreme-snow", "Silny śnieg", "75"),
    ("snowflake", "Ziarna śnieżne", "77"),
    ("partly-cloudy-day-rain", "Przelotny deszcz, dzień", "80, 81"),
    ("partly-cloudy-night-rain", "Przelotny deszcz, noc", "80, 81"),
    ("extreme-day-rain", "Silny przelotny deszcz, dzień", "82"),
    ("extreme-night-rain", "Silny przelotny deszcz, noc", "82"),
    ("partly-cloudy-day-snow", "Przelotny śnieg, dzień", "85"),
    ("partly-cloudy-night-snow", "Przelotny śnieg, noc", "85"),
    ("extreme-day-snow", "Silny przelotny śnieg, dzień", "86"),
    ("extreme-night-snow", "Silny przelotny śnieg, noc", "86"),
    ("thunderstorms", "Burza", "95"),
    ("extreme-thunderstorms", "Silna burza", "97"),
    ("thunderstorms-hail", "Burza z gradem", "96"),
    ("extreme-thunderstorms-hail", "Silna burza z gradem", "99"),
    ("not-available", "Nieznany stan", "inne"),
)
COLORS = {
    "#F8AF18": "#F5D98B",
    "#F6A823": "#F5D98B",
    "#0A5AD4": "#A5D8F3",
    "#86C3DB": "#C7D2E6",
    "#72B9D5": "#A5D8F3",
    "#E6EFFC": "#E2E8F0",
    "#B0BCCD": "#94B9E0",
    "#7C8CA2": "#94A3B8",
    "#202939": "#C4B5FD",
}


def icon_image(name, size):
    svg = (SOURCE / (name + ".svg")).read_text(encoding="utf-8")
    for old, new in COLORS.items():
        svg = svg.replace(old, new)
    png = resvg_py.svg_to_bytes(svg_string=svg, width=size * 4, height=size * 4)
    image = Image.open(io.BytesIO(png)).convert("RGBA")
    image = image.resize((size, size), Image.Resampling.LANCZOS)
    background = Image.new("RGBA", image.size, BACKGROUND + (255,))
    return Image.alpha_composite(background, image).convert("RGB")


def rgb565(pixel):
    red, green, blue = pixel
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3)


def identifier(name):
    return name.replace("-", "_").upper()


def preview():
    sheet = Image.new("RGB", (8 * 144, 2 * 152), BACKGROUND)
    for column, name in enumerate(SAMPLES):
        for row, size in enumerate(SIZES):
            image = icon_image(name, size)
            # Podgląd używa już skwantowanych kolorów RGB565, jak wyświetlacz.
            image.putdata([((value >> 11) * 255 // 31,
                            ((value >> 5) & 63) * 255 // 63,
                            (value & 31) * 255 // 31)
                           for value in (rgb565(pixel) for pixel in image.get_flattened_data())])
            scale = 3 if size == 40 else 4
            sheet.paste(image.resize((size * scale, size * scale), Image.Resampling.NEAREST),
                        (column * 144 + 12, row * 152 + 15))
    path = ROOT / "docs" / "weather-icons-preview.png"
    sheet.save(path)
    print(path)


def write_array(lines, name, values, kind="uint16_t"):
    lines.append(f"const {kind} {name}[] PROGMEM = {{")
    width = 12 if kind == "uint16_t" else 16
    for start in range(0, len(values), width):
        chunk = values[start:start + width]
        number_format = "0x{:04X}" if kind == "uint16_t" else "0x{:02X}"
        lines.append("    " + ", ".join(number_format.format(value) for value in chunk) + ",")
    lines.append("};")


def generate_icons():
    lines = ["#pragma once", "#include <Arduino.h>", "", "// Meteocons SVG Static 0.1.0, styl flat, MIT; assets/meteocons-flat/LICENSE.",
             "// Każdy piksel jest wartością RGB565 w naturalnej kolejności bajtów RP2040.",
             "namespace weatherIcons", "{", "struct IconSet", "{", "    const uint16_t *large;", "    const uint16_t *small;", "};", ""]
    seen = {}
    names = []
    for name, _, _ in ICONS:
        pair = []
        for size in SIZES:
            pixels = [rgb565(pixel) for pixel in icon_image(name, size).get_flattened_data()]
            signature = (size, tuple(pixels))
            if signature not in seen:
                array_name = "icon_" + name.replace("-", "_") + "_" + str(size)
                write_array(lines, array_name, pixels)
                seen[signature] = array_name
            pair.append(seen[signature])
        names.append(pair)
    lines.extend(["", "enum IconId", "{"])
    for index, (name, _, _) in enumerate(ICONS):
        lines.append(f"    {identifier(name)} = {index},")
    lines.extend([f"    ICON_COUNT = {len(ICONS)}", "};", "", "const IconSet ICONS[] = {"])
    for large, small in names:
        lines.append(f"    {{{large}, {small}}},")
    lines.extend(["};", "", "#if DEBUG_ICONS", "struct IconDescription", "{", "    const char *name;", "    const char *codes;", "};", "const IconDescription DESCRIPTIONS[] = {"])
    for _, name, codes in ICONS:
        lines.append(f'    {{"{name}", "{codes}"}},')
    lines.extend(["};", "#endif", "}", ""])
    path = ROOT / "include" / "weather_icons.h"
    path.write_text("\n".join(lines), encoding="utf-8")
    print(f"{len(ICONS)} ikon, {len(seen)} unikalnych bitmap, {path.stat().st_size} B kodu źródłowego")


def generate_font():
    font = ImageFont.truetype(str(ROOT / "assets" / "fonts" / "RobotoCondensed.ttf"), 27)
    font.set_variation_by_axes([500])
    glyphs = []
    bitmap = []
    for character in "-./0123456789:":
        bounds = font.getbbox(character, anchor="ls")
        width = bounds[2] - bounds[0]
        height = bounds[3] - bounds[1]
        assert width <= 16 and height <= 24, (character, bounds)
        image = Image.new("L", (width, height))
        from PIL import ImageDraw
        ImageDraw.Draw(image).text((-bounds[0], -bounds[1]), character, font=font, anchor="ls", fill=255)
        mask = image.point(lambda value: 255 if value >= 128 else 0).convert("1")
        offset = len(bitmap)
        bits = [mask.getpixel((x, y)) for y in range(height) for x in range(width)]
        for start in range(0, len(bits), 8):
            byte = 0
            for index, bit in enumerate(bits[start:start + 8]):
                if bit:
                    byte |= 0x80 >> index
            bitmap.append(byte)
        glyphs.append((offset, width, height, round(font.getlength(character)), bounds[0], bounds[1]))
    lines = ["#pragma once", "#include <Arduino_GFX_Library.h>",
             "// Roboto Condensed Medium 27 px, cyfry i znaki temperatury; SIL OFL 1.1.",
             "// Źródło i licencja: assets/fonts/RobotoCondensed.ttf, assets/fonts/OFL.txt."]
    write_array(lines, "RobotoCondensedMediumBitmaps", bitmap, "uint8_t")
    lines.append("const GFXglyph RobotoCondensedMediumGlyphs[] PROGMEM = {")
    for offset, width, height, advance, x, y in glyphs:
        lines.append(f"    {{{offset}, {width}, {height}, {advance}, {x}, {y}}},")
    lines.extend(["};", "const GFXfont RobotoCondensedMedium PROGMEM = {",
                  "    (uint8_t *)RobotoCondensedMediumBitmaps,",
                  "    (GFXglyph *)RobotoCondensedMediumGlyphs,", "    0x2D, 0x3A, 27", "};", ""])
    path = ROOT / "include" / "RobotoCondensedMedium.h"
    path.write_text("\n".join(lines), encoding="utf-8")
    print("Glify zegara:", glyphs)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--preview", action="store_true")
    arguments = parser.parse_args()
    if arguments.preview:
        preview()
    else:
        generate_icons()
        generate_font()

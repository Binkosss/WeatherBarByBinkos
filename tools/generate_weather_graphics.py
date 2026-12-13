"""Generuje bitmapy RGB565 i glify zegara z lokalnych źródeł.

Wymaga: pip install "Pillow>=13" resvg-py
Uruchom: python tools/generate_weather_graphics.py --preview
         python tools/generate_weather_graphics.py
"""

import argparse
import io
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
import resvg_py


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "meteocons-flat"
BACKGROUND = (8, 11, 16)
SIZES = (48, 24)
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
    if size == SIZES[0]:
        # Odsłonięcie tarczy nad chmurą w wariantach częściowego zachmurzenia.
        if name.startswith("partly-cloudy-"):
            svg = svg.replace('<g id="Sun">', '<g id="Sun" transform="translate(39 37) scale(1.35) translate(-39 -51)">')
            svg = svg.replace('<g id="Moon">', '<g id="Moon" transform="translate(37 34) scale(1.3) translate(-37 -47)">')
        # Pomiar w układzie SVG, rasteryzacja bezpośrednio do siatki LCD.
        svg = svg.replace("<svg ", '<svg shape-rendering="crispEdges" ')
        source = resvg_py.svg_to_bytes(svg_string=svg, width=128, height=128)
        left, top, right, bottom = Image.open(io.BytesIO(source)).getbbox()
        side = max(right - left, bottom - top)
        x = (left + right - side) / 2
        y = (top + bottom - side) / 2
        svg = svg.replace('viewBox="0 0 128 128"', f'viewBox="{x} {y} {side} {side}"')
        png = resvg_py.svg_to_bytes(svg_string=svg, width=size, height=size)
        image = Image.open(io.BytesIO(png)).convert("RGBA")
        assert set(image.getchannel("A").get_flattened_data()) <= {0, 255}, name
        background = Image.new("RGB", image.size, BACKGROUND)
        background.paste(image, mask=image.getchannel("A"))
        if name == "partly-cloudy-day":
            return background.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        return background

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
    cell = 160
    sheet = Image.new("RGB", (len(SAMPLES) * cell, len(SIZES) * cell), BACKGROUND)
    for column, name in enumerate(SAMPLES):
        for row, size in enumerate(SIZES):
            image = icon_image(name, size)
            # Podgląd używa już skwantowanych kolorów RGB565, jak wyświetlacz.
            image.putdata([((value >> 11) * 255 // 31,
                            ((value >> 5) & 63) * 255 // 63,
                            (value & 31) * 255 // 31)
                           for value in (rgb565(pixel) for pixel in image.get_flattened_data())])
            scale = 3 if size == 48 else 4
            inset = (cell - size * scale) // 2
            sheet.paste(image.resize((size * scale, size * scale), Image.Resampling.NEAREST),
                        (column * cell + inset, row * cell + inset))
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


# Dziewięć wierszy, jedna cyfra w komórce o szerokości 6 px z odstępem.
PIXEL_DIGITS = (
    (14, 17, 17, 17, 17, 17, 17, 17, 14),
    (4, 12, 20, 4, 4, 4, 4, 4, 14),
    (14, 17, 17, 1, 2, 4, 8, 16, 31),
    (14, 17, 1, 1, 6, 1, 1, 17, 14),
    (2, 6, 6, 10, 10, 18, 31, 2, 2),
    (31, 16, 16, 30, 1, 1, 1, 17, 14),
    (6, 8, 16, 30, 17, 17, 17, 17, 14),
    (31, 1, 2, 2, 4, 4, 8, 8, 8),
    (14, 17, 17, 17, 14, 17, 17, 17, 14),
    (14, 17, 17, 17, 17, 15, 1, 2, 12),
)


# W tej skali niektóre znaki tracą prześwity lub cienkie kreski.
PIXEL_GLYPHS = {
    # szerokość, położenie względem linii bazowej, wiersze
    "°": (4, -9, [6, 9, 9, 6]),
    "C": (5, -9, [14, 17, 16, 16, 16, 16, 16, 17, 14]),
    "O": (5, -9, [14, 17, 17, 17, 17, 17, 17, 17, 14]),
    "d": (5, -9, [1, 1, 1, 13, 19, 17, 17, 19, 13]),
    "c": (4, -6, [6, 9, 8, 8, 9, 6]),
    "z": (4, -6, [15, 1, 2, 4, 8, 15]),
    "Ś": (5, -12, [2, 4, 0, 14, 17, 16, 16, 14, 1, 1, 17, 14]),
    "ź": (4, -9, [2, 4, 0, 15, 1, 2, 4, 8, 15]),
    "S": (5, -9, [14, 17, 16, 16, 14, 1, 1, 17, 14]),
    "o": (5, -6, [14, 17, 17, 17, 17, 14]),
    "g": (5, -6, [13, 19, 17, 17, 19, 13, 1, 17, 14]),
    "u": (5, -6, [17, 17, 17, 17, 19, 13]),
    "n": (5, -6, [22, 25, 17, 17, 17, 17]),
    "s": (4, -6, [7, 8, 6, 1, 1, 14]),
    "ł": (5, -9, [4, 4, 5, 6, 12, 20, 4, 4, 2]),
    "a": (5, -6, [14, 1, 15, 17, 19, 13]),
    "w": (7, -6, [65, 65, 73, 73, 42, 20]),
    "-": (4, -5, [15]),
    ".": (1, -1, [1]),
    ":": (1, -7, [1, 0, 0, 0, 1]),
    "/": (3, -8, [1, 1, 1, 2, 2, 2, 4, 4, 4]),
    "k": (4, -8, [8, 8, 9, 10, 12, 12, 10, 9]),
    "m": (7, -6, [118, 73, 73, 73, 73, 73]),
    "h": (4, -8, [8, 8, 14, 9, 9, 9, 9, 9]),
    "%": (7, -9, [48, 73, 74, 52, 8, 22, 41, 73, 6]),
}


def small_glyph(font, character):
    if character.isdigit() or character in PIXEL_GLYPHS:
        if character.isdigit():
            width, top, rows = 5, -9, PIXEL_DIGITS[int(character)]
        else:
            width, top, rows = PIXEL_GLYPHS[character]
        image = Image.new("1", (width, len(rows)))
        image.putdata([(row >> bit) & 1 for row in rows for bit in reversed(range(width))])
        return image, width + 1, 0, top
    if character == " ":
        return Image.new("1", (0, 0)), 3, 0, 0
    image = Image.new("1", (20, 20))
    ImageDraw.Draw(image).text((2, 14), character, font=font, anchor="ls", fill=1)
    bounds = image.getbbox()
    image = image.crop(bounds)
    return image, image.width + 1, 0, bounds[1] - 14


def generate_font(small=False):
    size = 12 if small else 29
    name = "HomeSmall" if small else "RobotoCondensedMedium"
    characters = "".join(map(chr, range(32, 123))) + "°łŚź" if small else "-./0123456789:"
    font = ImageFont.truetype(str(ROOT / "assets" / "fonts" / "RobotoCondensed.ttf"), size)
    font.set_variation_by_axes([500])
    glyphs = []
    bitmap = []
    for character in characters:
        if small:
            mask, advance, x, y = small_glyph(font, character)
        else:
            bounds = font.getbbox(character, anchor="ls")
            x, y = bounds[:2]
            image = Image.new("L", (bounds[2] - x, bounds[3] - y))
            ImageDraw.Draw(image).text((-x, -y), character, font=font, anchor="ls", fill=255)
            mask = image.point(lambda value: 255 if value >= 160 else 0).convert("1")
            advance = round(font.getlength(character))
        width, height = mask.size
        assert width <= 16 and height <= 24, (character, mask.size)
        offset = len(bitmap)
        bits = [mask.getpixel((x, y)) for y in range(height) for x in range(width)]
        for start in range(0, len(bits), 8):
            byte = 0
            for index, bit in enumerate(bits[start:start + 8]):
                if bit:
                    byte |= 0x80 >> index
            bitmap.append(byte)
        glyphs.append((offset, width, height, advance, x, y))
    lines = ["#pragma once", "#include <Arduino_GFX_Library.h>",
             "// Roboto Condensed Medium 12 px, SIL OFL 1.1." if small else
             "// Roboto Condensed Medium 29 px, cyfry i znaki temperatury; SIL OFL 1.1.",
             "// Źródło i licencja: assets/fonts/RobotoCondensed.ttf, assets/fonts/OFL.txt."]
    if small:
        lines.append("// Własne cyfry 5 × 9 px. Kody 123–126: ° ł Ś ź.")
    write_array(lines, name + "Bitmaps", bitmap, "uint8_t")
    lines.append("const GFXglyph " + name + "Glyphs[] PROGMEM = {")
    for offset, width, height, advance, x, y in glyphs:
        lines.append(f"    {{{offset}, {width}, {height}, {advance}, {x}, {y}}},")
    first = ord(characters[0])
    last = first + len(characters) - 1
    lines.extend(["};", "const GFXfont " + name + " PROGMEM = {",
                  "    (uint8_t *)" + name + "Bitmaps,",
                  "    (GFXglyph *)" + name + "Glyphs,",
                  f"    0x{first:02X}, 0x{last:02X}, {size}", "};", ""])
    path = ROOT / "include" / (name + ".h")
    path.write_text("\n".join(lines), encoding="utf-8")
    print(name, len(glyphs))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--preview", action="store_true")
    arguments = parser.parse_args()
    if arguments.preview:
        preview()
    else:
        generate_icons()
        generate_font()
        generate_font(small=True)

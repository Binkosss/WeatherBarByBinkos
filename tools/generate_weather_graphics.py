"""Generuje bitmapy RGB565 i maski ekranu Pogoda z lokalnych źródeł.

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
        source = resvg_py.svg_to_bytes(svg_string=svg, width=128, height=128)
        left, top, right, bottom = Image.open(io.BytesIO(source)).getbbox()
        side = max(right - left, bottom - top)
        x = (left + right - side) / 2
        y = (top + bottom - side) / 2
        svg = svg.replace('viewBox="0 0 128 128"', f'viewBox="{x} {y} {side} {side}"')
        png = resvg_py.svg_to_bytes(svg_string=svg, width=size, height=size)
        image = Image.open(io.BytesIO(png)).convert("RGBA")
        assert any(0 < a < 255 for a in image.getchannel("A").get_flattened_data()), name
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


# Krzywe symboli mają wymiary pól LCD. Rasteryzator oblicza pokrycie krawędzi.
SYMBOLS = {
    "POPUP_LEFT": (5, 22, '<path d="M5 .5H4.5a4 4 0 0 0-4 4v13a4 4 0 0 0 4 4H5"/>'),
    "POPUP_RIGHT": (5, 22, '<path d="M0 .5H.5a4 4 0 0 1 4 4v13a4 4 0 0 1-4 4H0"/>'),
    "PIN": (9, 11, '<path d="M4.5 10.3C3 8.6.9 6.4.9 4.3a3.6 3.6 0 1 1 7.2 0c0 2.1-2.1 4.3-3.6 6Z"/>'
                   '<circle cx="4.5" cy="4.3" r="1"/>'),
    "DROP": (9, 12, '<path d="M4.5 .8C3 3 .7 5.7.7 7.6a3.8 3.8 0 0 0 7.6 0C8.3 5.7 6 3 4.5 .8Z"/>'),
    "WIND": (13, 11, '<path d="M1.8 3.5h4a1.45 1.45 0 1 0-1.4-1.9M.6 5.5h10a1.65 1.65 0 1 0-1.5-2.3'
                     'M2 7.6h4.2a1.4 1.4 0 1 1-1.4 1.8"/>'),
    "SUN": (12, 9, '<path d="M.6 8.3h10.8M2.8 7a3.2 3.2 0 0 1 6.4 0M6 .6v1.5M1.7 2l1 1M9.3 3l1-1'
                   'M.6 5.3l.8.2M10.6 5.5l.8-.2"/>'),
}


def symbol_mask(width, height, shapes):
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
           'fill="none" stroke="white" stroke-width="1.1" stroke-linecap="round" '
           f'stroke-linejoin="round">{shapes}</svg>')
    return Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_string=svg))).getchannel("A")


def glyph_mask(font, character, family):
    if character == "ł":
        # Trzon na osi piksela i dłuższa ukośna kreska, by „ł” nie przypominało „t”.
        return symbol_mask(7, 10, '<path d="M3.5 .55v8.9M1.6 6.4l4-3.1"/>'), -10

    width = round(font.getlength(character))
    if family == "LARGE":
        width = {"-": 8, ".": 7, ":": 8}.get(character, 14)
    elif family == "TIMES":
        width = {"-": 4, ".": 2, "/": 4, ":": 2}.get(character, 6)
    elif character.isdigit():
        width = 7
    else:
        width = {"-": 5, ".": 2, "°": 5, "C": 8, "r": 5, "g": 8, "z": 6}.get(character, width)
    mask, (_, top) = font.getmask2(character, mode="L", anchor="ls")
    if not mask.getbbox():
        return Image.new("L", (width, 0)), 0
    image = Image.frombytes("L", mask.size, bytes(mask))
    left, _, right, _ = image.getbbox()
    x = (width - right + left) // 2 - left
    if character == "." and family != "LARGE":
        x = 0
    if character == "1":
        x = 1 if family == "LARGE" else 0
    if family == "LARGE":
        # Cała komórka nadpisuje poprzednią cyfrę przy zmianie minuty.
        cell = Image.new("L", (width, 24))
        if character == ":":
            top -= 2
        if character == "-":
            top -= 1
        cell.paste(image, (x, 22 + top))
        return cell, -22
    cell = Image.new("L", (width, image.height))
    cell.paste(image, (x, 0))
    return cell, top


def pack_mask(pixels, image, top):
    assert image.width * image.height <= 16 * 24
    offset = len(pixels)
    coverage = [(value + 8) // 17 for value in image.get_flattened_data()]
    coverage.append(0)
    for index in range(0, len(coverage) - 1, 2):
        pixels.append(coverage[index] << 4 | coverage[index + 1])
    return f"{{{offset}, {image.width}, {image.height}, {top}}}"


def generate_home_graphics():
    lines = ["#pragma once", "#include <Arduino.h>", "",
             "// Wygenerowano przez tools/generate_weather_graphics.py.",
             "// Roboto, SIL OFL 1.1. Źródło i licencja w tools/gui-preview/fonts/.",
             "namespace homeGraphics", "{", "struct Glyph", "{", "    uint16_t offset;",
             "    uint8_t width;", "    uint8_t height;", "    int8_t top;", "};",
             "struct Font", "{", "    const Glyph *glyphs;", "    uint8_t first;",
             "    uint8_t last;", "};", ""]
    pixels = []
    font_path = str(ROOT / "tools/gui-preview/fonts/Roboto.ttf")
    numbers = "-./0123456789:"
    letters = "".join(map(chr, range(32, 123))) + "°łŚźść"
    for family, chars, size, weight, stretch in (
            ("SMALL", letters, 13, 440, 93),
            ("TIMES", numbers, 12, 440, 82),
            ("LARGE", numbers, 27, 445, 88)):
        font = ImageFont.truetype(font_path, size)
        font.set_variation_by_axes([weight, stretch])
        lines.append(f"constexpr Glyph {family}_GLYPHS[] = {{")
        for character in chars:
            image, top = glyph_mask(font, character, family)
            lines.append("    " + pack_mask(pixels, image, top) + ",")
        first = ord(chars[0])
        last = first + len(chars) - 1
        lines.extend(["};", f"constexpr Font {family} = {{{family}_GLYPHS, {first}, {last}}};", ""])
    # Jednostka mieści się nawet po pięcioznakowej prędkości.
    unit = ImageFont.truetype(font_path, 11)
    unit.set_variation_by_axes([445, 80])
    mask, (_, top) = unit.getmask2("km/h", mode="L", anchor="ls")
    assert mask.size[0] <= 23
    image = Image.frombytes("L", mask.size, bytes(mask))
    lines.append(f"constexpr Glyph KMH = {pack_mask(pixels, image, top)};")
    for name, (width, height, shapes) in SYMBOLS.items():
        mask = symbol_mask(width, height, shapes)
        lines.append(f"constexpr Glyph {name} = {pack_mask(pixels, mask, 0)};")
    assert len(pixels) < 65536
    write_array(lines, "COVERAGE", pixels, "uint8_t")
    lines.extend(["}", ""])
    (ROOT / "include/home_graphics.h").write_text("\n".join(lines), encoding="utf-8")
    print("Maski 4-bitowe:", len(pixels), "B")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--preview", action="store_true")
    arguments = parser.parse_args()
    if arguments.preview:
        preview()
    else:
        generate_icons()
        generate_home_graphics()

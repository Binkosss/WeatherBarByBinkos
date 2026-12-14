"""Generate RGB565 bitmaps and home screen masks from local assets.

Requires: pip install "Pillow>=13" resvg-py
Run:     python tools/generate_weather_graphics.py --preview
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


def forecast_icon(name):
    """Fit outlines and precipitation symbols to a 24 x 24 grid."""
    sky = "#C7D2E6"
    ice = "#90D5F9"
    gold = "#F5D98B"
    cloud = ('<path d="M6 17.5a4.5 4.5 0 1 1 .6-9a6 6 0 0 1 11.6 1'
             'a4 4 0 1 1 .4 8Z" fill="#192435"/>')
    moon = '<path d="M11 3a9 9 0 1 0 10 11A9 9 0 0 1 11 3Z" fill="#152233"/>'
    sun = (f'<g stroke="{gold}"><circle cx="12" cy="12" r="5.6" fill="{gold}"/>'
           '<path d="M12 1v2m0 18v2M1 12h2m18 0h2M4 4l1.5 1.5m13 13L20 20M4 20l1.5-1.5m13-13L20 4"/></g>')
    flake = (f'<g stroke="{ice}">' + ''.join(
        f'<path transform="rotate({angle} 12 12)" d="M12 2v10M9 4l3 2 3-2"/>'
        for angle in range(0, 360, 60)) + '</g>')
    if name == "not-available":
        drawing = '<path d="M5 12h5m4 0h5"/>'
    elif name.startswith("clear-"):
        drawing = sun if name.endswith("day") else moon
    elif name in ("snow", "snowflake"):
        drawing = flake
    elif name == "overcast":
        drawing = f'<g transform="translate(0 1)">{cloud}</g>'
    else:
        drawing = ""
        night = "night" in name
        mixed = night or "day" in name
        mild = name.startswith("mostly-")
        heavy = name.startswith("extreme")
        showers = name.endswith(("rain", "snow"))
        if mixed:
            scale = .8 if mild else .66
            offset = 5 if mild else 8
            drawing = f'<g transform="translate({offset} 0) scale({scale})">{moon if night else sun}</g>'
        if mixed and not showers:
            scale = .64 if mild else .83
            drawing += f'<g transform="translate(0 {10 if mild else 6}) scale({scale})">{cloud}</g>'
        else:
            shade = "#83B8F4" if heavy else sky
            if mixed:
                drawing += f'<g transform="translate(0 1) scale(.86)" stroke="{shade}">{cloud}</g>'
            else:
                drawing += f'<g transform="translate(0 -2)" stroke="{shade}">{cloud}</g>'
            if "fog" in name:
                drawing += '<path d="M3 19h13m-9 3h14"/>'
            elif "thunder" in name:
                drawing += f'<path d="M12 12l-3 6h4l-2 5 6-7h-5l3-4Z" fill="{gold}" stroke="{gold}" stroke-width="1"/>'
                if name.endswith("hail"):
                    drawing += '<path d="M5 19v.5m14 0v.5"/>'
            else:
                count = 2 if name in ("rain", "drizzle", "sleet") else 3
                if heavy:
                    count = 4
                for index in range(count):
                    x = 12 + (index - (count - 1) / 2) * 5
                    if name.endswith("snow") or ("sleet" in name and index % 2):
                        drawing += f'<path d="M{x} 18v4m-1.7-3 3.4 2m-3.4 0 3.4-2" stroke="{ice}" stroke-width="1.25"/>'
                    elif "drizzle" in name:
                        drawing += f'<circle cx="{x}" cy="{19 + index % 2 * 2}" r=".5" stroke="{ice}"/>'
                    else:
                        drawing += f'<path d="M{x+1} 18.5l-2 3.5" stroke="{ice}"/>'
    svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" '
           f'fill="none" stroke="{sky}" stroke-width="1.7" stroke-linecap="round" '
           f'stroke-linejoin="round"><rect width="24" height="24" fill="#080B10" stroke="none"/>{drawing}</svg>')
    return Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_string=svg))).convert("RGB")


def icon_image(name, size):
    if size == 24:
        return forecast_icon(name)
    svg = (SOURCE / (name + ".svg")).read_text(encoding="utf-8")
    for old, new in COLORS.items():
        svg = svg.replace(old, new)
    # Expose more of the sun or moon above the cloud.
    if name.startswith("partly-cloudy-"):
        svg = svg.replace('<g id="Sun">', '<g id="Sun" transform="translate(39 37) scale(1.35) translate(-39 -51)">')
        svg = svg.replace('<g id="Moon">', '<g id="Moon" transform="translate(37 34) scale(1.3) translate(-37 -47)">')
    # Measure in SVG coordinates and rasterize directly to the LCD grid.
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
            # Use the same quantized RGB565 colors as the display.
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
    lines = ["#pragma once", "#include <Arduino.h>", "", "// 48 px icons adapted from Meteocons SVG Static 0.1.0 by Bas Milius (MIT, assets/meteocons-flat/LICENSE).",
             "// RGB565 pixels use the native byte order of the RP2040.",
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


# Define curves in LCD pixels so the rasterizer computes edge coverage.
SYMBOLS = {
    "THERMOMETER": (12, 19, '<path d="M3.6 10V3.5a2.4 2.4 0 0 1 4.8 0V10a4.5 4.5 0 1 1-4.8 0Z M6 6v8"/><circle cx="6" cy="14" r="1.3"/>'),
    "RAIN": (14, 18, '<path d="M7 1C6 3.2 1.4 8.6 1.4 11.6a5.6 5.6 0 1 0 11.2 0C12.6 8.6 8 3.2 7 1Z"/>'),
    "CLOUD": (20, 14, '<path d="M5 12.5a4 4 0 1 1 0-8A5.5 5.5 0 0 1 15.5 6a3.3 3.3 0 1 1 0 6.5Z"/>'),
    "BAROMETER": (18, 18, '<circle cx="9" cy="9" r="7.8"/><path d="M4 8a5.2 5.2 0 0 1 10 0M9 10l3-4"/><circle cx="9" cy="10" r="1.2"/>'),
    "SUNRISE": (20, 18, '<path d="M1 15.5h18M4.5 15a5.5 5.5 0 1 1 11 0M10 6V1m-2.5 2.5L10 1l2.5 2.5M2 7l2 2m12 0 2-2M1 12h1m15 0h2"/>'),
    "SUNSET": (20, 18, '<path d="M1 15.5h18M4.5 15a5.5 5.5 0 1 1 11 0M10 1v5M7.5 3.5 10 6l2.5-2.5M2 7l2 2m12 0 2-2M1 12h1m15 0h2"/>'),
    "BREEZE": (20, 16, '<path d="M2 5.5h9a2.5 2.5 0 1 0-2.4-3.1M1 8.5h15a2.6 2.6 0 1 0-2.4-3.6M4 11.5h7a2 2 0 1 1-1.9 2.7"/>'),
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
        # Align the stem and extend the diagonal to distinguish Polish l with stroke from t.
        return symbol_mask(7, 10, '<path d="M3.5 .55v8.9M1.6 6.4l4-3.1"/>'), -10

    width = round(font.getlength(character))
    if family == "CAPTION":
        width = max(width, 2)
        if character.isdigit():
            width = 6
    elif family == "VALUE":
        width = {"-": 7, ".": 5, ":": 5}.get(character, 10)
    elif family == "LARGE":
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
    if character == "." and family in ("SMALL", "TIMES"):
        x = 0
    if character == "1":
        x = 1 if family == "LARGE" else 0
    if family == "LARGE":
        # Overwrite the entire cell to erase the previous digit when the minute changes.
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
             "// Generated by tools/generate_weather_graphics.py.",
             "// Roboto glyphs by The Roboto Project Authors (SIL OFL 1.1, assets/fonts/OFL.txt).",
             "namespace homeGraphics", "{", "struct Glyph", "{", "    uint16_t offset;",
             "    uint8_t width;", "    uint8_t height;", "    int8_t top;", "};",
             "struct Font", "{", "    const Glyph *glyphs;", "    uint8_t first;",
             "    uint8_t last;", "};", ""]
    pixels = []
    font_path = str(ROOT / "assets/fonts/Roboto.ttf")
    numbers = "-./0123456789:"
    letters = "".join(map(chr, range(32, 123))) + "°łŚźść"
    for family, chars, size, weight, stretch in (
            ("SMALL", letters, 13, 440, 93),
            ("TIMES", numbers, 12, 440, 82),
            ("LARGE", numbers, 27, 445, 88),
            ("CAPTION", letters + "ó", 11, 475, 88),
            ("VALUE", numbers, 19, 475, 90)):
        font = ImageFont.truetype(font_path, size)
        font.set_variation_by_axes([weight, stretch])
        lines.append(f"constexpr Glyph {family}_GLYPHS[] = {{")
        for character in chars:
            image, top = glyph_mask(font, character, family)
            lines.append("    " + pack_mask(pixels, image, top) + ",")
        first = ord(chars[0])
        last = first + len(chars) - 1
        lines.extend(["};", f"constexpr Font {family} = {{{family}_GLYPHS, {first}, {last}}};", ""])
    # Leave room for the unit after a five-character speed.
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

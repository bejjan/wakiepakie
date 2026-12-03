#!/usr/bin/env python3
"""Build the Kompis v2 clock face's data (design Update 49) into art/kompis2_gen.h.

    python3 tools/kompis2gen.py --potta PottaOne-Regular.ttf --pixelify PixelifySans[wght].ttf
    python3 tools/kompis2gen.py ... --preview DIR    # also renders every glyph set to DIR

Inputs:
    art/kompis_v2/scenery/*.png   the scenery layers: LA, native 1/3 scale (each pixel is 3x3 on
                                  screen), only the eight palette grays, alpha 0 or 255
    art/kompis_v2/ui/day|night/   the plates, icons and battery, the same format
    art/kompis_v2/palettes.json   the gray palette, the light-role tables, the band's dot patterns
    art/kompis_v2/scenes.json     the reference screens (positions; read by kompis2.cpp's author)
    two OFL Google Fonts, not kept in the repo (download them from github.com/google/fonts):
      Potta One (ofl/pottaone/PottaOne-Regular.ttf): the time (139 px) and the date (29 px),
        white with a 4 px black outline outside; the shadow is drawn from the same glyph
      Pixelify Sans, its Bold instance (ofl/pixelifysans/PixelifySans[wght].ttf): the
        temperature (37 px) and the alarm time (47 px)

Layers become one byte per native pixel (the gray index 0-7, or 8 for transparent),
zlib-compressed: the dithered skies compress far better that way than as runs. The firmware
inflates one layer at a time (the ESP32's ROM has tinfl). Terrain and cloud layers store light
roles, which the firmware maps through the palettes for dawn, dusk and night.

Glyphs are run-length streams (runs.h): "white" runs are the letter, "black" runs its outline
(none for Pixelify), with their offset from the pen position on the baseline and their advance.
Only the characters the clock can show are built: digits and ':' for the time, the weekday and
month names (strings.cpp, both languages) for the date, digits, '-' and the degree sign for the
temperature, digits, ':' and the "off" word for the alarm. Anything unexpected stops the script.
"""
import argparse
import json
import os
import re
import sys
import zlib

from PIL import Image, ImageChops, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from imageruns import encode_checked, c_array  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, 'art', 'kompis_v2')
OUT = os.path.join(ROOT, 'art', 'kompis2_gen.h')
TRANSPARENT = 8

UI_NAMES = ['chrome_weather', 'chrome_alarm', 'chrome_menu',
            'icon_sunny', 'icon_partly', 'icon_cloudy', 'icon_fog', 'icon_rain', 'icon_snow', 'icon_wind',
            'icon_clearnight', 'icon_bell', 'icon_belloff', 'icon_menu',
            'battery/low', 'battery/25pct', 'battery/50pct', 'battery/75pct', 'battery/100pct', 'battery/charging']


def fail(msg):
    raise SystemExit(f'kompis2gen: {msg}')


def c_ident(name):
    return re.sub(r'\W+', '_', name).strip('_').upper()


def load_layer(path, palette):
    im = Image.open(path)
    if im.mode not in ('LA', 'RGBA', 'L'):
        fail(f'{path}: mode {im.mode}')
    im = im.convert('LA')
    w, h = im.size
    if w > 255 or h > 255:
        fail(f'{path}: {w}x{h} is too big for a native layer')
    out = bytearray()
    for v, a in im.getdata():
        if a == 0:
            out.append(TRANSPARENT)
        elif a == 255 and v in palette:
            out.append(palette.index(v))
        else:
            fail(f'{path}: pixel ({v},{a}) is not a palette gray or transparent')
    return w, h, bytes(out)


def layer_entry(name, w, h, data, out, arrays):
    z = zlib.compress(data, 9)
    arr = f'z_{c_ident(name).lower()}'
    arrays.append(c_array(arr, z))
    out.append(f'    {{{w}, {h}, {len(z)}, {arr}}}, // {name}')
    return len(z)


def date_chars():
    s = open(os.path.join(ROOT, 'strings.cpp'), encoding='utf-8').read()
    chars = set('0123456789 ')
    for table in ('WEEKDAYS', 'MONTHS_SHORT'):
        m = re.search(table + r'\[LANG_COUNT\]\[\d+\] = \{(.*?)\n\};', s, re.S)
        if not m:
            fail(f'strings.cpp: no {table}')
        for word in re.findall(r'"([^"]*)"', m.group(1)):
            chars.update(word)
            chars.update(word[:1].upper())  # capitalizeFirst() at the start of the line
    return chars


def off_words():
    s = open(os.path.join(ROOT, 'strings.h'), encoding='utf-8').read()
    m = re.search(r'X\(COMMON_OFF_TILE, "([^"]*)", "([^"]*)"\)', s)
    if not m:
        fail("strings.h: no COMMON_OFF_TILE")
    return set(m.group(1) + m.group(2))


def disk(r):
    return [(dx, dy) for dy in range(-r, r + 1) for dx in range(-r, r + 1) if dx * dx + dy * dy <= r * r + r]


def glyph(font, ch, outline):
    size = font.size
    canvas = Image.new('L', (3 * size + 40, 3 * size + 40), 0)
    ox, oy = size + 20, 2 * size + 20
    ImageDraw.Draw(canvas).text((ox, oy), ch, font=font, fill=255, anchor='ls')
    fill = canvas.point(lambda v: 255 if v >= 128 else 0)
    shape = fill
    if outline:
        grown = Image.new('L', fill.size, 0)
        for dx, dy in disk(outline):
            grown = ImageChops.lighter(grown, ImageChops.offset(fill, dx, dy))
        shape = grown
    box = shape.getbbox()
    adv = int(round(font.getlength(ch)))
    if not box:  # the space
        return {'ch': ch, 'x': 0, 'y': 0, 'w': 0, 'h': 0, 'adv': adv, 'kinds': []}
    x0, y0, x1, y1 = box
    f = fill.crop(box).load()
    s = shape.crop(box).load()
    w, h = x1 - x0, y1 - y0
    if w > 255 or h > 255:
        fail(f'glyph {ch!r} is {w}x{h}')
    kinds = [1 if f[x, y] else (2 if s[x, y] else 0) for y in range(h) for x in range(w)]
    return {'ch': ch, 'x': x0 - ox, 'y': y0 - oy, 'w': w, 'h': h, 'adv': adv, 'kinds': kinds}


def build_font(name, font, chars, outline, arrays, out, preview):
    asc, desc = font.getmetrics()
    glyphs = []
    for ch in sorted(chars, key=lambda c: ord(c)):
        code = ord(ch)
        if code > 255:
            fail(f'{name}: {ch!r} is outside Latin-1')
        g = glyph(font, ch, outline)
        glyphs.append(g)
    total = 0
    rows = []
    for g in glyphs:
        arr = f'g_{name.lower()}_{ord(g["ch"]):02x}'
        if g['kinds']:
            runs = encode_checked(g['kinds'])
            total += len(runs)
            arrays.append(c_array(arr, runs))
        else:
            arr = 'nullptr'
        rows.append(f'    {{0x{ord(g["ch"]):02X}, {g["x"]}, {g["y"]}, {g["w"]}, {g["h"]}, {g["adv"]}, {arr}}},')
    out.append(f'const Glyph GLYPHS_{name}[] = {{')
    out.extend(rows)
    out.append('};')
    out.append(f'const Font FONT_{name} = {{GLYPHS_{name}, {len(glyphs)}, {asc}, {desc}, {outline}}};')
    if preview:
        pad = 10
        W = sum(max(g['adv'], g['w']) + pad for g in glyphs) + pad
        H = asc + desc + 2 * outline + 2 * pad
        im = Image.new('L', (W, H), 128)
        x = pad
        for g in glyphs:
            for i, k in enumerate(g['kinds']):
                if k:
                    im.putpixel((x + g['x'] + i % g['w'], pad + asc + outline + g['y'] + i // g['w']), 255 if k == 1 else 0)
            x += max(g['adv'], g['w']) + pad
        im.save(os.path.join(preview, f'font_{name.lower()}.png'))
    return total, len(glyphs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--potta', required=True, help='PottaOne-Regular.ttf')
    ap.add_argument('--pixelify', required=True, help='PixelifySans[wght].ttf')
    ap.add_argument('--preview', metavar='DIR')
    args = ap.parse_args()
    if args.preview:
        os.makedirs(args.preview, exist_ok=True)

    pal = json.load(open(os.path.join(SRC, 'palettes.json')))
    palette = pal['palette']
    if len(palette) != 8:
        fail('palettes.json: the palette must have eight grays')

    arrays, out = [], []
    # ---- Scenery ----
    scen = sorted(f[:-4] for f in os.listdir(os.path.join(SRC, 'scenery')) if f.endswith('.png'))
    out.append('enum LayerId : uint8_t\n{')
    out.extend(f'    L_{c_ident(n)},' for n in scen)
    out.append('    L_COUNT\n};')
    table = []
    zbytes = 0
    for n in scen:
        w, h, data = load_layer(os.path.join(SRC, 'scenery', n + '.png'), palette)
        zbytes += layer_entry(n, w, h, data, table, arrays)
    out.append('const Layer LAYERS[L_COUNT] = {')
    out.extend(table)
    out.append('};')
    # ---- UI, day and night ----
    out.append('enum UiId : uint8_t\n{')
    out.extend(f'    U_{c_ident(n)},' for n in UI_NAMES)
    out.append('    U_COUNT\n};')
    out.append('const Layer UI[2][U_COUNT] = { // [0] day, [1] night')
    for mode in ('day', 'night'):
        table = []
        for n in UI_NAMES:
            path = os.path.join(SRC, 'ui', mode, n + '.png')
            if not os.path.exists(path):
                fail(f'{path} is missing')
            w, h, data = load_layer(path, palette)
            zbytes += layer_entry(f'{mode}_{n}', w, h, data, table, arrays)
        out.append('  {')
        out.extend('    ' + t for t in table)
        out.append('  },')
    out.append('};')
    out.append('const uint8_t TERRAIN_ROLES[4][8] = { // Day, Dawn, Dusk, Night: light role -> gray index')
    for m in ('Day', 'Dawn', 'Dusk', 'Night'):
        out.append('    {' + ', '.join(str(v) for v in pal['terrain'][m]) + '},')
    out.append('};')
    out.append('const uint8_t CLOUD_ROLES[4][8] = {')
    for m in ('Day', 'Dawn', 'Dusk', 'Night'):
        out.append('    {' + ', '.join(str(v) for v in pal['cloud'][m]) + '},')
    out.append('};')
    band = pal['band']
    out.append('// The band (rows 0-230): gray index i -> a 3x3 cell with BAND_INK[i] black dots, in the')
    out.append('// order BAND_T[y % 3][x % 3] (a dot where BAND_T < BAND_INK[i]).')
    out.append('const uint8_t BAND_T[3][3] = {' + ', '.join('{' + ', '.join(map(str, r)) + '}' for r in band['T']) + '};')
    out.append('const uint8_t BAND_INK[8] = {' + ', '.join(str(band['INK'][str(i)]) for i in range(8)) + '};')
    out.append(f'const int BAND_ROWS = {int(band["rows"].split("-")[1]) + 1};')

    # ---- Fonts ----
    potta = lambda px: ImageFont.truetype(args.potta, px)

    def pixelify(px):
        f = ImageFont.truetype(args.pixelify, px)
        f.set_variation_by_name('Bold')
        return f
    fonts = [('TIME', potta(139), set('0123456789:'), 4),
             ('DATE', potta(29), date_chars(), 4),
             ('TEMP', pixelify(37), set('0123456789-°'), 0),
             ('ALARM', pixelify(47), set('0123456789:') | off_words(), 0)]
    gbytes = 0
    for name, font, chars, outline in fonts:
        n, count = build_font(name, font, chars, outline, arrays, out, args.preview)
        gbytes += n

    head = ['// Generated by tools/kompis2gen.py from art/kompis_v2/ and the Potta One and Pixelify Sans',
            '// fonts (SIL Open Font License 1.1) - do not edit. The Kompis v2 clock face (design Update 49);',
            '// included by kompis2.cpp only.',
            '#pragma once', '#include <Arduino.h>', '', 'namespace k2', '{',
            '// A layer at native size (1/3 of the screen): one byte a pixel, the gray index 0-7 or 8 for',
            '// transparent, zlib-compressed.',
            'struct Layer\n{\n    uint8_t w, h;\n    uint16_t zlen;\n    const uint8_t *z;\n};',
            '// A glyph: a run-length stream (runs.h) of the letter ("white") and its outline ("black"),',
            '// at (x, y) from the pen on the baseline.',
            'struct Glyph\n{\n    uint8_t code; // Latin-1\n    int16_t x, y;\n    uint8_t w, h, adv;\n    const uint8_t *runs;\n};',
            'struct Font\n{\n    const Glyph *glyphs;\n    uint8_t count;\n    uint8_t ascent, descent, outline;\n};',
            '']
    open(OUT, 'w').write('\n'.join(head + arrays + [''] + out + ['} // namespace k2', '']))
    print(f'{os.path.relpath(OUT, ROOT)}: {len(scen)} scenery layers and {2 * len(UI_NAMES)} UI images '
          f'({zbytes} bytes zlib), {sum(1 for _ in fonts)} fonts ({gbytes} bytes of runs)')


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Build the Kompis v2 clock face's data (design Updates 49 and 64) into src/art/kompis2_gen.h.

    python3 tools/kompis2gen.py

Inputs:
    art/kompis_v2/scenery/*.png   the sky, sun, moons, clouds and weather: LA, native 1/3 scale (each
                                  pixel is 3x3 on screen), only the eight palette grays, alpha 0 or 255
    art/kompis_v2/city/           the city backgrounds as loose pieces, the same format, and city.json:
                                  each piece's place, back to front
    art/kompis_v2/ui/day|night/   the battery (the plates and icons there aren't used any more), the same format
    art/pixel_v3/titles/          the title screens of the games (Update 112), the same format, and
                                  layout.json with their places
    art/kompis_v2/palettes.json   the gray palette, the light-role tables, the band's dot patterns
    art/kompis_v2/scenes.json     the reference screens (positions; read by kompis2.cpp's author)

Layers become one byte per native pixel (the gray index 0-7, or 8 for transparent),
zlib-compressed: the dithered skies compress far better that way than as runs. The firmware
inflates one layer at a time (the ESP32's ROM has tinfl). City and cloud layers store light
roles, which the firmware maps through the palettes for dawn, dusk and night.

A city's pieces are put together here, into one layer each for the skyline far off, everything in
front of it, the windows lit from dawn and those lit at dusk and night, the snow on the roofs and
the lights on the water. What a nearer piece covers is left out, so the firmware only has to draw
them in that order.
"""
import json
import os
import re
import zlib

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, 'art', 'kompis_v2')
OUT = os.path.join(ROOT, 'src', 'art', 'kompis2_gen.h')
TITLES = os.path.join(ROOT, 'art', 'pixel_v3', 'titles')
TRANSPARENT = 8

UI_NAMES = ['battery/low', 'battery/25pct', 'battery/50pct', 'battery/75pct', 'battery/100pct'] # the rest is in pixel3gen.py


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


def c_array(name, data):
    lines = [f'static const uint8_t {name}[] PROGMEM = {{ // {len(data)} bytes']
    for i in range(0, len(data), 24):
        lines.append('    ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 24]) + ',')
    lines.append('};')
    return '\n'.join(lines)


def layer_entry(name, w, h, data, out, arrays):
    z = zlib.compress(data, 9)
    arr = f'z_{c_ident(name).lower()}'
    arrays.append(c_array(arr, z))
    out.append(f'    {{{w}, {h}, {len(z)}, {arr}}}, // {name}')
    return len(z)


# The games as in GameTitle (game_pages.h): the scene (and the line under the logo), and the logo in
# Swedish and in English.
GAME_TITLES = (('memory', 'memory', 'memory'), ('solitaire', 'patiens', 'solitaire'),
               ('blocks', 'klossar', 'blocks'), ('maths', 'matte', 'maths'),
               ('quiz', 'pappa_fragar', 'dad_asks'))
CITY_LAYERS = ('far', 'art', 'early', 'late', 'snow', 'glow')


def city_layers(place, pieces, palette):
    """The pieces of one city as CITY_LAYERS: name -> (x, y, w, h, data)."""
    N = 200
    cells = {k: bytearray([TRANSPARENT] * (N * N)) for k in CITY_LAYERS}

    def put(kind, part, covers):
        w, h, data = load_layer(os.path.join(SRC, 'city', part['file']), palette)
        if (w, h) != (part['w'], part['h']) or part['x'] < 0 or part['y'] < 0 or part['x'] + w > N or part['y'] + h > N:
            fail(f"{part['file']}: {w}x{h} at {part['x']}, {part['y']}")
        for k, v in enumerate(data):
            if v != TRANSPARENT:
                at = (part['y'] + k // w) * N + part['x'] + k % w
                cells[kind][at] = v
                for c in covers:
                    cells[c][at] = TRANSPARENT

    glow = [p['layers']['art'] for p in pieces if p['piece'] == 'glow']
    for k, p in enumerate(q for q in pieces if q['piece'] != 'glow'):
        if (p['piece'] == 'far') != (k == 0) or not set(p['layers']) <= {'art', 'early', 'late', 'snow'}:
            fail(f"city.json: {place}: {p['piece']} isn't expected there")
        if 'art' in p['layers']:
            put('far' if k == 0 else 'art', p['layers']['art'], ('early', 'late', 'snow', 'glow'))
        for kind, covers in (('early', ('snow',)), ('late', ('snow',)), ('snow', ())):
            if kind in p['layers']:
                put(kind, p['layers'][kind], covers)
        if k == 1:  # the water: the lights are on it, under everything else
            for g in glow:
                put('glow', g, ())
    out = {}
    for kind, c in cells.items():
        at = [i for i, v in enumerate(c) if v != TRANSPARENT]
        if not at:
            fail(f'{place}: nothing in {kind}')
        x0, x1 = min(i % N for i in at), max(i % N for i in at) + 1
        y0, y1 = min(at) // N, max(at) // N + 1
        out[kind] = (x0, y0, x1 - x0, y1 - y0, b''.join(bytes(c[y * N + x0:y * N + x1]) for y in range(y0, y1)))
    return out


def main():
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
    # ---- The cities ----
    city = json.load(open(os.path.join(SRC, 'city', 'city.json'), encoding='utf-8'))
    if city['windows_lit'] != {'Day': 0, 'Dawn': 1, 'Dusk': 2, 'Night': 2}:
        fail('city.json: other windows are lit than kompis2.cpp expects')
    out.append('enum CityLayerId : uint8_t\n{')
    out.extend(f'    C_{k.upper()},' for k in CITY_LAYERS)
    out.append('    C_COUNT\n};')
    out.append('struct CityLayer\n{\n    uint8_t x, y;\n    Layer layer;\n};')
    out.append('const CityLayer CITY_LAYERS[2][C_COUNT] = { // Stockholm, Umeå')
    for place in ('sthlm', 'umea'):
        out.append('  {')
        for kind, (x, y, w, h, data) in city_layers(place, city['places'][place]['pieces'], palette).items():
            table = []
            zbytes += layer_entry(f'{place}_{kind}', w, h, data, table, arrays)
            entry, note = table[0].strip().split(', // ')
            out.append(f'    {{{x}, {y}, {entry}}}, // {note}')
        out.append('  },')
    out.append('};')
    # ---- The title screens ----
    place = json.load(open(os.path.join(TITLES, 'layout.json'), encoding='utf-8'))['place']
    before, packed = zbytes, {None: '{0, 0, {0, 0, 0, nullptr}}'}

    def title_part(name):
        if name not in packed:
            w, h, data = load_layer(os.path.join(TITLES, name + '.png'), palette)
            table = []
            nonlocal zbytes
            zbytes += layer_entry('title_' + name, w, h, data, table, arrays)
            x, y = place.get(name, (0, 0))
            packed[name] = f"{{{x}, {y}, {table[0].strip().split(', // ')[0]}}}"
        return packed[name]

    out.append('struct GameTitleParts\n{\n    CityLayer scene, english, logo[2], line[2]; // english: what differs in its scene; line: what to do\n};')
    out.append(f'const GameTitleParts GAME_TITLES[{len(GAME_TITLES)}] = {{')
    for scene, sv, en in GAME_TITLES:
        patch = f'scene_{scene}_en'
        parts = [title_part(f'scene_{scene}'), title_part(patch if patch in place else None)]
        logos = [title_part(f'logo_{n}') for n in (sv, en)]
        lines = [title_part(f'line_{n}') for n in (scene, scene + '_en')]
        out.append(f'    {{{parts[0]},\n     {parts[1]},\n     {{{logos[0]},\n      {logos[1]}}},\n     {{{lines[0]},\n      {lines[1]}}}}}, // {scene}')
    out.append('};')
    tbytes = zbytes - before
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
    out.append('const uint8_t FAR_ROLES[4][8] = { // the skyline far off')
    for m in ('Day', 'Dawn', 'Dusk', 'Night'):
        out.append('    {' + ', '.join(str(v) for v in city['far_table'][m]) + '},')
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

    head = ['// Generated by tools/kompis2gen.py from art/kompis_v2/ - do not edit. The Kompis v2 clock',
            '// face (design Updates 49 and 64); included by kompis2.cpp only.',
            '#pragma once', '#include <Arduino.h>', '', 'namespace k2', '{',
            '// A layer at native size (1/3 of the screen): one byte a pixel, the gray index 0-7 or 8 for',
            '// transparent, zlib-compressed.',
            'struct Layer\n{\n    uint8_t w, h;\n    uint16_t zlen;\n    const uint8_t *z;\n};',
            '']
    open(OUT, 'w').write('\n'.join(head + arrays + [''] + out + ['} // namespace k2', '']))
    print(f'{os.path.relpath(OUT, ROOT)}: {len(scen)} scenery layers, 2 cities and {2 * len(UI_NAMES)} UI images '
          f'({zbytes} bytes zlib, {tbytes} of them the title screens)')


if __name__ == '__main__':
    main()

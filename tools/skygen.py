#!/usr/bin/env python3
"""Generate the Kompis weather skies from the design's sprites and layouts.

    python3 tools/skygen.py                  # writes art/weather_skies_gen.h
    python3 tools/skygen.py --preview DIR    # also writes DIR/sky_<mood>[_<n>].png

Inputs (design Update 41, exported from Figma section 10 and the "sky · <mood>" frames):
    art/weather_sprites/layouts.json   the sprites (name -> file, size) and the layouts:
                                       {mood, ink, items: [[sprite, x, y], ...]} in drawing order
    art/weather_sprites/sprites/*.png  RGBA, alpha 0 or 255, opaque pixels black or white

A sky is a full-screen 4x4 Bayer dither at ink/16, then each item's sprite at
its top-left (final screen coordinates; items may hang off the edge). Several
layouts may share a mood: the firmware picks one per day (skies.cpp).
art/weather_sprites/preview/ holds the design's renders of the layouts, for
comparing against --preview or a frame dump.

Only the sprites the layouts use go into flash, each as a run-length stream
(tools/imageruns.py, runs.h). Anything unexpected (an unknown mood or sprite, a
missing mood, a sprite that isn't three-state or doesn't match its size) stops
the script with an error, so a new export can't quietly drop part of a sky.

Run it after the design sends a new layouts.json or new sprites. Needs Pillow.
"""
import argparse
import json
import os
import re
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from imageruns import encode_checked, c_array  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, 'art', 'weather_sprites')
OUT = os.path.join(ROOT, 'art', 'weather_skies_gen.h')
N = 600
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]  # as fillDither()
MOODS = {'sun': 'WEATHER_SUN', 'clouds': 'WEATHER_CLOUDS', 'rain': 'WEATHER_RAIN', 'snow': 'WEATHER_SNOW'}


def fail(msg):
    raise SystemExit(f'skygen: {msg}')


def load_sprite(name, spec):
    path = os.path.join(SRC, spec['file'])
    if not os.path.exists(path):
        fail(f'sprite "{name}": {spec["file"]} not found')
    im = Image.open(path).convert('RGBA')
    if list(im.size) != list(spec['size']):
        fail(f'sprite "{name}": {spec["file"]} is {im.size[0]}x{im.size[1]}, layouts.json says {spec["size"]}')
    kinds = []
    for r, g, b, a in im.getdata():
        if a == 0:
            kinds.append(0)
        elif a == 255 and r == g == b and r in (0, 255):
            kinds.append(1 if r else 2)
        else:
            fail(f'sprite "{name}": pixel ({r},{g},{b},{a}) is not transparent, black or white')
    return im.size, kinds


def c_name(name):
    return 'sky_' + re.sub(r'\W+', '_', name).strip('_').lower()


def compose(layout, sprites):
    """The sky as the firmware draws it, for --preview."""
    px = [255 if BAYER[y % 4][x % 4] >= layout['ink'] else 0 for y in range(N) for x in range(N)]
    for name, sx, sy in layout['items']:
        (w, h), kinds = sprites[name]
        for j in range(h):
            y = sy + j
            if 0 <= y < N:
                for i in range(w):
                    x, k = sx + i, kinds[j * w + i]
                    if k and 0 <= x < N:
                        px[y * N + x] = 255 if k == 1 else 0
    im = Image.new('L', (N, N))
    im.putdata(px)
    return im.convert('1', dither=Image.NONE)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--preview', metavar='DIR')
    args = ap.parse_args()

    spec = json.load(open(os.path.join(SRC, 'layouts.json')))
    if spec.get('bayer', BAYER) != BAYER:
        fail('layouts.json uses a different Bayer matrix than fillDither()')
    layouts = spec['layouts']

    used = []
    for n, l in enumerate(layouts):
        where = f'layout {n} ({l.get("screen", "?")})'
        if l.get('mood') not in MOODS:
            fail(f'{where}: unknown mood "{l.get("mood")}" (expected one of {", ".join(MOODS)})')
        if not isinstance(l.get('ink'), int) or not 0 <= l['ink'] <= 16:
            fail(f'{where}: ink must be 0..16, got {l.get("ink")!r}')
        if not l.get('items'):
            fail(f'{where}: no items')
        for item in l['items']:
            if len(item) != 3 or not all(isinstance(v, int) for v in item[1:]):
                fail(f'{where}: item {item!r} is not [sprite, x, y]')
            if item[0] not in spec['sprites']:
                fail(f'{where}: unknown sprite "{item[0]}"')
            if item[0] not in used:
                used.append(item[0])
    missing = [m for m in MOODS if not any(l['mood'] == m for l in layouts)]
    if missing:
        fail(f'no layout for {", ".join(missing)}')
    unused = sorted(set(spec['sprites']) - set(used))
    if unused:
        print(f'skygen: not used by any layout, left out: {", ".join(unused)}')

    sprites = {name: load_sprite(name, spec['sprites'][name]) for name in used}
    if len({c_name(n) for n in used}) != len(used):
        fail('two sprite names give the same C name')

    # Layouts grouped by mood, in WeatherMood order, each group in the file's order.
    order = sorted(range(len(layouts)), key=lambda i: (list(MOODS).index(layouts[i]['mood']), i))

    out = ['// Generated by tools/skygen.py from art/weather_sprites/ - do not edit.',
           '// The Kompis weather skies (design Update 41): sprites as run-length streams (runs.h)',
           '// and the layouts that place them. Included by skies.cpp only.',
           '#pragma once', '#include <Arduino.h>', '#include "../weather.h"', '']
    total = 0
    out.append('namespace sky\n{')
    for name in used:
        (w, h), kinds = sprites[name]
        runs = encode_checked(kinds)
        total += len(runs)
        out.append(f'// "{name}", {w}x{h}')
        out.append(c_array(c_name(name), runs))
    out.append('')
    out.append('struct Sprite\n{\n    int16_t w, h;\n    const uint8_t *runs;\n};')
    out.append('const Sprite SPRITES[] = {')
    for name in used:
        (w, h), _ = sprites[name]
        out.append(f'    {{{w}, {h}, {c_name(name)}}},')
    out.append('};')
    out.append('')
    out.append('struct Item\n{\n    uint8_t sprite; // index into SPRITES\n    int16_t x, y; // top-left, screen px\n};')
    for k, i in enumerate(order):
        l = layouts[i]
        items = ', '.join(f'{{{used.index(s)}, {x}, {y}}}' for s, x, y in l['items'])
        out.append(f'// {l.get("screen", l["mood"])}')
        out.append(f'const Item ITEMS_{k}[] = {{{items}}};')
    out.append('')
    out.append('struct Layout\n{\n    WeatherMood mood;\n    uint8_t ink; // dither level, of 16\n'
               '    uint8_t count;\n    const Item *items;\n};')
    out.append('// Grouped by mood, in WeatherMood order.')
    out.append('const Layout LAYOUTS[] = {')
    for k, i in enumerate(order):
        l = layouts[i]
        out.append(f'    {{{MOODS[l["mood"]]}, {l["ink"]}, {len(l["items"])}, ITEMS_{k}}},')
    out.append('};')
    out.append('const int LAYOUT_COUNT = sizeof(LAYOUTS) / sizeof(LAYOUTS[0]);')
    out.append('} // namespace sky')
    out.append('')
    open(OUT, 'w').write('\n'.join(out))
    print(f'{os.path.relpath(OUT, ROOT)}: {len(layouts)} layouts, {len(used)} sprites, {total} bytes of runs')

    if args.preview:
        os.makedirs(args.preview, exist_ok=True)
        seen = {}
        for i in order:
            l = layouts[i]
            seen[l['mood']] = seen.get(l['mood'], 0) + 1
            suffix = '' if seen[l['mood']] == 1 else f'_{seen[l["mood"]]}'
            compose(l, sprites).save(os.path.join(args.preview, f'sky_{l["mood"]}{suffix}.png'))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Generate the firmware's character and Vifta arm sprites from the source art.

    python3 tools/spritegen.py            # writes art/sprites_gen.h and art/sprites_data.h
    python3 tools/spritegen.py --preview DIR   # also writes 600x600 previews of every built image

Inputs (the source of truth, see docs/sprites.md):
    art/sprites/characters/manifest.json   characters, expressions, heads, hands
    art/sprites/vifta_arms/anchors.json     arm sizes and pivots
    art/sprites/firmware.json               which images go into flash, and at which sizes

Every source PNG is RGBA with alpha exactly 0 or 255 and opaque pixels exactly
black or white. Each built image becomes two packed 1-bit planes, MSB = left:
a mask (1 = opaque) and an ink plane (1 = black, only meaningful where opaque),
cropped to the opaque pixels. The crop's offset in the canvas is kept, so all
expressions of a character share one origin and switching them doesn't jump.

Smaller sizes divide the 300 px canvas by 2, 3 or 4 with nearest-neighbour
sampling (every 2nd/3rd/4th pixel), which keeps the dither pattern as it is.
firmware.json's "downscale": "box" switches to a box filter with a threshold
instead (a block is opaque when half of it is, black when half of that is).

Needs Pillow.
"""
import argparse
import json
import os
import sys

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, 'art', 'sprites')
CANVAS = 300
SCALES = 4  # divisors 1..4


def load_planes(path, mirror=False):
    """(mask, ink) as lists of rows of 0/1."""
    im = Image.open(path).convert('RGBA')
    if mirror:
        im = im.transpose(Image.FLIP_LEFT_RIGHT)
    w, h = im.size
    px = im.load()
    mask, ink = [], []
    for y in range(h):
        mrow, irow = [], []
        for x in range(w):
            r, g, b, a = px[x, y]
            if a not in (0, 255) or (a == 255 and (r, g, b) not in ((0, 0, 0), (255, 255, 255))):
                sys.exit(f'{path}: pixel ({x},{y}) is {px[x, y]}; expected binary alpha and pure black/white')
            mrow.append(1 if a == 255 else 0)
            irow.append(1 if a == 255 and r == 0 else 0)
        mask.append(mrow)
        ink.append(irow)
    return mask, ink


def downscale(mask, ink, d, method='nearest'):
    if d == 1:
        return mask, ink
    h, w = len(mask) // d, len(mask[0]) // d
    if method == 'nearest':
        return ([[mask[y * d][x * d] for x in range(w)] for y in range(h)],
                [[ink[y * d][x * d] for x in range(w)] for y in range(h)])
    m2 = [[0] * w for _ in range(h)]
    i2 = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            opaque = black = 0
            for yy in range(y * d, y * d + d):
                for xx in range(x * d, x * d + d):
                    if mask[yy][xx]:
                        opaque += 1
                        black += ink[yy][xx]
            if opaque * 2 >= d * d:
                m2[y][x] = 1
                i2[y][x] = 1 if black * 2 >= opaque else 0
    return m2, i2


def crop(mask, ink):
    """(x, y, w, h, mask, ink) cropped to the opaque pixels."""
    ys = [y for y, row in enumerate(mask) if any(row)]
    if not ys:
        return 0, 0, 0, 0, [], []
    xs = [x for x in range(len(mask[0])) if any(row[x] for row in mask)]
    x0, x1, y0, y1 = xs[0], xs[-1] + 1, ys[0], ys[-1] + 1
    return (x0, y0, x1 - x0, y1 - y0, [r[x0:x1] for r in mask[y0:y1]], [r[x0:x1] for r in ink[y0:y1]])


def pack(rows):
    out = []
    for row in rows:
        for i in range(0, len(row), 8):
            chunk = row[i:i + 8] + [0] * (8 - len(row[i:i + 8]))
            out.append(sum(b << (7 - k) for k, b in enumerate(chunk)))
    return out


def c_array(name, data):
    lines = [f'static const uint8_t {name}[] PROGMEM = {{ // {len(data)} bytes']
    for i in range(0, len(data), 24):
        lines.append('    ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 24]) + ',')
    lines.append('};')
    return '\n'.join(lines)


def ident(s):
    return ''.join(c if c.isalnum() else '_' for c in s).upper()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--preview', help='write native-size previews of every built image to this folder')
    args = ap.parse_args()

    manifest = json.load(open(os.path.join(SRC, 'characters', 'manifest.json')))
    anchors = json.load(open(os.path.join(SRC, 'vifta_arms', 'anchors.json')))
    config = json.load(open(os.path.join(SRC, 'firmware.json')))

    characters, expressions, limbs = [], [], []
    by_key = {}
    for e in manifest:
        if e['character'] not in characters:
            characters.append(e['character'])
        if e['expression'] not in expressions:
            expressions.append(e['expression'])
        for l in e['limbs']:
            name = os.path.splitext(os.path.basename(l))[0]
            if name not in limbs:
                limbs.append(name)
        by_key[(e['character'], e['expression'])] = e
    mirrored = {k: v for k, v in config.get('mirrored_limbs', {}).items() if not k.startswith('_')}
    for name in mirrored:
        if name not in limbs:
            limbs.append(name)

    data_parts, table_heads, table_limbs, total = [], {}, {}, 0
    previews = []

    method = config.get('downscale', 'nearest')

    def build(label, mask, ink, d):
        nonlocal total
        m, i = downscale(mask, ink, d, method)
        x, y, w, h, m, i = crop(m, i)
        mp, ip = pack(m), pack(i)
        total += len(mp) + len(ip)
        data_parts.append(c_array(f'{label}_mask', mp))
        data_parts.append(c_array(f'{label}_ink', ip))
        data_parts.append(f'static const SpriteImage {label} = {{{x}, {y}, {w}, {h}, {label}_mask, {label}_ink}};')
        previews.append((label, x, y, w, h, m, i, d))
        return label

    for c in characters:
        for d_str, exprs in config['heads'].items():
            d = int(d_str)
            for ex in exprs:
                e = by_key.get((c, ex))
                if not e:
                    sys.exit(f'firmware.json wants {c}/{ex}, which the manifest doesn\'t have')
                mask, ink = load_planes(os.path.join(SRC, 'characters', e['head']))
                table_heads[(c, ex, d)] = build(f'head_{c}_{ex}_d{d}', mask, ink, d)
        for d_str, names in config.get('limbs', {}).items():
            d = int(d_str)
            for name in names:
                src_name, mirror = mirrored.get(name, name), name in mirrored
                path = os.path.join(SRC, 'characters', c, 'limbs', src_name + '.png')
                if not os.path.exists(path):
                    continue
                mask, ink = load_planes(path, mirror)
                table_limbs[(c, name, d)] = build(f'limb_{c}_{name}_d{d}', mask, ink, d)

    # Arms: tight sprites with their pivots.
    arm_names = [config['arms']['hour'], config['arms']['minute']] + config['arms'].get('extra', [])
    arm_rows = []
    for name in arm_names:
        a = anchors[name]
        mask, ink = load_planes(os.path.join(SRC, 'vifta_arms', name + '.png'))
        w, h = len(mask[0]), len(mask)
        if [w, h] != a['tight_size_px']:
            sys.exit(f'{name}.png is {w}x{h}, anchors.json says {a["tight_size_px"]}')
        mp, ip = pack(mask), pack(ink)
        total += len(mp) + len(ip)
        data_parts.append(c_array(f'arm_{name}_mask', mp))
        data_parts.append(c_array(f'arm_{name}_ink', ip))
        arm_rows.append(f'    {{arm_{name}_mask, arm_{name}_ink, {w}, {h}, {a["pivot_px"][0]}, {a["pivot_px"][1]}, '
                        f'{a["radius_px"]}}}, // {name}')

    # ---- sprites_gen.h: declarations for everyone.
    E = [f'EXPR_{ident(e)}' for e in expressions]
    hdr = ['// Generated by tools/spritegen.py from art/sprites/ - do not edit. See docs/sprites.md.',
           '#pragma once', '#include <stdint.h>', '',
           'enum CharacterId : uint8_t', '{']
    hdr += [f'    CHAR_{ident(c)},' for c in characters] + ['    CHARACTER_COUNT,', '};',
            'extern const char *const CHARACTER_KEYS[CHARACTER_COUNT]; // manifest names', '',
            'enum ExpressionId : uint8_t', '{']
    hdr += [f'    {e},' for e in E] + ['    EXPRESSION_COUNT,', '};', '', 'enum LimbId : uint8_t', '{']
    hdr += [f'    LIMB_{ident(l)},' for l in limbs] + ['    LIMB_COUNT,', '};', '',
            f'const int16_t SPRITE_CANVAS = {CANVAS}; // every head and hand is placed on this canvas',
            f'const int SPRITE_SCALES = {SCALES};     // canvas divisors 1..{SCALES}', '',
            '// One built image: two 1-bit planes (MSB = left, rows padded to bytes), cropped;',
            '// x, y: where the crop sits in its (scaled) canvas.',
            'struct SpriteImage', '{', '    int16_t x, y, w, h;', '    const uint8_t *mask; // 1 = opaque',
            '    const uint8_t *ink;  // 1 = black (where opaque)', '};', '',
            '// [character][expression or hand][divisor - 1]; nullptr where not built (firmware.json).',
            'extern const SpriteImage *const SPRITE_HEADS[CHARACTER_COUNT][EXPRESSION_COUNT][SPRITE_SCALES];',
            'extern const SpriteImage *const SPRITE_LIMBS[CHARACTER_COUNT][LIMB_COUNT][SPRITE_SCALES];',
            '// The hands the manifest puts on each expression (bit per LimbId), drawn after the head.',
            'extern const uint32_t EXPRESSION_LIMBS[CHARACTER_COUNT][EXPRESSION_COUNT];', '',
            '// Vifta arms: tight sprites, upright, rotated clockwise about the pivot (anchors.json).',
            'struct ArmImage', '{', '    const uint8_t *mask, *ink;', '    int16_t w, h, pivotX, pivotY, radius;',
            '};', 'enum ArmImageId : uint8_t', '{']
    hdr += [f'    ARM_IMAGE_{ident(n)},' for n in arm_names] + ['    ARM_IMAGE_COUNT,', '};',
            'extern const ArmImage ARM_IMAGES[ARM_IMAGE_COUNT];',
            f'const ArmImageId VIFTA_HOUR_ARM = ARM_IMAGE_{ident(config["arms"]["hour"])};',
            f'const ArmImageId VIFTA_MINUTE_ARM = ARM_IMAGE_{ident(config["arms"]["minute"])};', '']
    open(os.path.join(ROOT, 'art', 'sprites_gen.h'), 'w').write('\n'.join(hdr))

    # ---- sprites_data.h: the data and tables, included by sprites.cpp only.
    out = ['// Generated by tools/spritegen.py from art/sprites/ - do not edit. See docs/sprites.md.',
           '#pragma once', '#include <Arduino.h>', '#include "sprites_gen.h"', '']
    out += data_parts
    out += ['', 'const char *const CHARACTER_KEYS[CHARACTER_COUNT] = {' +
            ', '.join(f'"{c}"' for c in characters) + '};', '',
            'const SpriteImage *const SPRITE_HEADS[CHARACTER_COUNT][EXPRESSION_COUNT][SPRITE_SCALES] = {']
    for c in characters:
        out.append('    {')
        for ex in expressions:
            cells = [('&' + table_heads[(c, ex, d)]) if (c, ex, d) in table_heads else 'nullptr'
                     for d in range(1, SCALES + 1)]
            out.append(f'        {{{", ".join(cells)}}}, // {ex}')
        out.append('    },')
    out += ['};', '', 'const SpriteImage *const SPRITE_LIMBS[CHARACTER_COUNT][LIMB_COUNT][SPRITE_SCALES] = {']
    for c in characters:
        out.append('    {')
        for l in limbs:
            cells = [('&' + table_limbs[(c, l, d)]) if (c, l, d) in table_limbs else 'nullptr'
                     for d in range(1, SCALES + 1)]
            out.append(f'        {{{", ".join(cells)}}}, // {l}')
        out.append('    },')
    out += ['};', '', 'const uint32_t EXPRESSION_LIMBS[CHARACTER_COUNT][EXPRESSION_COUNT] = {']
    for c in characters:
        bits = []
        for ex in expressions:
            e = by_key.get((c, ex))
            names = [os.path.splitext(os.path.basename(l))[0] for l in (e['limbs'] if e else [])]
            bits.append(' | '.join(f'(1u << LIMB_{ident(n)})' for n in names) or '0')
        out.append('    {' + ', '.join(bits) + '},')
    out += ['};', '', 'const ArmImage ARM_IMAGES[ARM_IMAGE_COUNT] = {'] + arm_rows + ['};', '']
    open(os.path.join(ROOT, 'art', 'sprites_data.h'), 'w').write('\n'.join(out))
    print(f'{len(characters)} characters, {len(expressions)} expressions, {len(table_heads)} heads, '
          f'{len(table_limbs)} hands, {len(arm_names)} arms: {total} bytes of bitmaps')

    if args.preview:
        os.makedirs(args.preview, exist_ok=True)
        for label, x, y, w, h, m, i, d in previews:
            im = Image.new('RGB', (600, 600), (190, 210, 240))  # blue: transparency shows
            for yy in range(h):
                for xx in range(w):
                    if m[yy][xx]:
                        im.putpixel((x + xx, y + yy), (0, 0, 0) if i[yy][xx] else (255, 255, 255))
            im.save(os.path.join(args.preview, label + '.png'))


if __name__ == '__main__':
    main()

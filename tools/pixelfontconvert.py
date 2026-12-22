#!/usr/bin/env python3
"""Convert a pixel font (a TTF drawn on a pixel grid, e.g. from BitFontMaker2)
into the clock's font formats at a whole-number scale, so every font pixel
becomes an exact N x N block: no blurry or uneven edges.

    pixelfontconvert.py FONT.ttf gfx SCALE NAME > fonts/pixel/NAME.h
    pixelfontconvert.py FONT.ttf big SCALE NAME FIRST LAST > fonts/pixel/NAME.h

"gfx" writes an Adafruit GFX font (Latin-1, 0x20-0xFF, bit-packed glyphs) for
display.setFont(); "big" writes a BigFont (bigfont.h, rows padded to bytes) for
the large digits. The font is rendered once at its native size (--em pixels per
em, 16 for BitFontMaker2) with FreeType's monochrome renderer, then scaled.

Needs freetype-py (pip install freetype-py).
"""
import argparse
import sys

import freetype


def render(path, em):
    face = freetype.Face(path)
    face.set_pixel_sizes(0, em)
    glyphs = {}
    for code in range(0x20, 0x100):
        if face.get_char_index(code) == 0 and code != 0x20:
            continue
        face.load_char(chr(code), freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_MONO)
        g = face.glyph
        bm = g.bitmap
        rows = []
        for y in range(bm.rows):
            row = []
            for x in range(bm.width):
                byte = bm.buffer[y * bm.pitch + x // 8]
                row.append((byte >> (7 - x % 8)) & 1)
            rows.append(row)
        glyphs[code] = dict(rows=rows, w=bm.width, h=bm.rows, left=g.bitmap_left, top=g.bitmap_top,
                            advance=g.advance.x >> 6)
    return glyphs


def lift_rings(glyphs):
    """Born2bSporty's a-ring sits right on its letter, so the two run together and
    "\u00e5" reads as "\u00e2": an empty row between them."""
    for code in (0xC5, 0xE5):
        g = glyphs.get(code)
        if g and len(g['rows']) > 3:
            g['rows'].insert(3, [0] * g['w'])
            g['h'] += 1
            g['top'] += 1
    return glyphs


def blocky(rows, n):
    out = []
    for row in rows:
        wide = [bit for bit in row for _ in range(n)]
        out.extend([list(wide) for _ in range(n)])
    return out


def scale2x(rows):
    """EPX / Scale2x: doubles the size and smooths diagonal steps, still 1-bit."""
    h, w = len(rows), len(rows[0]) if rows else 0
    px = lambda x, y: rows[y][x] if 0 <= x < w and 0 <= y < h else 0
    out = [[0] * (2 * w) for _ in range(2 * h)]
    for y in range(h):
        for x in range(w):
            p, a, b, c, d = px(x, y), px(x, y - 1), px(x + 1, y), px(x - 1, y), px(x, y + 1)
            e0 = a if c == a and c != d and a != b else p
            e1 = b if a == b and a != c and b != d else p
            e2 = c if d == c and d != b and c != a else p
            e3 = d if b == d and b != a and d != c else p
            out[2 * y][2 * x], out[2 * y][2 * x + 1], out[2 * y + 1][2 * x], out[2 * y + 1][2 * x + 1] = e0, e1, e2, e3
    return out


def scale3x(rows):
    """AdvMAME3x / Scale3x: triples the size and smooths diagonal steps."""
    h, w = len(rows), len(rows[0]) if rows else 0
    px = lambda x, y: rows[y][x] if 0 <= x < w and 0 <= y < h else 0
    out = [[0] * (3 * w) for _ in range(3 * h)]
    for y in range(h):
        for x in range(w):
            A, B, C = px(x - 1, y - 1), px(x, y - 1), px(x + 1, y - 1)
            D, E, F = px(x - 1, y), px(x, y), px(x + 1, y)
            G, H, I = px(x - 1, y + 1), px(x, y + 1), px(x + 1, y + 1)
            if B != H and D != F:
                e = [D if D == B else E,
                     B if (D == B and E != C) or (B == F and E != A) else E,
                     F if B == F else E,
                     D if (D == B and E != G) or (D == H and E != A) else E,
                     E,
                     F if (B == F and E != I) or (H == F and E != C) else E,
                     D if D == H else E,
                     H if (D == H and E != I) or (H == F and E != G) else E,
                     F if H == F else E]
            else:
                e = [E] * 9
            for k in range(9):
                out[3 * y + k // 3][3 * x + k % 3] = e[k]
    return out


def factors(n):
    """n as 2s and 3s (for the smoothing filters) and what's left over."""
    steps = []
    while n % 2 == 0:
        steps.append(2)
        n //= 2
    while n % 3 == 0:
        steps.append(3)
        n //= 3
    return steps, n


SMOOTH = False


def scaled(g, n):
    """The glyph at n x, as rows of bits; returns (rows, left, top) with the
    offsets in scaled pixels. Smoothing pads the glyph by a pixel so its edges
    are filtered too, then crops back to the ink."""
    if not SMOOTH or not g['rows']:
        return blocky(g['rows'], n), g['left'] * n, g['top'] * n
    w = g['w']
    rows = [[0] * (w + 2)] + [[0] + list(r) + [0] for r in g['rows']] + [[0] * (w + 2)]
    steps, rest = factors(n)
    for k in steps:
        rows = scale2x(rows) if k == 2 else scale3x(rows)
    rows = blocky(rows, rest)
    left, top = (g['left'] - 1) * n, (g['top'] + 1) * n
    # Crop to the ink.
    while rows and not any(rows[0]):
        rows.pop(0)
        top -= 1
    while rows and not any(rows[-1]):
        rows.pop()
    if not rows:
        return [], left, top
    while not any(r[0] for r in rows):
        rows = [r[1:] for r in rows]
        left += 1
    while not any(r[-1] for r in rows):
        rows = [r[:-1] for r in rows]
    return rows, left, top


def write_gfx(glyphs, n, name, em, source):
    out = [f'// {name}: {source} at {n}x ({em * n} px per em), generated by tools/pixelfontconvert.py.',
           '// Adafruit GFX font, Latin-1. ' + ('Upscaled with Scale2x/Scale3x.' if SMOOTH else 'Each font pixel is an exact {0}x{0} block.'.format(n)),
           '#pragma once', '', f'const uint8_t {name}Bitmaps[] PROGMEM = {{']
    data, table = [], []
    for code in range(0x20, 0x100):
        g = glyphs.get(code) or glyphs[0x3F]  # missing: '?'
        offset = len(data)
        rows, left, top = scaled(g, n)
        bits = [b for row in rows for b in row]
        for i in range(0, len(bits), 8):
            chunk = bits[i:i + 8] + [0] * (8 - len(bits[i:i + 8]))
            data.append(sum(b << (7 - k) for k, b in enumerate(chunk)))
        w = len(rows[0]) if rows else 0
        table.append((offset, w, len(rows), g['advance'] * n, left, 1 - top, code))
    for i in range(0, len(data), 12):
        out.append('  ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 12]) + ',')
    out += ['};', '', f'const GFXglyph {name}Glyphs[] PROGMEM = {{']
    for off, w, h, adv, xo, yo, code in table:
        out.append(f'  {{ {off:6d}, {w:3d}, {h:3d}, {adv:3d}, {xo:4d}, {yo:4d} }}, // 0x{code:02X}')
    out += ['};', '', f'const GFXfont {name} PROGMEM = {{', f'  (uint8_t  *){name}Bitmaps,',
            f'  (GFXglyph *){name}Glyphs,', f'  0x20, 0xFF, {em * n} }};', f'// {len(data)} bytes of bitmaps']
    return '\n'.join(out) + '\n'


def write_big(glyphs, n, name, first, last, em, source):
    out = [f'// {name}: {source} at {n}x ({first}..{last}), generated by tools/pixelfontconvert.py. See bigfont.h.',
           '// Rows are padded to whole bytes, MSB = leftmost pixel, bit 1 = ink.', '#pragma once',
           '#include "../../bigfont.h"', '', f'const uint8_t {name}_Bitmaps[] PROGMEM = {{']
    data, table = [], []
    for code in range(first, last + 1):
        g = glyphs.get(code) or glyphs[0x3F]
        offset = len(data)
        rows, left, top = scaled(g, n)
        for row in rows:
            for i in range(0, len(row), 8):
                chunk = row[i:i + 8] + [0] * (8 - len(row[i:i + 8]))
                data.append(sum(b << (7 - k) for k, b in enumerate(chunk)))
        w = len(rows[0]) if rows else 0
        table.append((offset, w, len(rows), g['advance'] * n, left, 1 - top, code))
    for i in range(0, len(data), 16):
        out.append('  ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 16]) + ',')
    out += ['};', '', f'const BigGlyph {name}_Glyphs[] PROGMEM = {{']
    for off, w, h, adv, xo, yo, code in table:
        out.append(f'  {{{off}, {w}, {h}, {adv}, {xo}, {yo}}}, // 0x{code:02X}')
    out += ['};', '', f'const BigFont {name} = {{{name}_Bitmaps, {name}_Glyphs, {first}, {last}, {em * n}}};',
            f'// {len(data)} bytes of bitmaps']
    return '\n'.join(out) + '\n'


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('font')
    p.add_argument('kind', choices=['gfx', 'big'])
    p.add_argument('scale', type=int)
    p.add_argument('name')
    p.add_argument('first', type=int, nargs='?', default=0x20)
    p.add_argument('last', type=int, nargs='?', default=0xFF)
    p.add_argument('--em', type=int, default=16, help='the font grid: pixels per em (16 for BitFontMaker2)')
    p.add_argument('--source', default='pixel font')
    p.add_argument('--smooth', action='store_true',
                   help='upscale with Scale2x/Scale3x (smooth diagonals) instead of plain blocks; '
                        'the scale should be made of 2s and 3s')
    a = p.parse_args()
    global SMOOTH
    SMOOTH = a.smooth
    glyphs = lift_rings(render(a.font, a.em))
    if a.kind == 'gfx':
        sys.stdout.write(write_gfx(glyphs, a.scale, a.name, a.em, a.source))
    else:
        sys.stdout.write(write_big(glyphs, a.scale, a.name, a.first, a.last, a.em, a.source))


if __name__ == '__main__':
    main()

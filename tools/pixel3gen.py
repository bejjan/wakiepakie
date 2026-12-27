#!/usr/bin/env python3
"""Pack the pixel redesign's fonts, icons and clock digits (design Update 52) into src/art/pixel3_gen.h.

    python3 tools/pixel3gen.py

Inputs, all on the design's grid of 200 x 200 cells (a cell is 3 x 3 px on the panel):
    art/pixel_v3/fonts/*.json     Jersey 10, Jersey 15 and Tiny5 (SIL Open Font License 1.1, Google
                                  Fonts) as rows of cells, taken from the fonts by the design's tools;
                                  wakie7, the names on the app page, is the design's own (Update 87)
    art/pixel_v3/icons.json       the icons, 16 x 16, one colour
    art/pixel_v3/numerals/*.png   the clock's own digits, in the palette's grays with alpha
    art/pixel_v3/numerals.json    how wide each digit counts when they're set in a row
    art/pixel_v3/heads/*.png      the clock face's heads, 104 x 104, drawn from cell x 48
    art/pixel_v3/special/*.png    the small heads and the hats for special days (Updates 54 and 55)
    art/pixel_v3/cards/*.png      the heads on the settings cards (Update 59), and the same for black
                                  cards; cards.json: where the head itself is in each, or its place
    art/pixel_v3/setup/*.png      first-time setup's characters and bubbles, the theremin's notes and
                                  waves; setup.json: each one's place on the screen
    art/pixel_v3/show/*.png       the wake-up show (Update 86) and "JAG KOMMER!"; show.json: where
                                  each one goes on (the first of) its screens
    art/pixel_v3/shaking/*.png    shaking the alarm off (Update 115); layout.json has their places
    art/pixel_v3/gift/*.png       the two of them on the page it shows as a present (Update 99); gift.json:
                                  each one's place
    art/pixel_v3/title/*.png      its name above them, in grays with alpha
    art/pixel_v3/games/*.png      the games (Update 87): the heads and hats to dress up, the cards' faces
                                  and suits, the heads for a win
    art/pixel_v3/dress_up/        "Klä på" (Update 93): worn/, the body and each garment on it, and
                                  wardrobe/, the small pictures; layout.json has their places
    art/pixel_v3/fraga/*.png      "Fråga pappa" (Update 94); answers.json has their places
    art/pixel_v3/matte/*.png      "Matte" (Update 95), drawn by their middle in maths_pages.cpp
    art/pixel_v3/memory/*.png     Memory against one of them (Update 110); layout.json has the places,
                                  which are in memory_pages.cpp
    art/pixel_v3/quiz/*.png       "Pappa frågar" (Update 117), the places are in quiz_pages.cpp; questions.json is for
                                  quizgen.py
    art/pixel_v3/shelf/*.png      the app page (Update 89): the things on the shelf and the window in every
                                  weather (sunny_night: a clear night), in grays with alpha
    art/pixel_v3/wear/*.png       the clothes on the weather screen (Update 75), in grays with alpha

A row of a glyph or an icon is a uint16_t, its leftmost cell in the top bit. The digits, the
clothes and the shelf's things are two cells a byte (gray 0-7, or 8 for transparent), the digits without their empty edges.
The other pictures are black and white, as runs (imageruns.py). Anything that doesn't fit those
formats stops the script.
"""
import glob
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from imageruns import encode_checked  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
SRC = os.path.join(ROOT, 'art', 'pixel_v3')
OUT = os.path.join(ROOT, 'src', 'art', 'pixel3_gen.h')
PALETTE = [0, 36, 73, 109, 146, 182, 219, 255]
TRANSPARENT = 8
# '−' and 'º' are the short minus and the small ring, for -10° and colder.
NUMERAL_FILES = {'-': 'minus', '°': 'degree', ':': 'colon', '−': 'minus_short', 'º': 'degree_small'}


def fail(msg):
    raise SystemExit(f'pixel3gen: {msg}')


def load(name):
    return json.load(open(os.path.join(SRC, name), encoding='utf-8'))


def bits(row, what):
    if len(row) > 16:
        fail(f'{what}: {len(row)} cells wide')
    return sum(1 << (15 - i) for i, c in enumerate(row) if c == '#')


def c_list(values, fmt, per_line):
    v = [fmt.format(x) for x in values]
    return ',\n    '.join(', '.join(v[i:i + per_line]) for i in range(0, len(v), per_line))


def font(name, out):
    f = load(f'fonts/{name}.json')
    rows, glyphs = [], []
    for ch, g in sorted(f['glyphs'].items(), key=lambda kv: ord(kv[0])):
        if ord(ch) > 0xFFFF:
            fail(f'{name}: {ch!r}')
        inked = [r for r in g['rows'] if '#' in r]
        if not inked:
            fail(f'{name}: {ch!r} is empty')
        left = min(r.index('#') for r in inked)
        right = max(r.rindex('#') for r in inked) + 1
        glyphs.append(f'    {{0x{ord(ch):04X}, {len(rows)}, {g["x"]}, {g["y"]}, {len(g["rows"])}, {g["adv"]}, {left}, {right}}},')
        rows += [bits(r, f'{name} {ch!r}') for r in g['rows']]
    ident = name.upper()
    out.append(f'const uint16_t ROWS_{ident}[] = {{\n    {c_list(rows, "0x{:04X}", 14)}}};')
    out.append(f'const Glyph GLYPHS_{ident}[] = {{')
    out += glyphs
    out.append('};')
    out.append(f'const FontData FONT_{ident} = {{GLYPHS_{ident}, ROWS_{ident}, {len(glyphs)}, {f["cap"]}, {f["space"]}}};\n')
    return 2 * len(rows) + 10 * len(glyphs)


def icons(out):
    data = load('icons.json')
    body = []
    for name, rows in data.items():
        if len(rows) != 16 or any(len(r) != 16 for r in rows):
            fail(f'icon {name}: not 16 x 16')
        xs = [x for r in rows for x, c in enumerate(r) if c == '#']
        ys = [y for y, r in enumerate(rows) if '#' in r]
        body.append(f'    {{{min(xs)}, {min(ys)}, {max(xs) + 1}, {max(ys) + 1}, {{{", ".join(f"0x{bits(r, name):04X}" for r in rows)}}}}}, // {name}')
    out.append('const IconData ICONS[] = {')
    out += body
    out.append('};\n')
    return list(data), 36 * len(data)


def pack(im, what):
    """In grays: a byte a run, gray << 4 | length - 1."""
    cells = []
    for v, a in im.getdata():
        if a not in (0, 255) or (a and v not in PALETTE):
            fail(f'{what}: gray {v} alpha {a}')
        cells.append(PALETTE.index(v) if a else TRANSPARENT)
    runs = []
    for c in cells:
        if runs and runs[-1] >> 4 == c and runs[-1] & 15 < 15:
            runs[-1] += 1
        else:
            runs.append(c << 4)
    return runs


def pack_bw(im, what):
    """Black, white or nothing, as runs."""
    kinds = []
    for v, a in im.getdata():
        if a not in (0, 255) or (a and v not in (0, 255)):
            fail(f'{what}: gray {v} alpha {a}')
        kinds.append((1 if v else 2) if a else 0)
    return encode_checked(kinds)


def head_place(im):
    """The clock face's heads: cut to what's drawn, and its cell there, the chin on the plates."""
    alpha = im.getchannel('A')
    x0, y0, x1, y1 = alpha.getbbox()
    # the lowest row of the head itself (not its white edge, 1 cell more) around the middle
    ink = [y for y in range(1, im.height - 1) if any(
        all(alpha.getpixel((x + dx, y + dy)) for dx, dy in ((0, 0), (0, 1), (0, -1), (1, 0), (-1, 0)))
        for x in range(42, 62))]
    return (x0, y0, x1, y1), 48 + x0, 151 - (max(ink) - 2 + 1) - 2 + y0


def sprites(out):
    names, table, total = [], [], 0
    placed = {'cards': load('cards/cards.json'), 'setup': load('setup/setup.json'), 'show': load('show/show.json'),
              'gift': load('gift/gift.json')}
    dress, ask = load('dress_up/layout.json'), load('fraga/answers.json')['layers']
    shaking = load('shaking/layout.json')['place']
    for path in [p for d in ('special', 'heads', 'cards', 'setup', 'show', 'shaking', 'gift', 'games', 'dress_up/worn', 'dress_up/wardrobe', 'fraga', 'matte', 'rita', 'memory', 'quiz') for p in sorted(glob.glob(os.path.join(SRC, d, '*.png')))]:
        name = os.path.basename(path)[:-4].upper()
        im = Image.open(path).convert('LA')
        x = y = 0
        folder = os.path.basename(os.path.dirname(path))
        if folder in placed:
            x, y = placed[folder][os.path.basename(path)[:-4]]
            name = {'cards': 'CARD_', 'setup': 'SETUP_', 'show': 'SHOW_', 'gift': 'GIFT_'}[folder] + name
        if folder == 'shaking':
            x, y = shaking[os.path.basename(path)[:-4]][:2]
            name = 'SHAKE_' + name
        if folder == 'games':
            name = 'GAME_' + name
        if folder == 'matte': # (levels.json is there for its numbers, which are in maths.cpp)
            name = 'MATHS_' + name
        if folder == 'rita': # (layout.json has the places, which are in rita_pages.cpp)
            name = 'RITA_' + name
        if folder == 'memory': # (the same)
            name = 'MEMORY_' + name
        if folder == 'quiz':
            name = 'QUIZ_' + name
        if folder == 'fraga':
            place = ask[os.path.basename(path)[:-4]]
            x, y = place['x'], place['y']
            name = 'ASK_' + name
        if folder in ('worn', 'wardrobe'):
            place = dress[folder][os.path.basename(path)[:-4]]
            x, y = place['x'], place['y']
            if folder == 'worn':
                x, y = x + dress['middle_column'], y + dress['neck_row']
            name = f'{folder.upper()}_{name}'
        if folder == 'heads':
            name = 'BIG_' + name
            box, x, y = head_place(im)
            im = im.crop(box)
        data = pack_bw(im, name)
        out.append(f'const uint8_t SPRITE_{name}[] = {{\n    {c_list(data, "0x{:02X}", 24)}}};')
        table.append(f'    {{{im.width}, {im.height}, {x}, {y}, SPRITE_{name}}},')
        names.append(name)
        total += len(data)
    out.append('const Sprite SPRITES[] = {')
    out += table
    out.append('};\n')
    return names, total


def grays(folder, kind, struct, table_name, out):
    names, table, total = [], [], 0
    for path in sorted(glob.glob(os.path.join(SRC, folder, '*.png'))):
        name = os.path.basename(path)[:-4].upper()
        im = Image.open(path).convert('LA')
        data = pack(im, name)
        out.append(f'const uint8_t {kind}_{name}[] = {{\n    {c_list(data, "0x{:02X}", 24)}}};')
        table.append(f'    {{{im.width}, {im.height}, {kind}_{name}}},')
        names.append(name)
        total += len(data)
    out.append(f'const {struct} {table_name}[] = {{')
    out += table
    out.append('};\n')
    return names, total


def numerals(out):
    meta = load('numerals.json')
    total, table = 0, []
    for ch, width in sorted(meta['width'].items(), key=lambda kv: ord(kv[0])):
        name = NUMERAL_FILES.get(ch, ch)
        im = Image.open(os.path.join(SRC, 'numerals', f'{name}.png')).convert('LA')
        box = im.getchannel('A').getbbox()
        cut = im.crop(box)
        data = pack(cut, f'numeral {ch!r}')
        out.append(f'const uint8_t NUMERAL_{name.upper()}[] = {{\n    {c_list(data, "0x{:02X}", 24)}}};')
        # The figure itself, without outline and extrusion: the light grays (SOLID in pixel.cpp).
        solid = [x for y in range(cut.height) for x in range(cut.width)
                 if cut.getpixel((x, y))[1] and PALETTE.index(cut.getpixel((x, y))[0]) >= 4]
        table.append(f'    {{0x{ord(ch):04X}, {width}, {box[0]}, {box[1]}, {cut.width}, {cut.height}, '
                     f'{min(solid)}, {max(solid) + 1}, NUMERAL_{name.upper()}}},')
        total += len(data)
    out.append('const Numeral NUMERALS[] = {')
    out += table
    out.append('};')
    out.append(f'const int NUMERAL_MARGIN = {meta["sprite_margin"]};')
    return total


def main():
    missing = {'0', '9'} - {os.path.basename(p)[:-4] for p in glob.glob(os.path.join(SRC, 'numerals', '*.png'))}
    if missing:
        fail(f'no numerals in {SRC}')
    body = []
    size = sum(font(n, body) for n in ('jersey10', 'jersey15', 'tiny5', 'wakie7'))
    names, n = icons(body)
    icon_names = [x.replace(' ', '_') for x in names]
    sprite_names, m = sprites(body)
    wear_names, k = grays('wear', 'WEAR', 'GrayPicture', 'GARMENTS', body)
    thing_names, t = grays('shelf', 'THING', 'GrayPicture', 'THINGS', body)
    title_names, u = grays('title', 'TITLE', 'GrayPicture', 'TITLES', body)
    size += n + m + k + t + u + numerals(body)
    names_h = ['// Generated by tools/pixel3gen.py from art/pixel_v3/ - do not edit.',
               '#pragma once', '', '#include <stdint.h>', '',
               'enum PxIcon : uint8_t', '{'] + [f'    IC_{x.upper()},' for x in icon_names] + ['    IC_COUNT', '};', '',
               'enum PxSprite : uint16_t', '{'] + [f'    SP_{x},' for x in sprite_names] + ['};', '',
               'enum PxWear : uint8_t // clothes', '{'] + [f'    WEAR_{x},' for x in wear_names] + ['    WEAR_COUNT', '};', '',
               'enum PxThing : uint8_t // on the app page', '{'] + [f'    THING_{x},' for x in thing_names] + ['};', '',
               'enum PxName : uint8_t // the clock\'s own name', '{'] + [f'    TITLE_{x},' for x in title_names] + ['};', '']
    head = ['// Generated by tools/pixel3gen.py from art/pixel_v3/ - do not edit. The pixel redesign\'s fonts',
            '// (Jersey 10, Jersey 15, Tiny5: SIL Open Font License 1.1), icons and clock digits (design',
            '// Update 52), in cells of 3 x 3 px. Included by pixel.cpp only.',
            '#pragma once', '', '#include <stdint.h>', '', 'namespace pixel3', '{',
            '// A glyph\'s rows start at (x, y) from the pen on the baseline; [left, right) of a row has ink.',
            'struct Glyph\n{\n    uint16_t code; // Unicode\n    uint16_t row;  // its first in the font\'s rows\n    int8_t x, y;\n    uint8_t h, adv, left, right;\n};',
            'struct FontData\n{\n    const Glyph *glyphs; // by code\n    const uint16_t *rows;\n    uint8_t count, cap, space; // capital height, width of a space\n};',
            '// [x0, x1) x [y0, y1): the ink in the 16 x 16.',
            'struct IconData\n{\n    uint8_t x0, y0, x1, y1;\n    uint16_t rows[16];\n};',
            '// Black, white or nothing, as runs (runs.h). x, y: where it goes on its screen;\n// for a head on a card, its first column and the one after its last, motion lines not counted.\nstruct Sprite\n{\n    uint8_t w, h, x, y;\n    const uint8_t *runs;\n};',
            '// In grays, like the digits: runs of a byte each, gray << 4 | length - 1 (8: nothing there).\nstruct GrayPicture\n{\n    uint8_t w, h;\n    const uint8_t *runs;\n};',
            '// width: how far to the next digit (plus a gap); (x, y): the art\'s place in the sprite;\n// [left, right): the columns of it that the figure itself has.',
            'struct Numeral\n{\n    uint16_t code;\n    uint8_t width, x, y, w, h, left, right;\n    const uint8_t *runs;\n};', '']
    open(OUT, 'w', encoding='utf-8').write('\n'.join(head + body + ['} // namespace pixel3', '']))
    open(os.path.join(ROOT, 'src', 'art', 'pixel3_icons.h'), 'w').write('\n'.join(names_h))
    print(f'{os.path.relpath(OUT, ROOT)}: 4 fonts, {len(names)} icons, {len(sprite_names)} sprites, {len(wear_names)} clothes, {len(thing_names)} things, {len(load("numerals.json")["width"])} numerals ({size} bytes)')


if __name__ == '__main__':
    main()

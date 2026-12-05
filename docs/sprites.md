# Character sprites and the Vifta arms

The character art (Johan and Moa, 18 expressions each, with hands) and the Vifta
clock's arms come from source PNGs in `art/sprites/`. A generator turns them into
firmware data, and the firmware draws them by *role*: every place in the UI that
shows the character names an expression and a size, and is drawn for whoever was
picked under Inställningar → Vem väcker?

## Files

| Path | What it is |
|---|---|
| `art/sprites/characters/manifest.json` | **Source of truth.** One entry per character and expression: its head PNG, the hands drawn with it, the reference composite. |
| `art/sprites/characters/<name>/heads/*.png` | 300×300 heads, RGBA with alpha 0/255, opaque pixels pure black or white. |
| `art/sprites/characters/<name>/limbs/*.png` | Hands on the same 300×300 canvas, already in place for their expression. |
| `art/sprites/characters/<name>/limbs_tight/`, `original_poses/` | Cropped hands and the original composites: reference, not built. |
| `art/sprites/vifta_arms/*.png`, `anchors.json` | The arm sprites (tight and 401×401 centred) with their pivots and radii. |
| `art/sprites/firmware.json` | What goes into flash: which heads and hands at which size, mirrored hands, which arms are the hour and minute hand. |
| `tools/spritegen.py` | The generator (Python 3 + Pillow). |
| `tools/imageruns.py` | The run-length image format, shared with `tools/packimages.py` (icons, battery, QR codes, Vifta preview → `art/images_packed.h`). |
| `art/weather_sprites/layouts.json`, `sprites/*.png` | The Kompis weather skies (design Update 41): the weather sprites and the layouts that place them, per mood. `preview/` holds the design's renders. |
| `tools/skygen.py` | Builds `art/weather_skies_gen.h` from those (only the sprites a layout uses); stops on an unknown mood or sprite. `--preview DIR` renders every layout. |
| `art/sprites_gen.h`, `art/sprites_data.h` | **Generated**, don't edit: enums, tables and image data. |
| `runs.h` / `runs.cpp` | Drawing (and unpacking) run-length images. |
| `sprites.h` / `sprites.cpp` | Drawing: `drawCharacter`, `drawHand`, `drawSpriteImage`. |
| `faces.cpp` | The roles: which expression, size and hands each UI place uses. |

Rebuild the generated files after any change under `art/sprites/`:

```bash
python3 tools/spritegen.py
```

`--preview DIR` also writes every built image at native size on a blue
background, so transparency shows.

## How an image is stored

Each pixel is transparent, white or black, and each image is stored as runs of
equal pixels, row after row (runs continue across row ends). A run takes one
byte: which of the other two kinds it is, and its length (up to 120; longer runs
take two or three bytes). `tools/imageruns.py` has the details. That's about a
quarter of the size of two 1-bit planes, and drawing needs no unpacking: each
run becomes one rectangle. Only the Vifta arms, which are rotated pixel by pixel,
are unpacked into RAM (once, about 1.2 KB each).

Transparent pixels leave the frame alone. White pixels inside a face or hand are
opaque, so a head covers the arms passing behind it. Images are cropped to their
opaque pixels, but the crop's offset in the canvas is kept, so every expression of
a character shares one origin and switching expressions doesn't jump.

Smaller sizes divide the 300 px canvas by 2, 3 or 4 with nearest-neighbour
sampling (every 2nd, 3rd or 4th pixel), as the brief and the Figma compositions
do. That keeps the dither pattern exactly as drawn, with no anti-aliasing.
`"downscale": "box"` in `firmware.json` switches to a box filter with a
threshold instead.

Each role is placed one of three ways (`Fit` in `faces.cpp`):
- the whole canvas centred in its box, for the full-screen faces;
- the visible head bottom-centred in its box, for avatars and volume faces;
- the visible head centred in its box.

On dark screens (night, "För tidigt!", the I3 strobe), roles are drawn inverted:
black and white swap, and transparency stays.

## Adding an expression

1. Add the PNG(s) under `characters/<name>/heads/` (and `limbs/` for hands), and a
   manifest entry for every character.
2. If the firmware should use it, add it to `firmware.json` at the sizes needed.
3. Run the generator, then use `EXPR_<NAME>` in a role in `faces.cpp`.

## Adding a character

1. Add `characters/<name>/` with the same expression set, and its manifest
   entries. Expressions are matched by name, so they can be added in any order.
2. Run the generator. `CHAR_<NAME>` appears and the picker shows the new
   character. A character beyond the second needs a third card on G2e, and a name
   string in `characterName()` (until then the manifest key is shown).

No drawing code changes: every role draws "the chosen character's" expression.

## Adding an arm set

Add the tight PNGs and their `anchors.json` entries (`tight_size_px`, `pivot_px`,
`radius_px`; zero angle = 12 o'clock, positive = clockwise), then point
`firmware.json`'s `arms.hour` / `arms.minute` at them, or list them under `extra`
to build them without using them. `VIFTA_HOUR_ARM` / `VIFTA_MINUTE_ARM` follow.

The Vifta face draws the dial, the hour arm, the minute arm, then the head, so
the head hides the arms' roots. Arms are rotated about their pivot with inverse
mapping and nearest-neighbour sampling, so the rotated sprite has no holes. The
dial centre is (300, 316), and the dial keeps its size with the padding.

## Roles: what replaced the old artwork

| Where | Expression | Notes |
|---|---|---|
| I1 Psst, I4 Ge mig fem | wave + hand | Missing asset: a "shh, finger on lips" pose. |
| I2 God morrrgon | laugh | |
| I3 Vaaakna (strobe) | shocked | drawn inverted |
| I5 Snooze | sleeping | |
| I6 Du är uppe, O7 Nu kör vi | pumped + both fists | |
| I7 För tidigt (show), E4 | tired | E4 inverted |
| Kompis face (the default) | happy; laugh when tickled, tired at dusk, refreshed at dawn, 1:1 | drawn directly in `drawKompis()`, not a role |
| Kompis weather moods (sun / clouds / rain / snow) | cool / neutral / suspicious / excited, 1:1 | daytime only, on the weather skies |
| G2d Kompis preview | neutral, ¼ | |
| E2 PÅ/AV knob | neutral / sleeping, ¼ | |
| E2c Jag kommer | cool | |
| E3 night | sleeping | inverted |
| Vifta hub on / off | neutral / sleeping, ½ | centred at (300, 312) |
| G2a volume 1–5 | tired ¼, neutral ⅓, happy ⅓, laugh ½, shocked ½ | |
| G2c / O6 Lugn, Busig, VILD! | happy, laugh, shocked, ½ | |
| T2 language cards | happy / excited, ½ | |
| O1 languages | wave + hand + the same hand mirrored | Missing asset: both hands up; the mirror stands in. |
| O2 Wi-Fi question | thinking | |
| G2e picker | neutral, 1:1 | |

Built but unused for now: surprised, angry, determined, idea and waking_up are
in the source and manifest, but not in `firmware.json`, so they aren't built.

The G2d picker's Vifta preview is a separate mask + ink bitmap from the design
(`art/vifta_preview_v2.h`, the new arms at 10:10).

## Flash

The built set is about 111 KB of runs, against 448 KB as two planes
(`spritegen.py` prints both). With the icons, battery, QR codes and Vifta
preview packed the same way (23.5 KB → 12.6 KB) and the weather sprites (3.1 KB), the firmware is about 1.54 MB
of the 1.97 MB update slot. The fonts are plain GFX / big-font bitmaps.

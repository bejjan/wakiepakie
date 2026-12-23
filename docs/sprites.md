# Character pictures

The characters (Johan and Moa) are pixel pictures: heads, hands and fists in cells of
3 × 3 px, black and white with see-through surroundings. `tools/pixel3gen.py` packs them
into the firmware, and every screen draws whoever was picked under Inställningar → Vem
väcker?

## Files

| Path | What it is |
|---|---|
| `art/pixel_v3/heads/`, `cards/`, `special/`, `setup/`, `show/`, `games/` | The pictures that are built, as PNGs with one pixel per cell. |
| `art/pixel_v3/*/*.json` | Where the pictures in that folder go on the 200 × 200 cell screen, where that is fixed. |
| `tools/pixel3gen.py` | The generator (Python 3 + Pillow): pictures, fonts, icons and digits. |
| `tools/imageruns.py` | The run-length format. |
| `art/pixel3_gen.h`, `art/pixel3_icons.h` | **Generated**, don't edit. |
| `pixel.cpp` | Drawing: `pxSprite()`, and `pxSpriteInPlace()` at the picture's own place. `runs.h` reads the runs. |
| `show_pages.cpp` | The wake-up show, "JAG KOMMER!" and "För tidigt!". |
| `game_pages.cpp` | The page of apps and the games. The dressed figure, the cards and the blocks are put together from parts. |
| `characters.h` | The characters and the expressions of the clock face. |

Rebuild after any change under `art/pixel_v3/`:

```bash
python3 tools/pixel3gen.py
```

## Kept, not built

`art/sprites/` has the drawings the pixel pictures were made from: 300 × 300 px, 18
expressions each, with hands (`characters/manifest.json` lists them). `art/icons.h`,
`art/battery.h`, `art/vifta_preview_v2.h`, `art/sprites/vifta_arms/` and
`art/weather_sprites/` belonged to screens that have been replaced.

## How a picture is stored

Each cell is see-through, white or black, and each picture is stored as runs of equal
cells, row after row (runs continue across row ends). A run takes one byte: which of the
other two kinds it is, and its length (up to 120; longer runs take two or three bytes).
See-through cells leave the screen alone; white ones cover what's behind them.

On the black I3 screen the head is drawn with black and white swapped.

## The wake-up show

| Where | Picture |
|---|---|
| I1 Psst, I4 Ge mig 3 high fives | wave + hand; behind the hand a dashed ring, or a star just after a hit |
| I2 God morrrgon | laugh |
| I3 Vaaakna (strobe) | shocked, swapped |
| I5 Snooze | sleeping |
| I6 Du är uppe, and setup's last page | done + two fists (`setup/`) |
| E4 För tidigt | tired (`heads/`) |
| E2c Jag kommer | cool |

## Adding a character

1. Add its pictures next to the others', under the same names with its own ending.
2. Add it to `CharacterId` in `characters.h`, and its name to `characterName()`.
3. The pages choose with `character ? SP_..._MOA : SP_..._DAD`: a third one needs a choice
   there, and a third card on "Vem väcker?".

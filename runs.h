// Run-length images: the character sprites, the Vifta arms, the icons, the
// battery, the QR codes and the Vifta preview are stored this way (about a
// quarter of their size as bitmaps). The format is described in
// tools/imageruns.py, which writes it (through spritegen.py and packimages.py).
//
// Pixels are transparent, white or black. Drawing goes straight from the
// stream: each run becomes one rectangle, so there's nothing to unpack first.
#pragma once

#include <stdint.h>

// Draws a w x h image with its top-left at (x, y), each pixel zoom x zoom, in
// final screen coordinates. white / black: the colour for those pixels, or -1
// to leave them alone (an icon's background is transparent anyway).
void drawRuns(const uint8_t *runs, int16_t w, int16_t h, int16_t x, int16_t y, uint8_t zoom, int white, int black);

// Unpacks into two 1-bit planes (rows padded to bytes, MSB = left): mask
// (1 = opaque) and ink (1 = black). For the Vifta arms, which are rotated pixel
// by pixel. Each plane needs (w + 7) / 8 * h bytes.
void unpackRuns(const uint8_t *runs, int16_t w, int16_t h, uint8_t *mask, uint8_t *ink);

// Draws a one-colour image (icons, battery, QR codes) at (x, y), in layout
// coordinates like the rest of the UI (the position moves with the padding,
// the pixels keep their size): its black pixels in colour c.
void drawRunsBitmap(const uint8_t *runs, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c);

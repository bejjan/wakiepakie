// Reaches into private parts of the Inkplate library, in this one file only:
// - the 1-bit frame buffer, sent over serial by the 'Z' command so a screen
//   can be turned into a PNG and compared with the design;
// - the buzzer's own digital potentiometer, to set the raw pitch setting
//   (0-127). The library's frequency formula is wrong above ~1200 Hz, and a
//   second driver instance doesn't reach the chip, so audio.cpp uses this.
#define private public
#define protected public
#include "Inkplate.h"
#undef private
#undef protected

extern Inkplate display;

void buzzerSetWiper(uint8_t value)
{
    display.buzzer.digipot.setWiperValue(value & 0x7F);
}

// Reads the setting back from the chip (0x2F), or -1 if it doesn't answer.
int buzzerReadWiper()
{
    if (Wire.requestFrom((uint8_t)0x2F, (uint8_t)1) != 1)
        return -1;
    return Wire.read() & 0x7F;
}

// Filled rectangles straight into the 1-bit frame buffer, a byte at a time:
// GFX fills them pixel by pixel, and the big panels and cards made a redraw
// take half a second. Logical (x, y) maps to the buffer as the driver's
// writePixelInternal does, for a square panel.
bool fastFill(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (display.getDisplayMode() != INKPLATE_1BIT)
        return false;
    const int S = 600;
    int x0 = max((int)x, 0), y0 = max((int)y, 0), x1 = min(x + w, S) - 1, y1 = min(y + h, S) - 1;
    if (x0 > x1 || y0 > y1)
        return true;
    int bx0, bx1, by0, by1;
    switch (display.getRotation())
    {
    case 0: bx0 = S - 1 - y1, bx1 = S - 1 - y0, by0 = x0, by1 = x1; break;
    case 1: bx0 = S - 1 - x1, bx1 = S - 1 - x0, by0 = S - 1 - y1, by1 = S - 1 - y0; break;
    case 2: bx0 = y0, bx1 = y1, by0 = S - 1 - x1, by1 = S - 1 - x0; break;
    default: bx0 = x0, bx1 = x1, by0 = y0, by1 = y1; break;
    }
    // Bits are LSB-first within a byte (pixelMaskLUT).
    int firstByte = bx0 / 8, lastByte = bx1 / 8;
    uint8_t firstMask = 0xFF << (bx0 % 8), lastMask = 0xFF >> (7 - bx1 % 8);
    for (int by = by0; by <= by1; by++)
    {
        uint8_t *row = display._partial + S / 8 * by;
        if (firstByte == lastByte)
        {
            uint8_t m = firstMask & lastMask;
            row[firstByte] = color ? (row[firstByte] | m) : (row[firstByte] & ~m);
            continue;
        }
        row[firstByte] = color ? (row[firstByte] | firstMask) : (row[firstByte] & ~firstMask);
        if (lastByte - firstByte > 1)
            memset(row + firstByte + 1, color ? 0xFF : 0x00, lastByte - firstByte - 1);
        row[lastByte] = color ? (row[lastByte] | lastMask) : (row[lastByte] & ~lastMask);
    }
    return true;
}

// The diagonal stripe backgrounds, written straight into the 1-bit frame
// buffer: going through drawLine pixel by pixel took ~0.35 s for a full screen,
// which made every tap on a striped screen slow. Same pixels as drawStripes'
// lines x + y = c (c = x0 + y0 + n * spacing + k, k < width).
bool fastStripes(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t spacing, int16_t width, uint16_t color)
{
    if (display.getDisplayMode() != INKPLATE_1BIT || spacing <= 0)
        return false;
    const int S = 600; // the panel is square: width() == height() in every rotation
    uint8_t rot = display.getRotation();
    uint8_t *buf = display._partial;
    int xEnd = min(x0 + w, S), yEnd = min(y0 + h, S);
    for (int y = max((int)y0, 0); y < yEnd; y++)
    {
        int m = ((x0 + y0 - y - x0) % spacing + spacing) % spacing; // first line's x offset from x0
        for (int x = x0 + m - spacing; x < xEnd; x += spacing)
            for (int k = 0; k < width; k++)
            {
                int px = x + k;
                if (px < x0 || px < 0 || px >= xEnd)
                    continue;
                // The driver's rotation (writePixelInternal), for a square panel.
                int bx = px, by = y;
                if (rot == 0)
                    bx = S - 1 - y, by = px;
                else if (rot == 1)
                    bx = S - 1 - px, by = S - 1 - y;
                else if (rot == 2)
                    bx = y, by = S - 1 - px;
                uint8_t &b = buf[S / 8 * by + bx / 8];
                uint8_t bit = 1 << (bx % 8);
                b = color ? (b | bit) : (b & ~bit);
            }
    }
    return true;
}

// The dusk / dawn sky (Update 31): the whole frame filled with a 4x4 Bayer
// dither, ink where the matrix value is below `level` (4 = 25 %, 2 = 12.5 %).
// The pattern repeats every 4 px, so each buffer row is one repeated byte.
bool fastDither(uint8_t level)
{
    if (display.getDisplayMode() != INKPLATE_1BIT)
        return false;
    static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int S = 600;
    uint8_t rot = display.getRotation();
    for (int by = 0; by < S; by++)
    {
        uint8_t b = 0;
        for (int bit = 0; bit < 8; bit++)
        {
            int bx = bit, x = bx, y = by; // logical pixel for buffer (bx, by), inverting the driver's rotation
            if (rot == 0)
                x = by, y = S - 1 - bx;
            else if (rot == 1)
                x = S - 1 - bx, y = S - 1 - by;
            else if (rot == 2)
                x = S - 1 - by, y = bx;
            if (BAYER[y & 3][x & 3] < level)
                b |= 1 << bit;
        }
        memset(display._partial + S / 8 * by, b, S / 8);
    }
    return true;
}

// Night mode on every screen: flip the whole drawn frame to white on black.
void invertFrame()
{
    uint8_t *p = display._partial;
    for (int i = 0; i < 600 * 600 / 8; i++)
        p[i] ^= 0xFF;
}

void dumpFrame()
{
    const int bytes = 600 * 600 / 8;
    Serial.printf("FRAME %d\n", bytes);
    Serial.flush();
    Serial.write(display._partial, bytes);
    Serial.flush();
    Serial.println();
}

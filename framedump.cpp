// Reaches into private parts of the Inkplate library, as only ripple.cpp does besides:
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

void dumpFrame()
{
    const int bytes = 600 * 600 / 8;
    Serial.printf("FRAME %d\n", bytes);
    Serial.flush();
    Serial.write(display._partial, bytes);
    Serial.flush();
    Serial.println();
}

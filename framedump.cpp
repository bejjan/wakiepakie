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

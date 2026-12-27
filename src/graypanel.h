// The panel's gray buffer, shared by the screens in eight grays (kompis2.cpp, pixel_panel.cpp).
//
// On the device the library's 3-bit buffer, two pixels a byte (0 black .. 7 white),
// in the panel's own orientation: screen (x, y) is turned the way the library's
// writePixelInternal() turns it for the rotation in use (0: 90 degrees left).
// In the simulator its one-byte-a-pixel frame, in screen order.
#pragma once

#include "app.h"

#if __has_include(<esp32/rom/miniz.h>)
#define GRAY_DEVICE 1
const size_t GRAY_BYTES = E_INK_WIDTH * E_INK_HEIGHT / 2;
#else
#define GRAY_DEVICE 0
const size_t GRAY_BYTES = E_INK_WIDTH * E_INK_HEIGHT;
#endif

#if GRAY_DEVICE
inline void toPanel(int &x, int &y)
{
    int x0 = x, y0 = y;
    switch (display.getRotation())
    {
    case 0: x = E_INK_HEIGHT - 1 - y0, y = x0; break;
    case 1: x = E_INK_WIDTH - 1 - x0, y = E_INK_HEIGHT - 1 - y0; break;
    case 2: x = y0, y = E_INK_WIDTH - 1 - x0; break;
    default: break;
    }
}

// And back: the screen pixel at the panel's (x, y).
inline void toScreen(int &x, int &y)
{
    int x0 = x, y0 = y;
    switch (display.getRotation())
    {
    case 0: x = y0, y = E_INK_HEIGHT - 1 - x0; break;
    case 1: x = E_INK_WIDTH - 1 - x0, y = E_INK_HEIGHT - 1 - y0; break;
    case 2: x = E_INK_WIDTH - 1 - y0, y = x0; break;
    default: break;
    }
}
#endif

// Powers the panel up for a refresh. Its power chip sometimes isn't ready in time, mostly
// just after it was switched off; the library then skips the refresh without a word.
inline bool panelPowerUp()
{
#if GRAY_DEVICE
    for (int i = 0; i < 4; i++)
    {
        if (display.einkOn())
            return true;
        Serial.println("Panel: no power, trying again");
        delay(50);
    }
    return false;
#else
    return true;
#endif
}

inline uint8_t *grayBuffer()
{
#if GRAY_DEVICE
    return display.DMemory4Bit;
#else
    return display.frameBuffer();
#endif
}

inline void gsetIn(uint8_t *buf, int x, int y, uint8_t v)
{
#if GRAY_DEVICE
    toPanel(x, y);
    uint8_t *p = buf + E_INK_WIDTH / 2 * y + x / 2;
    *p = (x & 1) ? ((*p & 0xF0) | v) : ((*p & 0x0F) | (v << 4));
#else
    buf[y * E_INK_WIDTH + x] = v;
#endif
}

inline uint8_t ggetIn(const uint8_t *buf, int x, int y)
{
#if GRAY_DEVICE
    toPanel(x, y);
    uint8_t b = buf[E_INK_WIDTH / 2 * y + x / 2];
    return (x & 1) ? (b & 0x0F) : (b >> 4);
#else
    return buf[y * E_INK_WIDTH + x];
#endif
}

inline void gset(int x, int y, uint8_t v) { gsetIn(grayBuffer(), x, y, v); }
inline uint8_t gget(int x, int y) { return ggetIn(grayBuffer(), x, y); }

// 200 x 200 grays into the buffer, each cell 3 x 3 px (pixel_panel.cpp).
void grayFromCells(const uint8_t *cells);
// A gray as black (0) or white (7) at screen (x, y): a 3 x 3 dot pattern (kompis2.cpp).
uint8_t grayDots(int x, int y, uint8_t gray);
// The scenery behind the menus: sky, the far skyline and frame (kompis2.cpp), 200 x 200 grays.
// weather: the sky as it is now, otherwise a clear day.
bool kompis2InUmea(); // the clock is in Umeå, so that city is in the scenery instead of Stockholm
bool kompis2MenuScenery(uint8_t *cells, bool weather, uint8_t cond /* WeatherCond */, bool falling);
bool kompis2TitleScenery(uint8_t *cells, bool night); // the gift page's
bool kompis2GameTitle(uint8_t *cells, int game, bool english); // a GameTitle's (game_pages.h), with its logo
// The clock face's scenery, as it is now; nightScreen: the night screen's.
bool kompis2Scenery(uint8_t *cells, bool nightScreen);
// A plain page with only the frame, as a line.
bool kompis2LineFrame(uint8_t *cells, uint8_t paper, uint8_t ink);
bool kompis2Frame(uint8_t *cells); // the frame in its grays, over what's there

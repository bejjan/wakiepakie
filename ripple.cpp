// The full gray refresh as a circle that grows from where the finger was, or shrinks to a place.
//
// The library's makes 73 passes over the whole panel: 65 that drive every pixel white or black
// alike, which clears the old picture, and 8 that set the grays. Here each place starts those
// passes a little later the further it is from the middle; before its turn and after it, it isn't
// driven at all. So a pixel gets the same signals as in the library's refresh, except for one round
// of black and white less in the clearing, which makes up for some of the time it takes the circle
// to grow. That round drives a pixel as far one way as the other, so leaving it out does no harm.
// A circle that shrinks is the same with the delays turned round: the furthest place goes first.
#include "ripple.h"

int rippleGrow = 25, rippleFlash = 15, rippleRow = 300;
int fullBlack = BLACK_MOST;

#if defined(ARDUINO_ARCH_ESP32) && !defined(WAKIE_SIM)

// The signals are private parts of the Inkplate library (so is what framedump.cpp needs).
#define private public
#define protected public
#include "Inkplate.h"
#undef private
#undef protected
#include "app.h"
#include "graypanel.h"
#include "system/inkplateSemaphore.h"

#pragma GCC optimize("O2") // a pass must take no longer than the library's, or the grays change

static const int FIRST_WHITE = 5, GRAYS = 8; // passes

void panelBlack(int passes)
{
    static int now = BLACK_LIBRARY;
    if (passes == now)
        return;
    now = passes;
    // (The library's are passes 2 to 6: more are added before them, and then the one after.)
    const int last = passes == GRAYS ? GRAYS - 1 : GRAYS - 2, first = last - passes + 1;
    for (int pass = 0; pass < GRAYS; pass++)
        display.waveform3Bit[0][pass] = pass >= first && pass <= last; // 1 drives it black, 0 leaves it
    display.calculateLUTs();
}

static const int GROUPS = E_INK_WIDTH / 4; // the panel takes four pixels at a time...
static const int BANDS = E_INK_HEIGHT / 4; // ...and rows share their delays four by four
static uint8_t *delays = nullptr;          // for each band: pairs of a delay and how many groups have it
static uint8_t delayCount[BANDS];          // how many pairs

static bool makeDelays(int fromX, int fromY, bool shrinks)
{
    if (!delays && !(delays = (uint8_t *)ps_malloc(BANDS * GROUPS * 2)))
        return false;
    const float furthest = hypotf(max(fromX, E_INK_WIDTH - fromX), max(fromY, E_INK_HEIGHT - fromY));
    for (int b = 0; b < BANDS; b++)
    {
        uint8_t *pairs = delays + b * GROUPS * 2;
        int count = 0;
        for (int g = 0; g < GROUPS; g++)
        {
            // The last row goes first, and each row from its end.
            int x = E_INK_WIDTH - 2 - g * 4, y = E_INK_HEIGHT - 2 - b * 4;
            toScreen(x, y);
            const int away = min((int)(hypotf(x - fromX, y - fromY) / furthest * (rippleGrow + 1)), rippleGrow);
            const uint8_t delay = shrinks ? rippleGrow - away : away;
            if (count && pairs[2 * count - 2] == delay)
                pairs[2 * count - 1]++;
            else
                pairs[2 * count] = delay, pairs[2 * count + 1] = 1, count++;
        }
        delayCount[b] = count;
    }
    return true;
}

// Neighbours that get the same go out as one run, in a tight loop.
struct Run
{
    int count;
    int gray;      // where this gray pass starts in the library's tables; -1: `same` for all of them
    uint32_t same;
};

static uint32_t rowMost = 0, rowLeast = ~0u; // (measured)

static void IRAM_ATTR sendRow(const Run *run, const Run *end, const uint8_t *pixels, uint32_t cycles)
{
    const uint32_t start = ESP.getCycleCount();
    bool grays = false;
    const uint32_t *const G = display.GLUT, *const G2 = display.GLUT2;
    volatile uint32_t *const on = (volatile uint32_t *)&GPIO.out_w1ts, *const off = (volatile uint32_t *)&GPIO.out_w1tc;
    bool first = true;
    for (; run < end; run++)
    {
        int n = run->count;
        if (run->gray < 0)
        {
            const uint32_t t = run->same | CL;
            pixels -= 2 * n;
            if (first)
                display.hscan_start(t), n--;
            for (; n >= 4; n -= 4)
            {
                *on = t, *off = DATA | CL;
                *on = t, *off = DATA | CL;
                *on = t, *off = DATA | CL;
                *on = t, *off = DATA | CL;
            }
            for (; n > 0; n--)
                *on = t, *off = DATA | CL;
        }
        else
        {
            grays = true;
            const uint32_t *const g = G + run->gray, *const g2 = G2 + run->gray;
            if (first)
                pixels -= 2, display.hscan_start(g2[pixels[1]] | g[pixels[0]]), n--;
            for (; n > 0; n--)
            {
                pixels -= 2;
                *on = g2[pixels[1]] | g[pixels[0]] | CL;
                *off = DATA | CL;
            }
        }
        first = false;
    }
    *on = CL;
    *off = DATA | CL;
    // The row is driven for as long as it takes to send, and what's alike is sent faster than grays. So
    // a row that's partly in its grays would get less, half at worst, and its black be lighter than in the
    // library's (30 us a row).
    if (grays)
    {
        const uint32_t took = ESP.getCycleCount() - start;
        rowMost = max(rowMost, took), rowLeast = min(rowLeast, took);
        while (ESP.getCycleCount() - start < cycles)
            ;
    }
    display.vscan_end();
}

// same, gray: what each delay gets in this pass, as in Run.
static void IRAM_ATTR sendPass(const uint32_t *same, const int *gray)
{
    static Run runs[GROUPS];
    const uint8_t *pixels = display.DMemory4Bit + E_INK_WIDTH * E_INK_HEIGHT / 2;
    const uint32_t cycles = rippleRow * ESP.getCpuFreqMHz() / 10;
    display.vscan_start();
    for (int b = 0; b < BANDS; b++)
    {
        const uint8_t *pair = delays + b * GROUPS * 2, *end = pair + 2 * delayCount[b];
        int count = 0;
        for (; pair < end; pair += 2)
        {
            const int d = pair[0];
            Run *last = runs + count - 1;
            if (count && last->gray == gray[d] && (gray[d] >= 0 || last->same == same[d]))
                last->count += pair[1];
            else
                runs[count++] = {pair[1], gray[d], same[d]};
        }
        for (int row = 0; row < 4; row++, pixels -= E_INK_WIDTH / 2)
            sendRow(runs, runs + count, pixels, cycles);
    }
}

// The pins for four pixels: two bits each, as in the library's clean().
static uint32_t pins(uint8_t data)
{
    return ((data & 0x03) << 4) | (((data & 0x0C) >> 2) << 18) | (((data & 0x10) >> 4) << 23) |
           ((uint32_t)((data & 0xE0) >> 5) << 25);
}

bool rippleRefresh(int x, int y, bool shrinks)
{
    if (!makeDelays(x, y, shrinks) || !display.einkOn())
        return false;
    const uint32_t TO_WHITE = pins(0xAA), TO_BLACK = pins(0x55), LEFT_ALONE = pins(0xFF);
    const int clearing = FIRST_WHITE + 2 * rippleFlash, driven = clearing + GRAYS; // passes, for each place
    uint32_t same[RIPPLE_MOST + 1];
    int gray[RIPPLE_MOST + 1];
    displayStart();
    for (int pass = 0; pass < driven + rippleGrow; pass++)
    {
        for (int d = 0; d <= rippleGrow; d++)
        {
            const int p = pass - d; // of its own
            gray[d] = p >= clearing && p < driven ? (p - clearing) * 256 : -1;
            same[d] = p < 0 || p >= driven                                ? LEFT_ALONE
                      : p >= FIRST_WHITE && p < FIRST_WHITE + rippleFlash ? TO_BLACK
                                                                          : TO_WHITE;
        }
        sendPass(same, gray);
        delayMicroseconds(230);
    }
    display.clean(3, 1);
    display.vscan_start();
    display.einkOff();
    displayEnd();
    return true;
}

void rippleTimes()
{
    const float MHZ = ESP.getCpuFreqMHz();
    unsigned long t = micros();
    rippleRefresh(300, 300, false);
    const unsigned long circle = micros() - t;
    if (!display.einkOn())
        return;
    t = micros();
    display.clean(0, 5), display.clean(1, 15), display.clean(0, 15), display.clean(1, 15), display.clean(0, 15), display.clean(3, 1);
    const unsigned long clearing = micros() - t;
    t = micros();
    display.display3b(true);
    const unsigned long all = micros() - t;
    display.einkOff();
    Serial.printf("Circle: %lu ms, rows with grays %.1f to %.1f us; the library's: %lu ms, a row in the clearing %.1f us, in grays %.1f us\n",
                  circle / 1000, rowLeast / MHZ, rowMost / MHZ, all / 1000, clearing / 66.0f / 600, (all - clearing) / 8.0f / 600);
    rowMost = 0, rowLeast = ~0u;
}

#elif defined(WAKIE_SIM)

#include "app.h"

bool rippleRefresh(int x, int y, bool shrinks)
{
    display.circle(x, y, shrinks, rippleGrow, rippleFlash);
    return true;
}
void panelBlack(int) {}
void rippleTimes() {}

#else

bool rippleRefresh(int, int, bool) { return false; }
void panelBlack(int) {}
void rippleTimes() {}

#endif

// Screen demo: what the e-paper can do, with measured frame rates.
//
// Part 1 - 1-bit mode (black/white). A "comet" circles the clock using partial
// updates as fast as the panel allows. Its tail uses dithering (patterns of
// black dots) to fake grey shades.
// Part 2 - 3-bit mode (8 real grey levels). A ring of all 8 shades rotates
// around the clock. 3-bit mode has no partial update, so every frame is a full
// refresh with the usual e-paper flash.
//
// Tap (or send 'x') to skip a part.

#include "app.h"

static const int CX = 300, CY = 300;

// 4x4 Bayer matrix: a pixel is black when its threshold is below the level (0-16).
static const uint8_t BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static void fillDitherCircle(int cx, int cy, int r, uint8_t level)
{
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
        {
            if (dx * dx + dy * dy > r * r)
                continue;
            int x = cx + dx, y = cy + dy;
            if (x < 0 || y < 0 || x >= 600 || y >= 600)
                continue;
            if (BAYER4[y & 3][x & 3] < level)
                display.drawPixel(x, y, BLACK);
        }
}

static void fillDitherRect(int x0, int y0, int w, int h, uint8_t level)
{
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            if (BAYER4[y & 3][x & 3] < level)
                display.drawPixel(x, y, BLACK);
}

// Ring segment from angle a0 to a1 (degrees, 0 = up, clockwise).
static void fillArc(int r0, int r1, float a0, float a1, uint16_t color)
{
    for (float a = a0; a < a1; a += 2)
    {
        float b = min(a + 2.5f, a1);
        float ra = (a - 90) * DEG_TO_RAD, rb = (b - 90) * DEG_TO_RAD;
        int x0 = CX + r0 * cosf(ra), y0 = CY + r0 * sinf(ra);
        int x1 = CX + r1 * cosf(ra), y1 = CY + r1 * sinf(ra);
        int x2 = CX + r0 * cosf(rb), y2 = CY + r0 * sinf(rb);
        int x3 = CX + r1 * cosf(rb), y3 = CY + r1 * sinf(rb);
        display.fillTriangle(x0, y0, x1, y1, x3, y3, color);
        display.fillTriangle(x0, y0, x3, y3, x2, y2, color);
    }
}

static void drawCenterClock(uint16_t color)
{
    char buf[8];
    display.rtc.getRtcData();
    snprintf(buf, sizeof(buf), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
    display.setTextColor(color);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(2);
    printCentered(buf, CX, CY + 30);
    display.setTextSize(1);
}

static void comet(unsigned long durationMs)
{
    const int R = 200;
    const int TAIL = 10;
    const float STEP_DEG = 9;

    display.setFullUpdateThreshold(0); // no forced full refreshes: show the raw ghosting
    unsigned long start = millis(), last = start;
    int frames = 0;
    float fps = 0;
    unsigned long frameMs = 0;

    while (millis() - start < durationMs)
    {
        display.clearDisplay();
        display.setTextColor(BLACK);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_DEMO_1BIT_TITLE), 300, SAFE_MIN + 24);

        drawCenterClock(BLACK);
        display.drawCircle(CX, CY, R, BLACK);

        float head = frames * STEP_DEG;
        for (int i = TAIL; i >= 0; i--)
        {
            float a = (head - i * STEP_DEG - 90) * DEG_TO_RAD;
            int r = 26 - i * 1.5f;
            uint8_t level = 16 - i * 16 / (TAIL + 1); // 16 = solid black
            fillDitherCircle(CX + R * cosf(a), CY + R * sinf(a), r, level);
        }

        // Static ramp of the 17 dither levels along the bottom.
        for (int l = 0; l <= 16; l++)
            fillDitherRect(SAFE_MIN + 10 + l * 31, 530, 29, 18, l);
        display.drawRect(SAFE_MIN + 9, 529, 17 * 31, 20, BLACK);

        char info[48];
        snprintf(info, sizeof(info), tr(S_DEMO_1BIT_FPS), fps, frameMs);
        display.setFont(&FreeSans12pt8b);
        printCentered(info, 300, SAFE_MAX - 6);

        display.partialUpdate(false, true);

        unsigned long now = millis();
        frameMs = now - last;
        last = now;
        frames++;
        fps = frames * 1000.0f / (now - start);

        if (demoShouldStop())
            break;
    }
    Serial.printf("Screen demo 1-bit: %d frames, %.2f fps\n", frames, fps);

    display.einkOff();
    display.setFullUpdateThreshold(20);
}

static void greyRing(int frameCount)
{
    display.selectDisplayMode(INKPLATE_3BIT);
    unsigned long totalMs = 0;
    int frames = 0;

    for (int k = 0; k < frameCount; k++)
    {
        display.clearDisplay();
        display.fillScreen(7); // 7 = white, 0 = black

        for (int i = 0; i < 8; i++)
            fillArc(140, 230, i * 45 + k * 45, i * 45 + 45 + k * 45, i);

        drawCenterClock(0);

        // A plain ramp of the 8 shades at the bottom.
        for (int i = 0; i < 8; i++)
            display.fillRect(60 + i * 60, 548, 60, 24, i);

        display.setTextColor(0);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_DEMO_3BIT_TITLE), 300, SAFE_MIN + 24);
        if (frames > 0)
        {
            char info[48];
            snprintf(info, sizeof(info), tr(S_DEMO_3BIT_FPS), totalMs / frames, frames * 1000.0f / totalMs);
            printCentered(info, 300, 538);
        }

        unsigned long t = millis();
        display.display();
        totalMs += millis() - t;
        frames++;

        if (demoShouldStop())
            break;
    }
    Serial.printf("Screen demo 3-bit: %d frames, %lu ms/frame\n", frames, frames ? totalMs / frames : 0);

    display.selectDisplayMode(INKPLATE_1BIT);
}

// Edge calibration: nested frames every 4 px from the panel edge, each
// labelled with its inset. The smallest number whose frame is fully visible
// on all four sides is how much the case hides; set SAFE_MARGIN from it.
void runEdgeTest()
{
    display.clearDisplay();
    display.setTextColor(BLACK);
    display.setTextSize(1);
    display.setFont(&FreeSans12pt8b);
    for (int inset = 0; inset <= 40; inset += 4)
    {
        display.drawRect(inset, inset, 600 - 2 * inset, 600 - 2 * inset, BLACK);
        // Label each frame just inside it, staggered so the labels don't overlap.
        char n[4];
        snprintf(n, sizeof(n), "%d", inset);
        int along = 70 + (inset / 4) * 40;
        printCentered(n, along, inset + 52); // top
        printCentered(n, along, 600 - inset - 34); // bottom
        printCentered(n, inset + 60, 100 + (inset / 4) * 40); // left
        printCentered(n, 600 - inset - 60, 100 + (inset / 4) * 40); // right
    }
    display.setFont(&FreeSans18pt8b);
    printCentered("Edge test", 300, 280);
    display.setFont(&FreeSans12pt8b);
    printCentered("Frames every 4 px from the edge.", 300, 320);
    printCentered("Which is the outermost you can", 300, 350);
    printCentered("see on all four sides? Tap to exit.", 300, 380);
    display.display();
    Serial.println("Edge test: frames at insets 0, 4, 8 ... 40 px. Tap or send x to exit.");
    while (!demoShouldStop())
        delay(50);
}

void runScreenDemo()
{
    Serial.println("Screen demo: start");
    display.clearDisplay();
    display.display();
    comet(20000);
    greyRing(10);
    Serial.println("Screen demo: done");
}

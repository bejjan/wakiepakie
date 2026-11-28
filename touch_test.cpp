// Touch calibration test: measures where taps register compared with where
// they were aimed, and saves a correction.
//
// Shows 12 crosses one at a time (a 3x4 grid, the outer ones 44 px from the
// edges). Tap the centre of each. The touch controller's own (uncorrected)
// coordinates are recorded, and a straight-line fit per axis
// (screen = a * raw + b) is saved as the touch correction. Stray taps (more
// than 120 px off) are left out of the fit. Afterwards every cross is drawn
// with a line to where the raw tap registered and a dot where it lands once
// corrected, with the error before and after.
//
// Send 'x' on serial to abort; "W x y" on serial stands in for a raw tap.

#include "app.h"

static const int16_t COLS[] = {44, 300, 556};
static const int16_t ROWS[] = {44, 200, 380, 556};
static const int N_COLS = 3, N_ROWS = 4, N = N_COLS * N_ROWS;

static void drawCross(int16_t x, int16_t y)
{
    display.fillRect(x - 20, y - 1, 41, 3, BLACK);
    display.fillRect(x - 1, y - 20, 3, 41, BLACK);
    display.drawCircle(x, y, 8, BLACK);
}

// Waits for a tap. Returns false if the test was aborted.
static bool waitForTap(uint16_t *x, uint16_t *y)
{
    char line[24];
    uint8_t len = 0;
    for (;;)
    {
        while (Serial.available())
        {
            char c = Serial.read();
            if (c == '\n' || c == '\r')
            {
                line[len] = 0;
                int tx, ty;
                if ((line[0] == 'x' || line[0] == 'X') && len == 1)
                    return false;
                if ((line[0] == 'w' || line[0] == 'W') && sscanf(line + 1, "%d %d", &tx, &ty) == 2)
                {
                    *x = tx;
                    *y = ty;
                    return true;
                }
                len = 0;
            }
            else if (len < sizeof(line) - 1)
                line[len++] = c;
        }
        if (pollTapRaw(x, y))
            return true;
        delay(10);
    }
}

void runTouchTest()
{
    int16_t tapX[N], tapY[N];
    Serial.println("Touch test: tap the centre of each cross (send x to abort)");

    for (int i = 0; i < N; i++)
    {
        int16_t cx = COLS[i % N_COLS], cy = ROWS[i / N_COLS];
        display.clearDisplay();
        display.setTextColor(BLACK);
        display.setTextSize(1);
        display.setFont(&FreeSans18pt8b);
        char head[32];
        snprintf(head, sizeof(head), "%d / %d", i + 1, N);
        // Keep the instructions away from the cross.
        int16_t textY = cy < 300 ? 330 : 270;
        printCentered(head, 300, textY);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_TOUCH_TEST_TAP_CROSS), 300, textY + 36);
        drawCross(cx, cy);
        display.partialUpdate(false, true);

        uint16_t x, y;
        if (!waitForTap(&x, &y))
        {
            display.einkOff();
            Serial.println("Touch test: aborted");
            return;
        }
        tapX[i] = x;
        tapY[i] = y;
        Serial.printf("Touch test %2d: aimed (%3d,%3d)  got (%3d,%3d)  off dx %+4d dy %+4d\n", i + 1, cx, cy, x, y,
                      x - cx, y - cy);
    }
    display.einkOff();

    // Leave stray taps (e.g. a tap before the cross appeared) out of the fit.
    const float STRAY_PX = 120;
    bool use[N];
    int kept = 0;
    for (int i = 0; i < N; i++)
    {
        float dx = tapX[i] - COLS[i % N_COLS], dy = tapY[i] - ROWS[i / N_COLS];
        use[i] = sqrtf(dx * dx + dy * dy) <= STRAY_PX;
        kept += use[i];
        if (!use[i])
            Serial.printf("Touch test %2d: left out (stray tap)\n", i + 1);
    }

    // Least squares per axis: screen = a * raw + b.
    float ax = 1, bx = 0, ay = 1, by = 0;
    bool saved = false;
    if (kept >= 6)
    {
        float mrx = 0, mtx = 0, mry = 0, mty = 0;
        for (int i = 0; i < N; i++)
            if (use[i])
                mrx += tapX[i], mtx += COLS[i % N_COLS], mry += tapY[i], mty += ROWS[i / N_COLS];
        mrx /= kept, mtx /= kept, mry /= kept, mty /= kept;
        float sxx = 0, sxt = 0, syy = 0, syt = 0;
        for (int i = 0; i < N; i++)
            if (use[i])
            {
                sxx += (tapX[i] - mrx) * (tapX[i] - mrx);
                sxt += (tapX[i] - mrx) * (COLS[i % N_COLS] - mtx);
                syy += (tapY[i] - mry) * (tapY[i] - mry);
                syt += (tapY[i] - mry) * (ROWS[i / N_COLS] - mty);
            }
        if (sxx > 0 && syy > 0)
        {
            ax = sxt / sxx, bx = mtx - ax * mrx;
            ay = syt / syy, by = mty - ay * mry;
            // Only save something plausible: a small scale and shift.
            saved = ax > 0.8f && ax < 1.25f && ay > 0.8f && ay < 1.25f && fabsf(bx) < 100 && fabsf(by) < 100;
        }
    }
    if (saved)
        setTouchCorrection(ax, bx, ay, by);
    else
        ax = 1, bx = 0, ay = 1, by = 0, Serial.println("Touch test: correction not saved (too few good taps)");

    // Error before and after the correction, over the taps that were used.
    float sumBefore = 0, maxBefore = 0, sumAfter = 0, maxAfter = 0;
    for (int i = 0; i < N; i++)
    {
        if (!use[i])
            continue;
        float tx = COLS[i % N_COLS], ty = ROWS[i / N_COLS];
        float b = hypotf(tapX[i] - tx, tapY[i] - ty);
        float a = hypotf(ax * tapX[i] + bx - tx, ay * tapY[i] + by - ty);
        sumBefore += b, sumAfter += a;
        maxBefore = max(maxBefore, b), maxAfter = max(maxAfter, a);
    }
    int n = kept > 0 ? kept : 1;
    char before[48], after[48], result[48];
    snprintf(before, sizeof(before), tr(S_TOUCH_TEST_BEFORE), (int)(sumBefore / n + 0.5f), (int)(maxBefore + 0.5f));
    snprintf(after, sizeof(after), tr(S_TOUCH_TEST_AFTER), (int)(sumAfter / n + 0.5f), (int)(maxAfter + 0.5f));
    snprintf(result, sizeof(result), "%s", tr(saved ? S_TOUCH_TEST_SAVED : S_TOUCH_TEST_NOT_SAVED));
    Serial.printf("Touch test: %d of %d taps used; error before %.1f px avg (%.0f max), after %.1f px avg (%.0f max)\n",
                  kept, N, sumBefore / n, maxBefore, sumAfter / n, maxAfter);

    // Summary: each cross, a line to the raw tap, and a dot where it lands corrected.
    display.clearDisplay();
    for (int i = 0; i < N; i++)
    {
        int16_t cx = COLS[i % N_COLS], cy = ROWS[i / N_COLS];
        drawCross(cx, cy);
        if (!use[i])
            continue;
        display.drawLine(cx, cy, tapX[i], tapY[i], BLACK);
        display.drawCircle(tapX[i], tapY[i], 5, BLACK);
        uint16_t sx, sy;
        sx = (uint16_t)constrain(lroundf(ax * tapX[i] + bx), 0, 599);
        sy = (uint16_t)constrain(lroundf(ay * tapY[i] + by), 0, 599);
        display.fillCircle(sx, sy, 5, BLACK);
    }
    // Box between the middle rows of crosses (their arms end at y 220 and 360).
    display.fillRect(90, 230, 420, 120, WHITE);
    display.drawRect(90, 230, 420, 120, BLACK);
    display.setFont(&FreeSans12pt8b);
    printCentered(before, 300, 263, 400);
    printCentered(after, 300, 295, 400);
    printCentered(result, 300, 327, 400);
    display.display();

    while (!demoShouldStop())
        delay(50);
}

// Touch calibration test: measures where taps register compared with where
// they were aimed.
//
// Shows 12 crosses one at a time (a 3x4 grid, the outer ones 44 px from the
// edges, so the top row probes the area the case's frame partly covers). Tap
// the centre of each. Afterwards every cross is drawn with a line to where
// the tap registered, and the offsets are printed on serial: per target, on
// average, and for the top row on its own.
//
// Send 'x' on serial to abort; "W x y" on serial stands in for a tap.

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
        if (pollTap(x, y))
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

    // Averages: all targets, and the top row (closest to the frame) on its own.
    float sumX = 0, sumY = 0, topX = 0, topY = 0;
    int worst = 0;
    for (int i = 0; i < N; i++)
    {
        int dx = tapX[i] - COLS[i % N_COLS], dy = tapY[i] - ROWS[i / N_COLS];
        sumX += dx;
        sumY += dy;
        if (i < N_COLS)
            topX += dx, topY += dy;
        int d = (int)sqrtf(dx * dx + dy * dy);
        if (d > worst)
            worst = d;
    }
    char all[48], top[48], far[48];
    snprintf(all, sizeof(all), tr(S_TOUCH_TEST_AVERAGE), sumX / N, sumY / N);
    snprintf(top, sizeof(top), tr(S_TOUCH_TEST_TOP_ROW), topX / N_COLS, topY / N_COLS);
    snprintf(far, sizeof(far), tr(S_TOUCH_TEST_WORST), worst);
    Serial.printf("Touch test: average dx %+.1f dy %+.1f; top row dx %+.1f dy %+.1f; worst %d px\n", sumX / N,
                  sumY / N, topX / N_COLS, topY / N_COLS, worst);

    // Summary: every cross with a line to where the tap registered.
    display.clearDisplay();
    for (int i = 0; i < N; i++)
    {
        int16_t cx = COLS[i % N_COLS], cy = ROWS[i / N_COLS];
        drawCross(cx, cy);
        display.drawLine(cx, cy, tapX[i], tapY[i], BLACK);
        display.fillCircle(tapX[i], tapY[i], 5, BLACK);
    }
    // Box between the middle rows of crosses (their arms end at y 220 and 360).
    display.fillRect(90, 230, 420, 120, WHITE);
    display.drawRect(90, 230, 420, 120, BLACK);
    display.setFont(&FreeSans12pt8b);
    printCentered(all, 300, 263, 400);
    printCentered(top, 300, 295, 400);
    printCentered(far, 300, 327, 400);
    display.display();

    while (!demoShouldStop())
        delay(50);
}

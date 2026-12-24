// Touch calibration test: measures where taps register compared with where
// they were aimed, and saves a correction.
//
// Shows 12 crosses one at a time (a 3x4 grid, the outer ones 44 px from the
// edges). Tap the centre of each. The touch controller's own (uncorrected)
// coordinates are recorded, and a quadratic fit per axis
// (screen = c2 * raw^2 + c1 * raw + c0) is saved as the touch correction. Stray taps (more
// than 120 px off) are left out of the fit. Afterwards every cross is drawn
// with a line to where the raw tap registered and a dot where it lands once
// corrected, with the error before and after.
//
// Send 'x' on serial to abort; "W x y" on serial stands in for a raw tap.

#include "app.h"
#include "pixel.h"
#include "scan.h"

static const int16_t COLS[] = {44, 300, 556};
static const int16_t ROWS[] = {44, 200, 380, 556};
static const int N_COLS = 3, N_ROWS = 4, N = N_COLS * N_ROWS;

// Least-squares quadratic through (raw[i], target[i]) for the used points.
// Returns false if the system is degenerate.
static bool fitQuadratic(const int16_t *raw, const int16_t *target, const bool *use, int n, TouchCurve *out)
{
    // Normal equations for [c2 c1 c0]; raw is scaled to ~0..1 to keep it well conditioned.
    double s[5] = {0}, t[3] = {0};
    for (int i = 0; i < n; i++)
    {
        if (!use[i])
            continue;
        double r = raw[i] / 600.0, p = 1;
        for (int k = 0; k < 5; k++)
        {
            s[k] += p;
            if (k < 3)
                t[k] += p * target[i];
            p *= r;
        }
    }
    // Rows: [s4 s3 s2 | t2], [s3 s2 s1 | t1], [s2 s1 s0 | t0]
    double m[3][4] = {{s[4], s[3], s[2], t[2]}, {s[3], s[2], s[1], t[1]}, {s[2], s[1], s[0], t[0]}};
    for (int col = 0; col < 3; col++)
    {
        int pivot = col;
        for (int r = col + 1; r < 3; r++)
            if (fabs(m[r][col]) > fabs(m[pivot][col]))
                pivot = r;
        if (fabs(m[pivot][col]) < 1e-12)
            return false;
        for (int k = 0; k < 4; k++)
        {
            double tmp = m[col][k];
            m[col][k] = m[pivot][k];
            m[pivot][k] = tmp;
        }
        for (int r = 0; r < 3; r++)
            if (r != col)
            {
                double f = m[r][col] / m[col][col];
                for (int k = col; k < 4; k++)
                    m[r][k] -= f * m[col][k];
            }
    }
    double a = m[0][3] / m[0][0], b = m[1][3] / m[1][1], c = m[2][3] / m[2][2];
    // Undo the scaling: target = a*(r/600)^2 + b*(r/600) + c.
    out->c[0] = a / (600.0 * 600.0);
    out->c[1] = b / 600.0;
    out->c[2] = c;
    return true;
}

static float evalCurve(const TouchCurve &k, float raw)
{
    return (k.c[0] * raw + k.c[1]) * raw + k.c[2];
}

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
        char head[32];
        snprintf(head, sizeof(head), "%d / %d", i + 1, N);
        // Keep the instructions away from the cross.
        int16_t textY = cy < 300 ? 330 : 270;
        pxPrint(PX_LABEL, head, 300, textY, 3);
        pxPrint(PX_LABEL, tr(S_TOUCH_TEST_TAP_CROSS), 300, textY + 36, 2);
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

    // Quadratic fit per axis. Only save something plausible: across the screen
    // the correction must move taps by less than 120 px.
    TouchCurve fx = {{0, 1, 0}}, fy = {{0, 1, 0}};
    int16_t aimX[N], aimY[N];
    for (int i = 0; i < N; i++)
        aimX[i] = COLS[i % N_COLS], aimY[i] = ROWS[i / N_COLS];
    bool saved = kept >= 6 && fitQuadratic(tapX, aimX, use, N, &fx) && fitQuadratic(tapY, aimY, use, N, &fy);
    for (int r = 0; saved && r <= 600; r += 50)
        saved = fabsf(evalCurve(fx, r) - r) < 120 && fabsf(evalCurve(fy, r) - r) < 120;
    if (saved)
        setTouchCorrection(fx, fy);
    else
    {
        fx = fy = TouchCurve{{0, 1, 0}};
        Serial.println("Touch test: correction not saved (too few good taps)");
    }

    // Error before and after the correction, over the taps that were used.
    float sumBefore = 0, maxBefore = 0, sumAfter = 0, maxAfter = 0;
    for (int i = 0; i < N; i++)
    {
        if (!use[i])
            continue;
        float tx = COLS[i % N_COLS], ty = ROWS[i / N_COLS];
        float b = hypotf(tapX[i] - tx, tapY[i] - ty);
        float a = hypotf(evalCurve(fx, tapX[i]) - tx, evalCurve(fy, tapY[i]) - ty);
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
        sx = (uint16_t)constrain(lroundf(evalCurve(fx, tapX[i])), 0, 599);
        sy = (uint16_t)constrain(lroundf(evalCurve(fy, tapY[i])), 0, 599);
        display.fillCircle(sx, sy, 5, BLACK);
    }
    // Box between the middle rows of crosses (their arms end at y 220 and 360).
    display.fillRect(90, 230, 420, 120, WHITE);
    display.drawRect(90, 230, 420, 120, BLACK);
    pxPrint(PX_LABEL, before, 300, 263, 2);
    pxPrint(PX_LABEL, after, 300, 295, 2);
    pxPrint(PX_LABEL, result, 300, 327, 2);
    display.display();

    while (!testShouldStop())
        delay(50);
}

// Edge calibration: nested frames every 4 px from the panel edge, each
// labelled with its inset. The smallest number whose frame is fully visible
// on all four sides is how much the case hides; set SAFE_MARGIN from it.
void runEdgeTest()
{
    display.clearDisplay();
    for (int inset = 0; inset <= 40; inset += 4)
    {
        display.drawRect(inset, inset, 600 - 2 * inset, 600 - 2 * inset, BLACK);
        // Label each frame just inside it, staggered so the labels don't overlap.
        char n[4];
        snprintf(n, sizeof(n), "%d", inset);
        int along = 70 + (inset / 4) * 40;
        pxPrint(PX_LABEL, n, along, inset + 52, 2); // top
        pxPrint(PX_LABEL, n, along, 600 - inset - 34, 2); // bottom
        pxPrint(PX_LABEL, n, inset + 60, 100 + (inset / 4) * 40, 2); // left
        pxPrint(PX_LABEL, n, 600 - inset - 60, 100 + (inset / 4) * 40, 2); // right
    }
    pxPrint(PX_LABEL, "Edge test", 300, 280, 3);
    pxPrint(PX_LABEL, "Frames 4 px apart. Which is", 300, 320, 2);
    pxPrint(PX_LABEL, "the outermost you can see", 300, 350, 2);
    pxPrint(PX_LABEL, "on all four sides? Tap to exit", 300, 380, 2);
    display.display();
    Serial.println("Edge test: frames at insets 0, 4, 8 ... 40 px. Tap or send x to exit.");
    while (!testShouldStop())
        delay(50);
}

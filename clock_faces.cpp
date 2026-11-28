// Clock faces (design Update 4/5): Normal, LED, Prickar (dot matrix), Rolig,
// Analog and Vifta. Each draws full size on the idle clock, and as a small
// preview on the "VILKEN KLOCKA?" picker.

#include "screens.h"
#include "sun.h"

const char *clockFaceName(uint8_t face)
{
    static const Str NAMES[FACE_COUNT] = {S_CLOCK_FACE_NORMAL, S_CLOCK_FACE_LED,    S_CLOCK_FACE_DOTS,
                                          S_CLOCK_FACE_FUN,    S_CLOCK_FACE_ANALOG, S_CLOCK_FACE_VIFTA};
    return tr(NAMES[face < FACE_COUNT ? face : 0]);
}

static void digitsOf(int h, int m, int d[4])
{
    d[0] = h / 10, d[1] = h % 10, d[2] = m / 10, d[3] = m % 10;
}

// ---- Polygons -----------------------------------------------------------------------

static void fillPolygon(const float (*p)[2], int n, uint16_t color)
{
    for (int i = 1; i + 1 < n; i++)
        gFillTriangle(p[0][0], p[0][1], p[i][0], p[i][1], p[i + 1][0], p[i + 1][1], color);
}

// Faint dashed outline (dash 3, gap 5): unlit LED segments.
static void dashPolygon(const float (*p)[2], int n, uint16_t color)
{
    int step = 0;
    for (int i = 0; i < n; i++)
    {
        float x0 = p[i][0], y0 = p[i][1], x1 = p[(i + 1) % n][0], y1 = p[(i + 1) % n][1];
        int len = (int)sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        for (int k = 0; k < len; k++, step++)
            if (step % 8 < 3)
                gDrawPixel(x0 + (x1 - x0) * k / len, y0 + (y1 - y0) * k / len, color);
    }
}

// ---- LED (seven segments) --------------------------------------------------------------

// Segments a..g as bits 0..6.
static const uint8_t SEGMENTS[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

struct LedGeometry
{
    float w, h, t, gap, spacing, colonW, square;
    bool unlit; // draw unlit segments as a dashed outline
};

static void ledSegment(int seg, float x, float y, const LedGeometry &g, bool lit)
{
    const float t = g.t, ht = t / 2, gp = g.gap;
    float p[6][2];
    bool horizontal = seg == 0 || seg == 3 || seg == 6;
    if (horizontal)
    {
        float yc = seg == 0 ? y + ht : seg == 6 ? y + g.h / 2 : y + g.h - ht;
        float xa = x + ht + gp, xb = x + g.w - ht - gp;
        float q[6][2] = {{xa, yc}, {xa + ht, yc - ht}, {xb - ht, yc - ht}, {xb, yc}, {xb - ht, yc + ht}, {xa + ht, yc + ht}};
        memcpy(p, q, sizeof(p));
    }
    else
    {
        bool right = seg == 1 || seg == 2, upper = seg == 1 || seg == 5;
        float xc = right ? x + g.w - ht : x + ht;
        float ya = upper ? y + ht + gp : y + g.h / 2 + gp, yb = upper ? y + g.h / 2 - gp : y + g.h - ht - gp;
        float q[6][2] = {{xc, ya}, {xc + ht, ya + ht}, {xc + ht, yb - ht}, {xc, yb}, {xc - ht, yb - ht}, {xc - ht, ya + ht}};
        memcpy(p, q, sizeof(p));
    }
    if (lit)
        fillPolygon(p, 6, BLACK);
    else if (g.unlit)
        dashPolygon(p, 6, BLACK);
}

static void ledTime(float x, float y, int h, int m, const LedGeometry &g)
{
    if (layoutOn())
    {
        LayoutOff off;
        ledTime(lay(lroundf(x)), lay(lroundf(y)), h, m, g);
        return;
    }
    int d[4];
    digitsOf(h, m, d);
    for (int i = 0; i < 4; i++)
    {
        for (int seg = 0; seg < 7; seg++)
            ledSegment(seg, x, y, g, SEGMENTS[d[i]] & (1 << seg));
        x += g.w + g.spacing;
        if (i == 1)
        {
            // Colon: two squares at 30% and 66% of the height.
            float cx = x + g.colonW / 2;
            fillRectF(cx - g.square / 2, y + g.h * 0.30f - g.square / 2, g.square, g.square, BLACK);
            fillRectF(cx - g.square / 2, y + g.h * 0.66f - g.square / 2, g.square, g.square, BLACK);
            x += g.colonW + g.spacing;
        }
    }
}

// ---- Prickar (5x7 dot matrix) ---------------------------------------------------------------

static const uint8_t DOT_DIGITS[10][7] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
};

static void dotColumn(float x, float y, uint8_t rowsLit, float pitch, float rLit, float rUnlit)
{
    for (int r = 0; r < 7; r++)
    {
        float cx = x + pitch / 2, cy = y + r * pitch + pitch / 2;
        if (rowsLit & (1 << r))
            gFillCircle(cx, cy, rLit, BLACK);
        else if (rUnlit >= 1)
            gFillCircle(cx, cy, rUnlit, BLACK);
        else if (rUnlit > 0)
            gDrawPixel(cx, cy, BLACK);
    }
}

static void dotTime(float x, float y, int h, int m, float pitch, float rLit, float rUnlit, float charGap)
{
    if (layoutOn())
    {
        LayoutOff off;
        dotTime(lay(lroundf(x)), lay(lroundf(y)), h, m, pitch, rLit, rUnlit, charGap);
        return;
    }
    int d[4];
    digitsOf(h, m, d);
    for (int i = 0; i < 4; i++)
    {
        for (int col = 0; col < 5; col++)
        {
            uint8_t rows = 0;
            for (int r = 0; r < 7; r++)
                if (DOT_DIGITS[d[i]][r] & (0x10 >> col))
                    rows |= 1 << r;
            dotColumn(x + col * pitch, y, rows, pitch, rLit, rUnlit);
        }
        x += 5 * pitch + charGap;
        if (i == 1)
        {
            dotColumn(x, y, (1 << 2) | (1 << 4), pitch, rLit, rUnlit); // colon: rows 2 and 4
            x += pitch + charGap;
        }
    }
}

// ---- Rolig (outlined, bouncing digits) ------------------------------------------------------

static void funTime(int16_t cx, int16_t baseline, int h, int m, const BigFont &font, int16_t outline, int16_t shadow,
                    const int16_t bounce[4], int16_t colonR)
{
    int d[4];
    digitsOf(h, m, d);
    char s[4][2];
    int16_t adv[4], total = 0;
    for (int i = 0; i < 4; i++)
    {
        s[i][0] = '0' + d[i], s[i][1] = 0;
        adv[i] = font.glyphs[d[i] + '0' - font.first].xAdvance;
        total += adv[i];
    }
    int16_t colonW = colonR * 3;
    total += colonW;
    int16_t x = cx - total / 2;
    int16_t capH = font.glyphs['0' - font.first].h;
    for (int i = 0; i < 4; i++)
    {
        int16_t base = baseline + bounce[i];
        // Shadow, then the outline (the digit stamped around a circle), then white.
        for (int ring = outline; ring > 0; ring -= max(1, outline / 2))
            for (int a = 0; a < 360; a += 30)
            {
                int16_t ox = lroundf(ring * cosf(a * DEG_TO_RAD)), oy = lroundf(ring * sinf(a * DEG_TO_RAD));
                bigPrint(font, s[i], x + ox + shadow, base + oy + shadow, BLACK);
                bigPrint(font, s[i], x + ox, base + oy, BLACK);
            }
        bigPrint(font, s[i], x, base, WHITE);
        x += adv[i];
        if (i == 1)
        {
            gFillCircle(x + colonW / 2, baseline - capH * 0.62f, colonR, BLACK);
            gFillCircle(x + colonW / 2, baseline - capH * 0.18f, colonR, BLACK);
            x += colonW;
        }
    }
}

// ---- Sunrise and sunset ------------------------------------------------------------

// Today's sun times for the set location, recomputed when the date or location changes.
SunTimes todaysSun()
{
    static SunTimes cached;
    static int key = -1;
    static float keyLat = 0, keyLon = 0;
    display.rtc.getRtcData();
    int y = display.rtc.getYear(), m = display.rtc.getMonth(), d = display.rtc.getDay();
    int k = y * 400 + m * 32 + d;
    if (k != key || keyLat != sunLatitude || keyLon != sunLongitude)
    {
        cached = sunTimes(y, m, d, sunLatitude, sunLongitude);
        key = k, keyLat = sunLatitude, keyLon = sunLongitude;
    }
    return cached;
}

// Icons on the hour circle at the real times; hidden when there's no such event today.
static void drawSunIcons(int16_t cx, int16_t cy, int16_t radius, int16_t size)
{
    SunTimes s = todaysSun();
    for (int i = 0; i < 2; i++)
    {
        bool rise = i == 0;
        if (rise ? !s.hasRise : !s.hasSet)
            continue;
        int minute = rise ? s.riseMinute : s.setMinute;
        float a = ((minute / 60 % 12) + (minute % 60) / 60.0f) * 30 * DEG_TO_RAD;
        iconSunEvent(cx + radius * sinf(a), cy - radius * cosf(a), size, rise, BLACK);
    }
}

// ---- Vifta (the parent's arms are the hands) -------------------------------------------------

static inline bool bitAt(const uint8_t *p, int w, int x, int y)
{
    return pgm_read_byte(p + y * ((w + 7) / 8) + x / 8) & (0x80 >> (x & 7));
}

// An upright sprite rotated clockwise by deg around its pivot, placed with the pivot at (cx, cy).
static void drawArm(const ArmSprite &a, int cx, int cy, float deg)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArm(a, lay(cx), lay(cy), deg);
        return;
    }
    if (!a.mask)
    {
        // Without art/: a plain thick hand.
        float r = (a.h - (a.h - a.pivotY)) * 0.75f, rad = (deg - 90) * DEG_TO_RAD;
        fillThickLine(cx, cy, cx + r * cosf(rad), cy + r * sinf(rad), 14, BLACK);
        return;
    }
    const float rad = deg * DEG_TO_RAD, c = cosf(rad), s = sinf(rad);
    for (int dy = -a.radius; dy <= a.radius; dy++)
        for (int dx = -a.radius; dx <= a.radius; dx++)
        {
            const int sx = lroundf(c * dx + s * dy) + a.pivotX; // inverse rotation into sprite space
            const int sy = lroundf(-s * dx + c * dy) + a.pivotY;
            if (sx < 0 || sy < 0 || sx >= a.w || sy >= a.h || !bitAt(a.mask, a.w, sx, sy))
                continue;
            gDrawPixel(cx + dx, cy + dy, bitAt(a.ink, a.w, sx, sy) ? BLACK : WHITE);
        }
}

static void viftaFace(int h, int m)
{
    const int16_t cx = 300, cy = 316, r = 196; // no outer ring (design Update 9)
    for (int i = 0; i < 60; i++)
    {
        bool hourTick = i % 5 == 0;
        float a = (i * 6 - 90) * DEG_TO_RAD, r0 = r - (hourTick ? 22 : 12), r1 = r - 6;
        fillThickLine(cx + r0 * cosf(a), cy + r0 * sinf(a), cx + r1 * cosf(a), cy + r1 * sinf(a), hourTick ? 6 : 2,
                      BLACK);
    }
    display.setFont(&FreeSansBold24pt8b);
    for (int n = 1; n <= 12; n++)
    {
        float a = (n * 30 - 90) * DEG_TO_RAD;
        char num[3];
        snprintf(num, sizeof(num), "%d", n);
        printCentered(num, cx + 160 * cosf(a), cy + 160 * sinf(a) + 17);
    }
    drawSunIcons(cx, cy, 112, 44); // under the arms
    drawArm(ARM_HOUR, cx, cy, (h % 12 + m / 60.0f) * 30);
    drawArm(ARM_MINUTE, cx, cy, m * 6.0f);
    ArtId head = alarmEnabled ? ART_VIFTA_HEAD_ON : ART_VIFTA_HEAD_OFF;
    drawArtOpaque(head, 254, 256, BLACK, WHITE); // on top of the sleeves
    addTarget(T_ALARM_CARD, 254, 256, 93, 112); // tap the head: set the alarm
}

// ---- Drawing --------------------------------------------------------------------------------

void drawClockFace(uint8_t face, int h, int m)
{
    static const int16_t FUN_BOUNCE[4] = {0, -14, 10, -6};
    switch (face)
    {
    case FACE_LED:
    {
        LedGeometry g = {104, 196, 22, 3, 18, 36, 20, true};
        ledTime(38, 150, h, m, g);
        break;
    }
    case FACE_DOTS:
        dotTime(24, 160, h, m, 24, 10, 1.6f, 12);
        break;
    case FACE_FUN:
        funTime(300, 330, h, m, BigFunDigits, 8, 8, FUN_BOUNCE, 17);
        break;
    case FACE_ANALOG:
        drawDialFace(300, 262, 156, true);
        drawSunIcons(300, 262, 66, 40);
        drawDialHands(300, 262, 156, h, m);
        break;
    case FACE_VIFTA:
        viftaFace(h, m);
        break;
    default:
    {
        char t[8];
        snprintf(t, sizeof(t), "%02d:%02d", h, m);
        bigPrintCentered(BigClockDigits, t, 300, 332, BLACK);
        break;
    }
    }
}

// Preview inside a picker card at (x, y), 264 wide; the name goes below it.
void drawClockFacePreview(uint8_t face, int16_t x, int16_t y)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawClockFacePreview(face, lay(x), lay(y));
        return;
    }
    static const int16_t FUN_BOUNCE[4] = {0, -5, 4, -2};
    int16_t cx = x + 132;
    switch (face)
    {
    case FACE_LED:
    {
        LedGeometry g = {44, 76, 10, 2, 10, 18, 8, false};
        ledTime(cx - 117, y + 16, 7, 0, g);
        break;
    }
    case FACE_DOTS:
        dotTime(cx - 103, y + 18, 7, 0, 9, 4, 0, 4);
        break;
    case FACE_FUN:
        funTime(cx, y + 82, 7, 0, BigBold48, 3, 3, FUN_BOUNCE, 6);
        break;
    case FACE_ANALOG:
        drawDial(cx, y + 54, 44, 7, 0, false);
        break;
    case FACE_VIFTA:
        drawArt(ART_VIFTA_PREVIEW, x + 82, y + 2, BLACK);
        break;
    default:
        bigPrintCentered(BigBold48, "07:00", cx, y + 84, BLACK);
        break;
    }
}

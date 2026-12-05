#include "ui.h"

#include "app.h"

// ---- Tap targets -------------------------------------------------------------

static const int MAX_TARGETS = 64; // the Wi-Fi keyboard alone has about 40
static Target targets[MAX_TARGETS];
static int targetCount = 0;

// ---- Padding (see app.h) -------------------------------------------------------------

static int layoutOffDepth = 0;
LayoutOff::LayoutOff() { layoutOffDepth++; }
LayoutOff::~LayoutOff() { layoutOffDepth--; }
bool layoutOn() { return layoutOffDepth == 0; }

int16_t lay(int16_t v)
{
    const int16_t from = LAYOUT_MARGIN;
    if (v <= 0 || v >= 600)
        return v;
    return (int16_t)lroundf(SAFE_MARGIN + (v - from) * (600.0f - 2 * SAFE_MARGIN) / (600.0f - 2 * from));
}

int16_t layLen(int16_t v, int16_t len)
{
    if (len < 100 && len > -100)
        return len;
    return lay(v + len) - lay(v);
}

// A radius: big ones shrink with the layout, small ones keep their size.
int16_t layR(int16_t r)
{
    return r < 50 ? r : (int16_t)lroundf(r * (600.0f - 2 * SAFE_MARGIN) / (600.0f - 2 * LAYOUT_MARGIN));
}

// GFX shapes that move with the padding (for screens that draw them directly).
void gFillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t c)
{
    if (layoutOn())
        cx = lay(cx), cy = lay(cy), r = layR(r);
    display.fillCircle(cx, cy, r, c);
}

void gDrawCircle(int16_t cx, int16_t cy, int16_t r, uint16_t c)
{
    if (layoutOn())
        cx = lay(cx), cy = lay(cy), r = layR(r);
    display.drawCircle(cx, cy, r, c);
}

void gFillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t c)
{
    if (layoutOn())
        x0 = lay(x0), y0 = lay(y0), x1 = lay(x1), y1 = lay(y1), x2 = lay(x2), y2 = lay(y2);
    display.fillTriangle(x0, y0, x1, y1, x2, y2, c);
}

void gDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c)
{
    if (layoutOn())
        w = layLen(x, w), h = layLen(y, h), x = lay(x), y = lay(y);
    display.drawRoundRect(x, y, w, h, r, c);
}

void gDrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c)
{
    if (layoutOn())
        w = layLen(x, w), h = layLen(y, h), x = lay(x), y = lay(y);
    display.drawRect(x, y, w, h, c);
}

void gDrawPixel(int16_t x, int16_t y, uint16_t c)
{
    if (layoutOn())
        x = lay(x), y = lay(y);
    display.drawPixel(x, y, c);
}

void gDrawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c)
{
    if (layoutOn())
        w = layLen(x, w), x = lay(x), y = lay(y);
    display.drawFastHLine(x, y, w, c);
}

void clearTargets()
{
    targetCount = 0;
}

void addTarget(uint8_t id, int16_t x, int16_t y, int16_t w, int16_t h, bool repeat)
{
    if (layoutOn())
    {
        LayoutOff off;
        addTarget(id, lay(x), lay(y), layLen(x, w), layLen(y, h), repeat);
        return;
    }
    if (targetCount < MAX_TARGETS)
        targets[targetCount++] = {x, y, w, h, id, repeat};
    else
        Serial.printf("WARN too many tap targets: %d dropped\n", id);
}

static int distanceTo(const Target &t, int x, int y)
{
    int dx = x < t.x ? t.x - x : (x >= t.x + t.w ? x - (t.x + t.w - 1) : 0);
    int dy = y < t.y ? t.y - y : (y >= t.y + t.h ? y - (t.y + t.h - 1) : 0);
    return dx > dy ? dx : dy;
}

const Target *targetAt(int16_t x, int16_t y, int16_t slop)
{
    const Target *best = nullptr;
    int bestDistance = 1 << 30;
    for (int i = 0; i < targetCount; i++)
    {
        int d = distanceTo(targets[i], x, y);
        if (d <= slop && d < bestDistance)
        {
            best = &targets[i];
            bestDistance = d;
        }
    }
    return best;
}

const Target *findTarget(uint8_t id)
{
    for (int i = 0; i < targetCount; i++)
        if (targets[i].id == id)
            return &targets[i];
    return nullptr;
}

void drawPressed(const Target &t, uint16_t color)
{
    for (int i = 0; i < 6; i++)
        display.drawRoundRect(t.x - 6 - i, t.y - 6 - i, t.w + 12 + 2 * i, t.h + 12 + 2 * i, 18 + i, color);
}

// ---- Text ---------------------------------------------------------------------

void textLines(const char *text, int16_t x, int16_t baseline, int16_t lineHeight, bool centered)
{
    if (layoutOn())
    {
        LayoutOff off;
        textLines(text, lay(x), lay(baseline), lineHeight, centered);
        return;
    }
    char line[96];
    const char *p = text;
    while (*p)
    {
        const char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : strlen(p);
        if (n > sizeof(line) - 1)
            n = sizeof(line) - 1;
        memcpy(line, p, n);
        line[n] = 0;
        if (centered)
            printCentered(line, x, baseline);
        else
            printLeft(line, x, baseline);
        baseline += lineHeight;
        if (!nl)
            break;
        p = nl + 1;
    }
}

int textWrapped(const char *text, int16_t x, int16_t baseline, int16_t maxWidth, int16_t lineHeight, int maxLines)
{
    if (layoutOn())
    {
        LayoutOff off;
        return textWrapped(text, lay(x), lay(baseline), maxWidth, lineHeight, maxLines);
    }
    char line[128];
    const char *p = text;
    int lines = 0;
    while (*p && lines < maxLines)
    {
        while (*p == ' ')
            p++;
        // Take words while they fit.
        size_t take = 0, best = 0;
        while (true)
        {
            size_t next = take;
            while (p[next] && p[next] != ' ')
                next++;
            if (next >= sizeof(line))
                break;
            snprintf(line, sizeof(line), "%.*s", (int)next, p);
            if (textWidth(line) > (uint16_t)maxWidth && best > 0)
                break;
            best = next;
            if (!p[next])
                break;
            take = next + 1;
        }
        if (best == 0) // a single word wider than the line: put it there anyway
            while (p[best] && p[best] != ' ')
                best++;
        snprintf(line, sizeof(line), "%.*s", (int)best, p);
        printLeft(line, x, baseline + lines * lineHeight);
        lines++;
        p += best;
    }
    return lines;
}

void outlinedText(const char *text, int16_t x, int16_t baseline, bool centered, const GFXfont *font)
{
    if (layoutOn())
    {
        LayoutOff off;
        outlinedText(text, lay(x), lay(baseline), centered, font);
        return;
    }
    display.setFont(font ? font : &PixelTitle);
    display.setTextSize(1);
    if (centered)
        x -= textWidth(text) / 2;
    display.setTextColor(BLACK);
    printLeft(text, x + 5, baseline + 5); // drop shadow
    for (int dy = -3; dy <= 3; dy += 3)
        for (int dx = -3; dx <= 3; dx += 3)
            if (dx || dy)
                printLeft(text, x + dx, baseline + dy); // outline
    display.setTextColor(WHITE);
    printLeft(text, x, baseline);
    display.setTextColor(BLACK);
}

// ---- Shapes -------------------------------------------------------------------

void fillThickLine(float x0, float y0, float x1, float y1, float w, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        fillThickLine(lay(lroundf(x0)), lay(lroundf(y0)), lay(lroundf(x1)), lay(lroundf(y1)), w, color);
        return;
    }
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len >= 0.5f)
    {
        float nx = -dy / len * w / 2, ny = dx / len * w / 2;
        display.fillTriangle(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, color);
        display.fillTriangle(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, color);
    }
    display.fillCircle(x0, y0, w / 2, color);
    display.fillCircle(x1, y1, w / 2, color);
}

// Fast fills (framedump.cpp writes straight into the frame buffer; the
// simulator has no frame buffer of that kind and falls back to GFX).
__attribute__((weak)) bool fastFill(int16_t, int16_t, int16_t, int16_t, uint16_t)
{
    return false;
}

void fillRectF(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        fillRectF(lay(x), lay(y), layLen(x, w), layLen(y, h), color);
        return;
    }
    if (w <= 0 || h <= 0)
        return;
    if (!fastFill(x, y, w, h, color))
        display.fillRect(x, y, w, h, color);
}

__attribute__((weak)) bool fastDither(uint8_t) { return false; }

// A Bayer 4x4 dither over a rectangle: ink where the matrix value < level.
void fillDither(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t level)
{
    if (layoutOn())
    {
        LayoutOff off;
        fillDither(lay(x), lay(y), layLen(x, w), layLen(y, h), level);
        return;
    }
    if (x <= 0 && y <= 0 && w >= 600 && h >= 600 && fastDither(level))
        return;
    static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (int16_t py = y; py < y + h; py++)
        for (int16_t px = x; px < x + w; px++)
            if (BAYER[py & 3][px & 3] < level)
                display.drawPixel(px, py, BLACK);
}

void fillScreenF(uint16_t color)
{
    fillRectF(0, 0, 600, 600, color);
}

// Same shape as GFX's fillRoundRect (its fillCircleHelper corners), drawn with
// the fast fills.
void fillRoundRectF(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        fillRoundRectF(lay(x), lay(y), layLen(x, w), layLen(y, h), r, color);
        return;
    }
    int16_t maxR = (w < h ? w : h) / 2;
    if (r > maxR)
        r = maxR;
    if (r <= 0)
    {
        fillRectF(x, y, w, h, color);
        return;
    }
    fillRectF(x + r, y, w - 2 * r, h, color);
    // fillCircleHelper(x0, y0, r, corners, delta): columns either side of the middle band.
    auto helper = [&](int16_t x0, int16_t y0, uint8_t corners, int16_t delta) {
        int16_t f = 1 - r, ddF_x = 1, ddF_y = -2 * r, px = 0, py = r, xx = px, yy = py;
        delta++;
        while (px < py)
        {
            if (f >= 0)
            {
                py--;
                ddF_y += 2;
                f += ddF_y;
            }
            px++;
            ddF_x += 2;
            f += ddF_x;
            if (px < (py + 1))
            {
                if (corners & 1)
                    fillRectF(x0 + px, y0 - py, 1, 2 * py + delta, color);
                if (corners & 2)
                    fillRectF(x0 - px, y0 - py, 1, 2 * py + delta, color);
            }
            if (py != yy)
            {
                if (corners & 1)
                    fillRectF(x0 + yy, y0 - xx, 1, 2 * xx + delta, color);
                if (corners & 2)
                    fillRectF(x0 - yy, y0 - xx, 1, 2 * xx + delta, color);
                yy = py;
            }
            xx = px;
        }
    };
    helper(x + w - r - 1, y + r, 1, h - 2 * r - 1);
    helper(x + r, y + r, 2, h - 2 * r - 1);
}

// framedump.cpp writes them straight into the frame buffer; this weak one is
// for builds without it (the simulator), which then draw line by line.
__attribute__((weak)) bool fastStripes(int16_t, int16_t, int16_t, int16_t, int16_t, int16_t, uint16_t)
{
    return false;
}

void drawStripes(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t spacing, int16_t width, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawStripes(lay(x0), lay(y0), layLen(x0, w), layLen(y0, h), spacing, width, color);
        return;
    }
    if (fastStripes(x0, y0, w, h, spacing, width, color))
        return;
    // Lines x + y = c, clipped to the rectangle.
    for (int c = x0 + y0; c <= x0 + w + y0 + h; c += spacing)
        for (int k = 0; k < width; k++)
        {
            int cc = c + k;
            int xa = max((int)x0, cc - (y0 + h - 1));
            int xb = min(x0 + w - 1, cc - y0);
            if (xa <= xb)
                display.drawLine(xa, cc - xa, xb, cc - xb, color);
        }
}

void drawCheckBadge(int16_t cx, int16_t cy)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawCheckBadge(lay(cx), lay(cy));
        return;
    }
    display.fillCircle(cx, cy, 27, WHITE);
    display.fillCircle(cx, cy, 24, BLACK);
    iconCheck(cx, cy, 26, WHITE);
}

void drawPanel(int16_t x, int16_t y, int16_t w, int16_t h, bool selected, int16_t shadow, uint16_t fill)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawPanel(lay(x), lay(y), layLen(x, w), layLen(y, h), selected, shadow, fill);
        return;
    }
    const int16_t r = 18, b = selected ? 10 : 5;
    if (shadow)
        fillRoundRectF(x + shadow, y + shadow, w, h, r, BLACK);
    fillRoundRectF(x, y, w, h, r, BLACK);
    fillRoundRectF(x + b, y + b, w - 2 * b, h - 2 * b, max(4, r - b), fill);
    if (selected)
        drawCheckBadge(x + w - 10, y + 10);
}

static int16_t capHeight()
{
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds("H", 0, 0, &x1, &y1, &w, &h);
    return h;
}

void drawPill(int16_t x, int16_t y, int16_t w, int16_t h, const char *text, bool filled)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawPill(lay(x), lay(y), layLen(x, w), layLen(y, h), text, filled);
        return;
    }
    fillRoundRectF(x, y, w, h, h / 2 < 20 ? h / 2 : 20, BLACK);
    if (!filled)
        fillRoundRectF(x + 4, y + 4, w - 8, h - 8, h / 2 < 20 ? h / 2 - 4 : 16, WHITE);
    display.setTextColor(filled ? WHITE : BLACK);
    printCentered(text, x + w / 2, y + h / 2 + capHeight() / 2, w - 8);
    display.setTextColor(BLACK);
}

void drawSpeechBox(int16_t x, int16_t y, int16_t w, int16_t h, int16_t border, int16_t tailX, int16_t tailY)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawSpeechBox(lay(x), lay(y), layLen(x, w), layLen(y, h), border, tailX >= 0 ? lay(tailX) : tailX, tailY >= 0 ? lay(tailY) : tailY);
        return;
    }
    const int16_t r = 14;
    bool tail = tailX >= 0;
    // Tail from the bottom edge near the left corner.
    int16_t bx0 = x + 24, bx1 = x + 60, by = y + h - border;
    if (tail)
        fillThickLine(bx0, by, tailX, tailY, border * 2, BLACK), fillThickLine(bx1, by, tailX, tailY, border * 2, BLACK);
    fillRoundRectF(x, y, w, h, r, BLACK);
    fillRoundRectF(x + border, y + border, w - 2 * border, h - 2 * border, r - 2, WHITE);
    if (tail)
        display.fillTriangle(bx0 + border, by - 1, bx1 - border, by - 1, tailX + (tailX < bx0 ? border : 0),
                             tailY - border * 2, WHITE);
}

void drawBurst(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t fill, uint16_t stroke)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawBurst(lay(cx), lay(cy), layR(rx), layR(ry), fill, stroke);
        return;
    }
    const int N = 28;
    for (int pass = 0; pass < 2; pass++)
    {
        float grow = pass == 0 ? 7 : 0;
        uint16_t color = pass == 0 ? stroke : fill;
        float px = 0, py = 0, fx = 0, fy = 0;
        for (int i = 0; i <= N; i++)
        {
            float a = (i % N) * 2 * PI / N - PI / 2;
            float k = (i % 2) ? 0.8f : 1.0f;
            float x = cx + (rx * k + grow) * cosf(a), y = cy + (ry * k + grow) * sinf(a);
            if (i == 0)
                fx = x, fy = y;
            else
                display.fillTriangle(cx, cy, px, py, x, y, color);
            px = x, py = y;
        }
        (void)fx, (void)fy;
    }
}

void drawDashedCircle(int16_t cx, int16_t cy, int16_t r, int16_t thickness, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawDashedCircle(lay(cx), lay(cy), layR(r), thickness, color);
        return;
    }
    const int DASHES = 24;
    for (int i = 0; i < DASHES; i++)
    {
        float a0 = i * 2 * PI / DASHES, a1 = a0 + PI / DASHES; // dash fills half of each step
        fillThickLine(cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), thickness, color);
    }
}

void drawDashedRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawDashedRoundRect(lay(x), lay(y), layLen(x, w), layLen(y, h), r, color);
        return;
    }
    const int16_t dash = 14, gap = 10, t = 3;
    for (int16_t i = x + r; i < x + w - r; i += dash + gap)
    {
        int16_t len = min((int)dash, x + w - r - i);
        fillRectF(i, y, len, t, color);
        fillRectF(i, y + h - t, len, t, color);
    }
    for (int16_t i = y + r; i < y + h - r; i += dash + gap)
    {
        int16_t len = min((int)dash, y + h - r - i);
        fillRectF(x, i, t, len, color);
        fillRectF(x + w - t, i, t, len, color);
    }
    for (int k = 0; k < t; k++)
    {
        display.drawCircleHelper(x + r, y + r, r - k, 1, color);
        display.drawCircleHelper(x + w - r - 1, y + r, r - k, 2, color);
        display.drawCircleHelper(x + w - r - 1, y + h - r - 1, r - k, 4, color);
        display.drawCircleHelper(x + r, y + h - r - 1, r - k, 8, color);
    }
}

void drawBackButton(int16_t x, int16_t y, bool close)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawBackButton(lay(x), lay(y), close);
        return;
    }
    const int16_t w = 80, h = 76;
    fillRoundRectF(x, y, w, h, 16, BLACK);
    fillRoundRectF(x + 4, y + 4, w - 8, h - 8, 13, WHITE);
    if (close)
    {
        iconClose(x + w / 2, y + h / 2, 28, BLACK);
        return;
    }
    // "<" chevron
    float cx = x + w / 2.0f - 3, cy = y + h / 2.0f;
    fillThickLine(cx + 9, cy - 17, cx - 8, cy, 8, BLACK);
    fillThickLine(cx - 8, cy, cx + 9, cy + 17, 8, BLACK);
}

// ---- Icons --------------------------------------------------------------------

// ---- Icons ---------------------------------------------------------------------
//
// Bitmaps exported from the Figma icon components (art/icons.h, packed into
// art/images_packed.h by tools/packimages.py), one per size
// the screens use. Each icon* function draws the bitmap closest to the asked
// size (within a few px) centred on (cx, cy), or falls back to its own shapes.

#include "art/images_packed.h" // the icons, run-length (tools/packimages.py)
#include "runs.h"

enum IconKind : uint8_t { IK_BELL, IK_SPEAKER, IK_NOTE, IK_SPARKLE, IK_CLOCK, IK_GLOBE, IK_SUN, IK_MOON, IK_CHECK, IK_UP, IK_DOWN, IK_ZZZ, IK_WIFI, IK_WIFI_OFF, IK_PHONE, IK_DOWNLOAD, IK_GEAR, IK_SUNRISE, IK_SUNSET, IK_MENU, IK_RESET, IK_PIN, IK_CLOSE, IK_FORWARD, IK_FACE, IK_BOLT, IK_PALETTE, IK_BUG, IK_BELL_OFF, IK_SHAKE, IK_HAND };

struct IconBitmap
{
    IconKind kind;
    uint8_t size;
    const uint8_t *bits;
};

static const IconBitmap ICON_BITMAPS[] = {
    {IK_MENU, 30, icon_menu_30},
    {IK_MENU, 36, icon_menu_36},
    {IK_RESET, 30, icon_reset_30},
    {IK_RESET, 40, icon_reset_40},
    {IK_PIN, 30, icon_pin_30},
    {IK_CLOSE, 28, icon_close_28},
    {IK_FORWARD, 22, icon_forward_22},
    {IK_FACE, 28, icon_face_28},
    {IK_BOLT, 28, icon_bolt_28},
    {IK_PALETTE, 28, icon_palette_28},
    {IK_BUG, 36, icon_bug_36},
    {IK_BUG, 28, icon_bug_28},
    {IK_SHAKE, 28, icon_shake_28}, // Update 46
    {IK_SHAKE, 30, icon_shake_30},
    {IK_HAND, 28, icon_hand_28},
    {IK_HAND, 30, icon_hand_30},
    {IK_BELL_OFF, 36, icon_bell_off_36},
    {IK_BELL_OFF, 28, icon_bell_off_28},
    {IK_BELL, 28, icon_bell_28},
    {IK_BELL, 32, icon_bell_32},
    {IK_BELL, 36, icon_bell_36},
    {IK_BELL, 46, icon_bell_46},
    {IK_SPEAKER, 28, icon_speaker_28},
    {IK_SPEAKER, 38, icon_speaker_38},
    {IK_NOTE, 28, icon_note_28},
    {IK_NOTE, 38, icon_note_38},
    {IK_NOTE, 40, icon_note_40},
    {IK_SPARKLE, 18, icon_sparkle_18},
    {IK_SPARKLE, 20, icon_sparkle_20},
    {IK_SPARKLE, 28, icon_sparkle_28},
    {IK_SPARKLE, 30, icon_sparkle_30},
    {IK_CLOCK, 28, icon_clock_28},
    {IK_CLOCK, 30, icon_clock_30},
    {IK_CLOCK, 32, icon_clock_32},
    {IK_CLOCK, 40, icon_clock_40},
    {IK_GLOBE, 30, icon_globe_30},
    {IK_SUN, 28, icon_sun_28},
    {IK_MOON, 30, icon_moon_30},
    {IK_MOON, 56, icon_moon_56},
    {IK_CHECK, 26, icon_check_26},
    {IK_CHECK, 30, icon_check_30},
    {IK_CHECK, 44, icon_check_44},
    {IK_UP, 38, icon_up_38},
    {IK_UP, 50, icon_up_50},
    {IK_DOWN, 38, icon_down_38},
    {IK_DOWN, 50, icon_down_50},
    {IK_ZZZ, 26, icon_zzz_26},
    {IK_ZZZ, 44, icon_zzz_44},
    {IK_WIFI, 28, icon_wifi_28},
    {IK_WIFI, 30, icon_wifi_30},
    {IK_WIFI, 80, icon_wifi_80},
    {IK_WIFI_OFF, 28, icon_wifi_off_28},
    {IK_WIFI_OFF, 38, icon_wifi_off_38},
    {IK_WIFI_OFF, 80, icon_wifi_off_80},
    {IK_PHONE, 38, icon_phone_38},
    {IK_PHONE, 44, icon_phone_44},
    {IK_DOWNLOAD, 30, icon_download_30},
    {IK_DOWNLOAD, 38, icon_download_38},
    {IK_DOWNLOAD, 54, icon_download_54},
    {IK_GEAR, 28, icon_gear_28},
    {IK_GEAR, 30, icon_gear_30},
    {IK_GEAR, 46, icon_gear_46},
    {IK_SUNRISE, 34, icon_sunrise_34},
    {IK_SUNRISE, 40, icon_sunrise_40},
    {IK_SUNRISE, 44, icon_sunrise_44},
    {IK_SUNSET, 34, icon_sunset_34},
    {IK_SUNSET, 40, icon_sunset_40},
    {IK_SUNSET, 44, icon_sunset_44},
};

static bool drawIconBitmap(IconKind kind, int16_t cx, int16_t cy, int16_t size, uint16_t color)
{
    const IconBitmap *best = nullptr;
    for (const IconBitmap &b : ICON_BITMAPS)
        if (b.kind == kind && abs(b.size - size) <= 4 && (!best || abs(b.size - size) < abs(best->size - size)))
            best = &b;
    if (!best)
        return false;
    drawRuns(best->bits, best->size, best->size, cx - best->size / 2, cy - best->size / 2, 1, -1, color);
    return true;
}

// The settings button on the clock (Update 18): three bars.
void iconMenu(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconMenu(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_MENU, cx, cy, s, color))
        return;
    int16_t w = s, t = max(3, s / 8);
    for (int i = -1; i <= 1; i++)
        fillRoundRectF(cx - w / 2, cy + i * s / 3 - t / 2, w, t, t / 2, color);
}

// Factory reset: a counter-clockwise arrow (Update 18); the gear if there's no bitmap.
void iconReset(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconReset(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_RESET, cx, cy, s, color))
        return;
    iconGear(cx, cy, s, color);
}

// A place (System -> Plats, Update 19): a map pin; the globe if there's no bitmap.
void iconPin(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconPin(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_PIN, cx, cy, s, color))
        return;
    iconGlobe(cx, cy, s, color);
}

// Close (the settings menu's corner button, Update 27): an X.
void iconClose(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconClose(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_CLOSE, cx, cy, s, color))
        return;
    float h = s * 0.32f;
    fillThickLine(cx - h, cy - h, cx + h, cy + h, max(3, s / 4), color);
    fillThickLine(cx - h, cy + h, cx + h, cy - h, max(3, s / 4), color);
}

// Forward chevron (the System rows, Update 28).
void iconForward(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconForward(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_FORWARD, cx, cy, s, color))
        return;
    fillThickLine(cx - s / 4, cy - s / 2 + 3, cx + s / 4, cy, 6, color);
    fillThickLine(cx + s / 4, cy, cx - s / 4, cy + s / 2 - 3, 6, color);
}

// A face (the "Vem väcker?" tile, Update 25).
void iconFace(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconFace(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_FACE, cx, cy, s, color))
        return;
    display.drawCircle(cx, cy, s / 2, color);
}

// Tile icons (Update 35): a lightning bolt (Hur vild?) and a paint palette (Utseende).
void iconBolt(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconBolt(lay(cx), lay(cy), s, color);
        return;
    }
    if (!drawIconBitmap(IK_BOLT, cx, cy, s, color))
        iconSparkle(cx, cy, s, color);
}

void iconPalette(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconPalette(lay(cx), lay(cy), s, color);
        return;
    }
    if (!drawIconBitmap(IK_PALETTE, cx, cy, s, color))
        iconClock(cx, cy, s, color);
}

// Developer mode (the home screen's developer-tools button): a bug (icon_bug_*);
// the drawn one is only a fallback.
// The alarm-off bell: the bell with a slash cut out of it (the user's Icon/bell-off).
void iconBellOff(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconBellOff(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_BELL_OFF, cx, cy, s, color))
        return;
    iconBell(cx, cy, s, color); // no bitmap at this size: the bell, crossed out
    float h = s / 2.0f;
    fillThickLine(cx - h, cy - h, cx + h, cy + h, 4, color);
}

void iconBug(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconBug(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_BUG, cx, cy, s, color))
        return;
    float u = s / 36.0f, t = max(2.0f, 3 * u);
    // Legs (three a side) and antennae, then the body and head on top.
    for (int i = -1; i <= 1; i++)
    {
        float y = cy + 4 * u + i * 8 * u;
        fillThickLine(cx - 9 * u, y, cx - 17 * u, y + i * 4 * u + 2 * u, t, color);
        fillThickLine(cx + 9 * u, y, cx + 17 * u, y + i * 4 * u + 2 * u, t, color);
    }
    fillThickLine(cx - 3 * u, cy - 11 * u, cx - 8 * u, cy - 17 * u, t, color);
    fillThickLine(cx + 3 * u, cy - 11 * u, cx + 8 * u, cy - 17 * u, t, color);
    display.fillCircle(cx, cy - 9 * u, 5 * u, color);
    display.fillRoundRect(cx - 9 * u, cy - 5 * u, 18 * u, 22 * u, 9 * u, color);
}

void iconGear(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconGear(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_GEAR, cx, cy, s, color))
        return;
    // A solid gear: 8 square teeth around a disc, with a hole.
    uint16_t paper = color == BLACK ? WHITE : BLACK;
    float body = s * 0.36f, tooth = s * 0.5f, tw = s * 0.2f;
    for (int i = 0; i < 8; i++)
    {
        float a = i * PI / 4, ca = cosf(a), sa = sinf(a);
        // Tooth: a rectangle from the body out to the tip, tw wide.
        float nx = -sa * tw / 2, ny = ca * tw / 2;
        float x0 = cx + ca * body * 0.8f, y0 = cy + sa * body * 0.8f, x1 = cx + ca * tooth, y1 = cy + sa * tooth;
        display.fillTriangle(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, color);
        display.fillTriangle(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, color);
    }
    display.fillCircle(cx, cy, body, color);
    display.fillCircle(cx, cy, s * 0.15f, paper);
}

void iconBell(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconBell(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_BELL, cx, cy, s, color))
        return;
    float r = s * 0.30f;
    display.fillCircle(cx, cy - s * 0.12f, r, color);
    fillRectF(cx - r, cy - s * 0.12f, 2 * r, s * 0.30f, color);
    fillRoundRectF(cx - s * 0.45f, cy + s * 0.15f, s * 0.9f, s * 0.10f, 2, color);
    display.fillCircle(cx, cy + s * 0.34f, s * 0.09f, color);
    display.fillCircle(cx, cy - s * 0.45f, s * 0.06f, color);
}

// Wave for light: an open palm (Icon/hand, design Update 46; 28 and 30 px).
void iconHand(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconHand(lay(cx), lay(cy), s, color);
        return;
    }
    drawIconBitmap(IK_HAND, cx, cy, s, color);
}

// Shake to snooze: a tilted bell between two motion arcs (Icon/shake, design
// Update 46; 28 and 30 px).
void iconShake(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconShake(lay(cx), lay(cy), s, color);
        return;
    }
    drawIconBitmap(IK_SHAKE, cx, cy, s, color);
}

void iconNote(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconNote(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_NOTE, cx, cy, s, color))
        return;
    float hr = s * 0.15f, t = max(3.0f, s * 0.09f);
    float lx = cx - s * 0.25f, rx = cx + s * 0.25f, by = cy + s * 0.30f, ty = cy - s * 0.38f;
    display.fillCircle(lx - hr + t / 2, by, hr, color);
    display.fillCircle(rx - hr + t / 2, by - s * 0.06f, hr, color);
    fillRectF(lx, ty, t, by - ty, color);
    fillRectF(rx, ty - s * 0.06f, t, by - ty, color);
    fillThickLine(lx, ty, rx + t / 2, ty - s * 0.06f, t * 1.4f, color);
}

void iconSpeaker(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconSpeaker(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_SPEAKER, cx, cy, s, color))
        return;
    float x0 = cx - s * 0.45f;
    fillRectF(x0, cy - s * 0.14f, s * 0.2f, s * 0.28f, color);
    display.fillTriangle(x0 + s * 0.1f, cy, x0 + s * 0.45f, cy - s * 0.38f, x0 + s * 0.45f, cy + s * 0.38f, color);
    for (int w = 1; w <= 2; w++)
    {
        float r = s * (0.12f + 0.16f * w);
        float ax = cx + s * 0.02f;
        for (int deg = -45; deg <= 45; deg += 9)
        {
            float a0 = deg * DEG_TO_RAD, a1 = (deg + 9) * DEG_TO_RAD;
            if (deg + 9 > 45)
                break;
            fillThickLine(ax + r * cosf(a0), cy + r * sinf(a0), ax + r * cosf(a1), cy + r * sinf(a1),
                          max(3.0f, s * 0.08f), color);
        }
    }
}

void iconSparkle(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconSparkle(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_SPARKLE, cx, cy, s, color))
        return;
    float r = s / 2.0f, n = s * 0.10f;
    display.fillTriangle(cx, cy - r, cx - n, cy, cx + n, cy, color);
    display.fillTriangle(cx, cy + r, cx - n, cy, cx + n, cy, color);
    display.fillTriangle(cx - r, cy, cx, cy - n, cx, cy + n, color);
    display.fillTriangle(cx + r, cy, cx, cy - n, cx, cy + n, color);
}

void iconClock(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconClock(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_CLOCK, cx, cy, s, color))
        return;
    float r = s * 0.45f, t = max(3.0f, s * 0.08f);
    for (int i = 0; i < t; i++)
        display.drawCircle(cx, cy, r - i, color);
    fillThickLine(cx, cy, cx, cy - r * 0.6f, t, color);
    fillThickLine(cx, cy, cx + r * 0.45f, cy + r * 0.2f, t, color);
}

void iconGlobe(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconGlobe(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_GLOBE, cx, cy, s, color))
        return;
    float r = s * 0.45f;
    int t = max(3, s / 14);
    for (int i = 0; i < t; i++)
    {
        display.drawCircle(cx, cy, r - i, color);
        display.drawElipse(r * 0.45f - i, r - i, cx, cy, color);
    }
    fillRectF(cx - r, cy - t / 2, 2 * r, t, color);
    fillRectF(cx - r * 0.85f, cy - r * 0.45f, 1.7f * r, t - 1, color);
    fillRectF(cx - r * 0.85f, cy + r * 0.45f, 1.7f * r, t - 1, color);
}

void iconSun(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconSun(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_SUN, cx, cy, s, color))
        return;
    display.fillCircle(cx, cy, s * 0.24f, color);
    for (int i = 0; i < 8; i++)
    {
        float a = i * PI / 4;
        fillThickLine(cx + s * 0.34f * cosf(a), cy + s * 0.34f * sinf(a), cx + s * 0.48f * cosf(a),
                      cy + s * 0.48f * sinf(a), max(3.0f, s * 0.08f), color);
    }
}

void iconMoon(int16_t cx, int16_t cy, int16_t s, uint16_t color, uint16_t background)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconMoon(lay(cx), lay(cy), s, color, background);
        return;
    }
    if (drawIconBitmap(IK_MOON, cx, cy, s, color))
        return;
    display.fillCircle(cx, cy, s * 0.45f, color);
    display.fillCircle(cx + s * 0.22f, cy - s * 0.16f, s * 0.38f, background);
}

void iconCheck(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconCheck(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_CHECK, cx, cy, s, color))
        return;
    float t = max(4.0f, s * 0.16f);
    fillThickLine(cx - s * 0.36f, cy, cx - s * 0.10f, cy + s * 0.26f, t, color);
    fillThickLine(cx - s * 0.10f, cy + s * 0.26f, cx + s * 0.38f, cy - s * 0.26f, t, color);
}

void iconChevron(int16_t cx, int16_t cy, int16_t s, bool up, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconChevron(lay(cx), lay(cy), s, up, color);
        return;
    }
    if (drawIconBitmap(up ? IK_UP : IK_DOWN, cx, cy, s, color))
        return;
    float t = max(5.0f, s * 0.18f), hw = s * 0.42f, hh = s * 0.22f;
    if (up)
    {
        fillThickLine(cx - hw, cy + hh, cx, cy - hh, t, color);
        fillThickLine(cx, cy - hh, cx + hw, cy + hh, t, color);
    }
    else
    {
        fillThickLine(cx - hw, cy - hh, cx, cy + hh, t, color);
        fillThickLine(cx, cy + hh, cx + hw, cy - hh, t, color);
    }
}

void iconZzz(int16_t x, int16_t y, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconZzz(lay(x), lay(y), s, color);
        return;
    }
    if (drawIconBitmap(IK_ZZZ, x + s * 0.85f, y - s * 0.1f, s, color))
        return;
    // Three Zs, each bigger and higher: s is the biggest Z's height.
    for (int i = 0; i < 3; i++)
    {
        float h = s * (0.5f + 0.25f * i), w = h * 0.8f, t = max(3.0f, h * 0.18f);
        float zx = x + i * s * 0.45f, zy = y - i * s * 0.35f;
        fillThickLine(zx, zy, zx + w, zy, t, color);
        fillThickLine(zx + w, zy, zx, zy + h, t, color);
        fillThickLine(zx, zy + h, zx + w, zy + h, t, color);
    }
}

void iconWifi(int16_t cx, int16_t cy, int16_t s, uint16_t color, bool crossed)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconWifi(lay(cx), lay(cy), s, color, crossed);
        return;
    }
    if (drawIconBitmap(crossed ? IK_WIFI_OFF : IK_WIFI, cx, cy, s, color))
        return;
    uint16_t paper = color == BLACK ? WHITE : BLACK;
    float bx = cx, by = cy + s * 0.30f, t = max(3.0f, s * 0.09f);
    display.fillCircle(bx, by, s * 0.08f, color);
    for (int k = 1; k <= 3; k++)
    {
        float r = s * (0.08f + 0.2f * k);
        for (int deg = -135; deg < -45; deg += 9)
        {
            float a0 = deg * DEG_TO_RAD, a1 = (deg + 9) * DEG_TO_RAD;
            fillThickLine(bx + r * cosf(a0), by + r * sinf(a0), bx + r * cosf(a1), by + r * sinf(a1), t, color);
        }
    }
    if (crossed)
    {
        fillThickLine(cx - s * 0.38f, cy - s * 0.42f, cx + s * 0.38f, cy + s * 0.42f, t * 2.4f, paper);
        fillThickLine(cx - s * 0.38f, cy - s * 0.42f, cx + s * 0.38f, cy + s * 0.42f, t, color);
    }
}

void iconPhone(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconPhone(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_PHONE, cx, cy, s, color))
        return;
    uint16_t paper = color == BLACK ? WHITE : BLACK;
    int16_t w = s * 0.52f, h = s * 0.9f, t = max(3, s / 12);
    fillRoundRectF(cx - w / 2, cy - h / 2, w, h, s / 8, color);
    fillRoundRectF(cx - w / 2 + t, cy - h / 2 + t, w - 2 * t, h - 2 * t, s / 10, paper);
    fillRoundRectF(cx - w / 5, cy + h / 2 - t - s / 8, 2 * w / 5, t, t / 2, color);
}

void iconDownload(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconDownload(lay(cx), lay(cy), s, color);
        return;
    }
    if (drawIconBitmap(IK_DOWNLOAD, cx, cy, s, color))
        return;
    float t = max(4.0f, s * 0.1f);
    fillThickLine(cx, cy - s * 0.42f, cx, cy + s * 0.12f, t, color);
    fillThickLine(cx - s * 0.24f, cy - s * 0.10f, cx, cy + s * 0.14f, t, color);
    fillThickLine(cx + s * 0.24f, cy - s * 0.10f, cx, cy + s * 0.14f, t, color);
    fillThickLine(cx - s * 0.42f, cy + s * 0.10f, cx - s * 0.42f, cy + s * 0.40f, t, color);
    fillThickLine(cx - s * 0.42f, cy + s * 0.40f, cx + s * 0.42f, cy + s * 0.40f, t, color);
    fillThickLine(cx + s * 0.42f, cy + s * 0.40f, cx + s * 0.42f, cy + s * 0.10f, t, color);
}

void iconSunEvent(int16_t cx, int16_t cy, int16_t size, bool rise, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        iconSunEvent(lay(cx), lay(cy), size, rise, color);
        return;
    }
    if (drawIconBitmap(rise ? IK_SUNRISE : IK_SUNSET, cx, cy, size, color))
        return;
    // Drawn on a 64-unit grid with 5-unit round strokes (design Update 9).
    const float k = size / 64.0f, x0 = cx - size / 2.0f, y0 = cy - size / 2.0f, t = max(2.0f, 5 * k);
    auto line = [&](float ax, float ay, float bx, float by) {
        fillThickLine(x0 + ax * k, y0 + ay * k, x0 + bx * k, y0 + by * k, t, color);
    };
    line(6, 50, 58, 50); // horizon
    for (int d = 0; d < 180; d += 15) // half sun, radius 15 around (32, 50)
    {
        float a0 = d * DEG_TO_RAD, a1 = (d + 15) * DEG_TO_RAD;
        line(32 - 15 * cosf(a0), 50 - 15 * sinf(a0), 32 - 15 * cosf(a1), 50 - 15 * sinf(a1));
    }
    line(9, 34, 14, 37); // rays
    line(55, 34, 50, 37);
    line(20, 24, 23, 29);
    line(44, 24, 41, 29);
    line(32, 4, 32, 22); // arrow
    if (rise)
    {
        line(25, 11, 32, 4);
        line(32, 4, 39, 11);
    }
    else
    {
        line(25, 15, 32, 22);
        line(32, 22, 39, 15);
    }
}

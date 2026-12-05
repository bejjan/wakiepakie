#include "ui.h"

#include "app.h"

// ---- Tap targets -------------------------------------------------------------

static const int MAX_TARGETS = 24;
static Target targets[MAX_TARGETS];
static int targetCount = 0;

void clearTargets()
{
    targetCount = 0;
}

void addTarget(uint8_t id, int16_t x, int16_t y, int16_t w, int16_t h, bool repeat)
{
    if (targetCount < MAX_TARGETS)
        targets[targetCount++] = {x, y, w, h, id, repeat};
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

void outlinedText(const char *text, int16_t x, int16_t baseline, bool centered)
{
    display.setFont(&FreeSansBold24pt8b);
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

void drawStripes(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t spacing, int16_t width, uint16_t color)
{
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
    display.fillCircle(cx, cy, 27, WHITE);
    display.fillCircle(cx, cy, 24, BLACK);
    iconCheck(cx, cy, 26, WHITE);
}

void drawPanel(int16_t x, int16_t y, int16_t w, int16_t h, bool selected, int16_t shadow, uint16_t fill)
{
    const int16_t r = 18, b = selected ? 10 : 5;
    if (shadow)
        display.fillRoundRect(x + shadow, y + shadow, w, h, r, BLACK);
    display.fillRoundRect(x, y, w, h, r, BLACK);
    display.fillRoundRect(x + b, y + b, w - 2 * b, h - 2 * b, max(4, r - b), fill);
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
    display.fillRoundRect(x, y, w, h, h / 2 < 20 ? h / 2 : 20, BLACK);
    if (!filled)
        display.fillRoundRect(x + 4, y + 4, w - 8, h - 8, h / 2 < 20 ? h / 2 - 4 : 16, WHITE);
    display.setTextColor(filled ? WHITE : BLACK);
    printCentered(text, x + w / 2, y + h / 2 + capHeight() / 2, w - 8);
    display.setTextColor(BLACK);
}

void drawSpeechBox(int16_t x, int16_t y, int16_t w, int16_t h, int16_t border, int16_t tailX, int16_t tailY)
{
    const int16_t r = 14;
    bool tail = tailX >= 0;
    // Tail from the bottom edge near the left corner.
    int16_t bx0 = x + 24, bx1 = x + 60, by = y + h - border;
    if (tail)
        fillThickLine(bx0, by, tailX, tailY, border * 2, BLACK), fillThickLine(bx1, by, tailX, tailY, border * 2, BLACK);
    display.fillRoundRect(x, y, w, h, r, BLACK);
    display.fillRoundRect(x + border, y + border, w - 2 * border, h - 2 * border, r - 2, WHITE);
    if (tail)
        display.fillTriangle(bx0 + border, by - 1, bx1 - border, by - 1, tailX + (tailX < bx0 ? border : 0),
                             tailY - border * 2, WHITE);
}

void drawBurst(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t fill, uint16_t stroke)
{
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
    const int DASHES = 24;
    for (int i = 0; i < DASHES; i++)
    {
        float a0 = i * 2 * PI / DASHES, a1 = a0 + PI / DASHES; // dash fills half of each step
        fillThickLine(cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), thickness, color);
    }
}

void drawDashedRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color)
{
    const int16_t dash = 14, gap = 10, t = 3;
    for (int16_t i = x + r; i < x + w - r; i += dash + gap)
    {
        int16_t len = min((int)dash, x + w - r - i);
        display.fillRect(i, y, len, t, color);
        display.fillRect(i, y + h - t, len, t, color);
    }
    for (int16_t i = y + r; i < y + h - r; i += dash + gap)
    {
        int16_t len = min((int)dash, y + h - r - i);
        display.fillRect(x, i, t, len, color);
        display.fillRect(x + w - t, i, t, len, color);
    }
    for (int k = 0; k < t; k++)
    {
        display.drawCircleHelper(x + r, y + r, r - k, 1, color);
        display.drawCircleHelper(x + w - r - 1, y + r, r - k, 2, color);
        display.drawCircleHelper(x + w - r - 1, y + h - r - 1, r - k, 4, color);
        display.drawCircleHelper(x + r, y + h - r - 1, r - k, 8, color);
    }
}

void drawBackButton(int16_t x, int16_t y)
{
    const int16_t w = 80, h = 76;
    display.fillRoundRect(x, y, w, h, 16, BLACK);
    display.fillRoundRect(x + 4, y + 4, w - 8, h - 8, 13, WHITE);
    // "<" chevron
    float cx = x + w / 2.0f - 3, cy = y + h / 2.0f;
    fillThickLine(cx + 9, cy - 17, cx - 8, cy, 8, BLACK);
    fillThickLine(cx - 8, cy, cx + 9, cy + 17, 8, BLACK);
}

// ---- Icons --------------------------------------------------------------------

void iconGear(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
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
    float r = s * 0.30f;
    display.fillCircle(cx, cy - s * 0.12f, r, color);
    display.fillRect(cx - r, cy - s * 0.12f, 2 * r, s * 0.30f, color);
    display.fillRoundRect(cx - s * 0.45f, cy + s * 0.15f, s * 0.9f, s * 0.10f, 2, color);
    display.fillCircle(cx, cy + s * 0.34f, s * 0.09f, color);
    display.fillCircle(cx, cy - s * 0.45f, s * 0.06f, color);
}

void iconNote(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    float hr = s * 0.15f, t = max(3.0f, s * 0.09f);
    float lx = cx - s * 0.25f, rx = cx + s * 0.25f, by = cy + s * 0.30f, ty = cy - s * 0.38f;
    display.fillCircle(lx - hr + t / 2, by, hr, color);
    display.fillCircle(rx - hr + t / 2, by - s * 0.06f, hr, color);
    display.fillRect(lx, ty, t, by - ty, color);
    display.fillRect(rx, ty - s * 0.06f, t, by - ty, color);
    fillThickLine(lx, ty, rx + t / 2, ty - s * 0.06f, t * 1.4f, color);
}

void iconSpeaker(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    float x0 = cx - s * 0.45f;
    display.fillRect(x0, cy - s * 0.14f, s * 0.2f, s * 0.28f, color);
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
    float r = s / 2.0f, n = s * 0.10f;
    display.fillTriangle(cx, cy - r, cx - n, cy, cx + n, cy, color);
    display.fillTriangle(cx, cy + r, cx - n, cy, cx + n, cy, color);
    display.fillTriangle(cx - r, cy, cx, cy - n, cx, cy + n, color);
    display.fillTriangle(cx + r, cy, cx, cy - n, cx, cy + n, color);
}

void iconClock(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    float r = s * 0.45f, t = max(3.0f, s * 0.08f);
    for (int i = 0; i < t; i++)
        display.drawCircle(cx, cy, r - i, color);
    fillThickLine(cx, cy, cx, cy - r * 0.6f, t, color);
    fillThickLine(cx, cy, cx + r * 0.45f, cy + r * 0.2f, t, color);
}

void iconGlobe(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    float r = s * 0.45f;
    int t = max(3, s / 14);
    for (int i = 0; i < t; i++)
    {
        display.drawCircle(cx, cy, r - i, color);
        display.drawElipse(r * 0.45f - i, r - i, cx, cy, color);
    }
    display.fillRect(cx - r, cy - t / 2, 2 * r, t, color);
    display.fillRect(cx - r * 0.85f, cy - r * 0.45f, 1.7f * r, t - 1, color);
    display.fillRect(cx - r * 0.85f, cy + r * 0.45f, 1.7f * r, t - 1, color);
}

void iconSun(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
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
    display.fillCircle(cx, cy, s * 0.45f, color);
    display.fillCircle(cx + s * 0.22f, cy - s * 0.16f, s * 0.38f, background);
}

void iconCheck(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
    float t = max(4.0f, s * 0.16f);
    fillThickLine(cx - s * 0.36f, cy, cx - s * 0.10f, cy + s * 0.26f, t, color);
    fillThickLine(cx - s * 0.10f, cy + s * 0.26f, cx + s * 0.38f, cy - s * 0.26f, t, color);
}

void iconChevron(int16_t cx, int16_t cy, int16_t s, bool up, uint16_t color)
{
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
    uint16_t paper = color == BLACK ? WHITE : BLACK;
    int16_t w = s * 0.52f, h = s * 0.9f, t = max(3, s / 12);
    display.fillRoundRect(cx - w / 2, cy - h / 2, w, h, s / 8, color);
    display.fillRoundRect(cx - w / 2 + t, cy - h / 2 + t, w - 2 * t, h - 2 * t, s / 10, paper);
    display.fillRoundRect(cx - w / 5, cy + h / 2 - t - s / 8, 2 * w / 5, t, t / 2, color);
}

void iconDownload(int16_t cx, int16_t cy, int16_t s, uint16_t color)
{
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

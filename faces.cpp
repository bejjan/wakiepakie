#include "faces.h"

#include "app.h"

#if __has_include("art/faces_show.h") && __has_include("art/faces_small.h") && __has_include("art/avatar_alarm.h") && \
    __has_include("art/vifta_heads.h") && __has_include("art/vifta_arms.h") && __has_include("art/vifta_preview.h") && __has_include("art/face_present.h")
#include "art/avatar_alarm.h"
#include "art/face_present.h"
#include "art/faces_show.h"
#include "art/faces_small.h"
#include "art/vifta_arms.h"
#include "art/vifta_heads.h"
#include "art/vifta_preview.h"
#define WAKIE_HAVE_ART 1
#define ART_ENTRY(name, W, H) {name, W, H}
// Sizes and pivots come from the header, so a redrawn sprite can't get out of step.
#define ARM_ENTRY(name, NAME) {name##_mask, name##_ink, NAME##_W, NAME##_H, NAME##_PIVOT_X, NAME##_PIVOT_Y, NAME##_RADIUS}
#else
#define WAKIE_HAVE_ART 0
#define ART_ENTRY(name, W, H) {nullptr, W, H}
#define ARM_ENTRY(name, NAME) {nullptr, nullptr, 35, 160, 17, 147, 150}
#endif

static const Art ARTS[ART_COUNT] = {
    ART_ENTRY(face_psst_300, 300, 300),     ART_ENTRY(face_shout_300, 300, 300),
    ART_ENTRY(face_grimace_300, 300, 300),  ART_ENTRY(face_highfive_300, 300, 300),
    ART_ENTRY(face_asleep_300, 300, 300),   ART_ENTRY(face_thumbsup_300, 300, 300),
    ART_ENTRY(face_scrunch_300, 300, 300),  ART_ENTRY(head_asleep_300, 300, 300),
    ART_ENTRY(head_scrunch_300, 300, 300),  ART_ENTRY(head_asleep_160, 160, 160),
    ART_ENTRY(vol1, 58, 70),                ART_ENTRY(vol2, 72, 86),
    ART_ENTRY(vol3, 85, 102),               ART_ENTRY(vol4, 98, 118),
    ART_ENTRY(vol5, 112, 134),              ART_ENTRY(wild_lugn, 126, 150),
    ART_ENTRY(wild_busig, 125, 150),        ART_ENTRY(wild_vild, 125, 150),
    ART_ENTRY(lang_sv, 108, 130),           ART_ENTRY(lang_en, 108, 130),
    ART_ENTRY(knob_on, 88, 88),             ART_ENTRY(knob_off, 88, 88),
    ART_ENTRY(avatar_alarm_on, 125, 150),   ART_ENTRY(avatar_alarm_off, 126, 150),
    ART_ENTRY(vifta_head_on, 93, 112),      ART_ENTRY(vifta_head_off, 94, 112),
    ART_ENTRY(vifta_head_mini, 33, 40),     ART_ENTRY(vifta_preview, 100, 100),
    ART_ENTRY(face_present, 440, 300),
};

const ArmSprite ARM_HOUR = ARM_ENTRY(arm_hour, ARM_HOUR);
const ArmSprite ARM_MINUTE = ARM_ENTRY(arm_minute, ARM_MINUTE);

const Art &art(ArtId id)
{
    return ARTS[id < ART_COUNT ? id : 0];
}

bool haveArt()
{
    return WAKIE_HAVE_ART;
}

// Without art/: a simple face (head, glasses, mouth) filling w x h at scale s.
static void drawPlaceholder(ArtId id, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t ink, int s)
{
    int16_t W = w * s, H = h * s;
    int16_t cx = x + W / 2, cy = y + H / 2;
    int16_t r = min(W, H) * 2 / 5;
    int16_t t = max(2, r / 18); // line thickness
    for (int i = 0; i < t; i++)
        display.drawCircle(cx, cy, r - i, ink);
    // Glasses
    int16_t er = r / 4, ey = cy - r / 6, ex = r / 2 - r / 12;
    for (int i = 0; i < t; i++)
    {
        display.drawCircle(cx - ex, ey, er - i, ink);
        display.drawCircle(cx + ex, ey, er - i, ink);
    }
    bool asleep = id == ART_FACE_ASLEEP || id == ART_HEAD_ASLEEP_300 || id == ART_HEAD_ASLEEP_160 ||
                  id == ART_WILD_LUGN || id == ART_KNOB_OFF || id == ART_VOL1 || id == ART_AVATAR_OFF ||
                  id == ART_VIFTA_HEAD_OFF;
    if (asleep)
    {
        fillRectF(cx - ex - er / 2, ey, er, t, ink);
        fillRectF(cx + ex - er / 2, ey, er, t, ink);
    }
    else
    {
        display.fillCircle(cx - ex, ey, max(2, er / 3), ink);
        display.fillCircle(cx + ex, ey, max(2, er / 3), ink);
    }
    // Mouth: open for the loud faces, a line otherwise.
    int16_t my = cy + r / 2;
    bool loud = id == ART_FACE_SHOUT || id == ART_FACE_GRIMACE || id == ART_VOL5 || id == ART_VOL4 ||
                id == ART_WILD_VILD;
    if (loud)
        fillRoundRectF(cx - r / 3, my - r / 8, 2 * r / 3, r / 4, r / 10, ink);
    else
        fillRectF(cx - r / 4, my, r / 2, t, ink);
}

static void drawBits(const Art &a, ArtId id, int16_t x, int16_t y, uint16_t ink, int s)
{
    if (!a.bits)
    {
        drawPlaceholder(id, x, y, a.w, a.h, ink, s);
        return;
    }
    const int16_t rowBytes = (a.w + 7) / 8;
    for (int16_t row = 0; row < a.h; row++)
    {
        const uint8_t *line = a.bits + row * rowBytes;
        int16_t runStart = -1;
        for (int16_t col = 0; col <= a.w; col++)
        {
            bool on = col < a.w && (pgm_read_byte(line + col / 8) & (0x80 >> (col & 7)));
            if (on && runStart < 0)
                runStart = col;
            else if (!on && runStart >= 0)
            {
                // Draw each horizontal run of ink as one rectangle.
                fillRectF(x + runStart * s, y + row * s, (col - runStart) * s, s, ink);
                runStart = -1;
            }
        }
    }
}

void drawArt(ArtId id, int16_t x, int16_t y, uint16_t ink)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArt(id, lay(x), lay(y), ink);
        return;
    }
    drawBits(art(id), id, x, y, ink, 1);
}

void drawArtOpaque(ArtId id, int16_t x, int16_t y, uint16_t ink, uint16_t paper)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArtOpaque(id, lay(x), lay(y), ink, paper);
        return;
    }
    const Art &a = art(id);
    if (!a.bits)
    {
        display.fillCircle(x + a.w / 2, y + a.h / 2, min(a.w, a.h) * 2 / 5, paper);
        drawPlaceholder(id, x, y, a.w, a.h, ink, 1);
        return;
    }
    const int w = a.w, h = a.h, rowBytes = (w + 7) / 8;
    auto inkAt = [&](int px, int py) { return pgm_read_byte(a.bits + py * rowBytes + px / 8) & (0x80 >> (px & 7)); };
    // Flood fill the outside, starting from every non-ink pixel on the border.
    uint8_t *outside = (uint8_t *)calloc(w * h, 1);
    uint16_t *queue = (uint16_t *)malloc(w * h * sizeof(uint16_t));
    if (!outside || !queue)
    {
        free(outside);
        free(queue);
        drawArt(id, x, y, ink);
        return;
    }
    int head = 0, tail = 0;
    auto push = [&](int px, int py) {
        if (px < 0 || py < 0 || px >= w || py >= h)
            return;
        int i = py * w + px;
        if (outside[i] || inkAt(px, py))
            return;
        outside[i] = 1;
        queue[tail++] = i;
    };
    for (int px = 0; px < w; px++)
        push(px, 0), push(px, h - 1);
    for (int py = 0; py < h; py++)
        push(0, py), push(w - 1, py);
    while (head < tail)
    {
        int i = queue[head++], px = i % w, py = i / w;
        push(px + 1, py), push(px - 1, py), push(px, py + 1), push(px, py - 1);
    }
    for (int py = 0; py < h; py++)
        for (int px = 0; px < w; px++)
            if (inkAt(px, py))
                display.drawPixel(x + px, y + py, ink);
            else if (!outside[py * w + px])
                display.drawPixel(x + px, y + py, paper);
    free(outside);
    free(queue);
}

void drawArt2x(ArtId id, int16_t x, int16_t y, uint16_t ink)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArt2x(id, lay(x), lay(y), ink);
        return;
    }
    drawBits(art(id), id, x, y, ink, 2);
}

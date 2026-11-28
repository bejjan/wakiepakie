#include "faces.h"

#include "app.h"
#include "sprites.h"

// The G2d picker's mini Vifta (new arms at 10:10 and the neutral head), mask + ink.
#include "art/vifta_preview_v2.h"
static const SpriteImage VIFTA_PREVIEW = {0, 0, VIFTA_PREVIEW_V2_W, VIFTA_PREVIEW_V2_H, vifta_preview_v2_mask,
                                          vifta_preview_v2_ink};

// The arms are the generated Vifta arm set (art/sprites/firmware.json).
const ArmSprite &ARM_HOUR = *(const ArmSprite *)&ARM_IMAGES[VIFTA_HOUR_ARM];
const ArmSprite &ARM_MINUTE = *(const ArmSprite *)&ARM_IMAGES[VIFTA_MINUTE_ARM];
static_assert(sizeof(ArmSprite) == sizeof(ArmImage), "ArmSprite mirrors the generated ArmImage");

// Each role: its box, and what the character shows there (expression, canvas
// divisor, hands). The mapping from the old artwork is in docs/sprites.md.
enum Fit : uint8_t
{
    FIT_CANVAS, // the whole canvas centred in the box (the full-screen faces)
    FIT_BOTTOM, // the visible head bottom-centred in the box (avatars, volume faces)
    FIT_CENTER, // the visible head centred in the box
};

struct Role
{
    int16_t w, h;
    ExpressionId expression;
    uint8_t divisor;
    uint32_t limbs; // LIMBS_DEFAULT: the manifest's hands for that expression
    Fit fit;
};

static const Role ROLES[ART_COUNT] = {
    {300, 300, EXPR_WAVE, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_PSST
    {300, 300, EXPR_LAUGH, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_SHOUT
    {300, 300, EXPR_SHOCKED, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_GRIMACE
    {300, 300, EXPR_WAVE, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_HIGHFIVE
    {300, 300, EXPR_SLEEPING, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_ASLEEP
    {300, 300, EXPR_PUMPED, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_THUMBSUP
    {300, 300, EXPR_TIRED, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_SCRUNCH
    {300, 300, EXPR_COOL, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_FACE_COOL
    {300, 300, EXPR_SLEEPING, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_HEAD_ASLEEP_300
    {300, 300, EXPR_TIRED, 1, LIMBS_DEFAULT, FIT_CANVAS},    // ART_HEAD_SCRUNCH_300
    {160, 160, EXPR_SLEEPING, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_HEAD_ASLEEP_160
    {250, 300, EXPR_THINKING, 1, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_HEAD_THINKING
    {58, 70, EXPR_TIRED, 4, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_VOL1
    {72, 86, EXPR_NEUTRAL, 3, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_VOL2
    {85, 102, EXPR_HAPPY, 3, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_VOL3
    {98, 118, EXPR_LAUGH, 2, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_VOL4
    {112, 134, EXPR_SHOCKED, 2, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_VOL5
    {126, 150, EXPR_HAPPY, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_WILD_LUGN
    {125, 150, EXPR_LAUGH, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_WILD_BUSIG
    {125, 150, EXPR_SHOCKED, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_WILD_VILD
    {108, 130, EXPR_HAPPY, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_LANG_SV
    {108, 130, EXPR_EXCITED, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_LANG_EN
    {88, 88, EXPR_NEUTRAL, 4, LIMBS_DEFAULT, FIT_CENTER},    // ART_KNOB_ON
    {88, 88, EXPR_SLEEPING, 4, LIMBS_DEFAULT, FIT_CENTER},    // ART_KNOB_OFF
    {125, 150, EXPR_NEUTRAL, 2, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_AVATAR_ON
    {126, 150, EXPR_SLEEPING, 2, LIMBS_DEFAULT, FIT_BOTTOM},    // ART_AVATAR_OFF
    {125, 150, EXPR_TIRED, 2, LIMBS_DEFAULT, FIT_BOTTOM},       // ART_AVATAR_DUSK
    {125, 150, EXPR_REFRESHED, 2, LIMBS_DEFAULT, FIT_BOTTOM},   // ART_AVATAR_DAWN
    {93, 112, EXPR_NEUTRAL, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_VIFTA_HEAD_ON
    {94, 112, EXPR_SLEEPING, 2, LIMBS_DEFAULT, FIT_CENTER},    // ART_VIFTA_HEAD_OFF
    {100, 100, EXPR_NEUTRAL, 0, 0, FIT_CANVAS},    // ART_VIFTA_PREVIEW (a bitmap)
    // O1 has no "both hands up" pose: the wave head with its hand, and the same hand mirrored.
    {440, 300, EXPR_WAVE, 1, (1u << LIMB_WAVE_RIGHT) | (1u << LIMB_WAVE_LEFT), FIT_CANVAS},    // ART_FACE_PRESENT
};

const Art &art(ArtId id)
{
    static Art a;
    const Role &r = ROLES[id < ART_COUNT ? id : 0];
    a = {nullptr, r.w, r.h};
    return a;
}

static void drawRole(ArtId id, int16_t x, int16_t y, uint16_t ink, int s)
{
    const Role &r = ROLES[id < ART_COUNT ? id : 0];
    if (id == ART_VIFTA_PREVIEW)
    {
        // Its 100x100 box sits at card (82, 2); the 160x110 preview goes so its pivot
        // (80, 66) lands at card (132, 70), the middle of the card's picture area.
        drawSpriteImage(&VIFTA_PREVIEW, x + (50 - VIFTA_PREVIEW_V2_PIVOT_X) * s, y + (68 - VIFTA_PREVIEW_V2_PIVOT_Y) * s, s,
                        ink == WHITE);
        return;
    }
    // Where the canvas goes: centred in the role's box, or placed so the visible head
    // (the crop) is bottom-centred or centred in it.
    int16_t canvas = SPRITE_CANVAS / r.divisor * s, cx = x + (r.w * s - canvas) / 2, cy = y + (r.h * s - canvas) / 2;
    if (r.fit != FIT_CANVAS)
    {
        uint8_t built = r.divisor;
        const SpriteImage *head = characterHead(character, r.expression, r.divisor, &built);
        if (head)
        {
            int16_t cw = head->w * s, ch = head->h * s;
            cx = x + (r.w * s - cw) / 2 - head->x * s;
            cy = (r.fit == FIT_BOTTOM ? y + r.h * s - ch : y + (r.h * s - ch) / 2) - head->y * s;
        }
    }
    if (id == ART_FACE_PRESENT)
    {
        // Both hands up beside the face: the wave hand and its mirror image, moved out
        // so they hold up the speech bubbles instead of covering the eyes.
        drawCharacter(r.expression, r.divisor, cx, cy, s, ink == WHITE, 0);
        drawHand(LIMB_WAVE_RIGHT, r.divisor, cx, cy, 50 * s, -10 * s, s, ink == WHITE);
        drawHand(LIMB_WAVE_LEFT, r.divisor, cx, cy, -50 * s, -10 * s, s, ink == WHITE);
        return;
    }
    drawCharacter(r.expression, r.divisor, cx, cy, s, ink == WHITE, r.limbs);
}

void drawArt(ArtId id, int16_t x, int16_t y, uint16_t ink)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArt(id, lay(x), lay(y), ink);
        return;
    }
    drawRole(id, x, y, ink, 1);
}

// The sprites are opaque already (white inside the face covers what's under it).
void drawArtOpaque(ArtId id, int16_t x, int16_t y, uint16_t ink, uint16_t)
{
    drawArt(id, x, y, ink);
}

void drawArt2x(ArtId id, int16_t x, int16_t y, uint16_t ink)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawArt2x(id, lay(x), lay(y), ink);
        return;
    }
    drawRole(id, x, y, ink, 2);
}

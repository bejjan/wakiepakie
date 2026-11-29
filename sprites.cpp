#include "sprites.h"

#include "app.h"
#include "runs.h"
#include "art/sprites_data.h"

void drawSpriteImage(const SpriteImage *img, int16_t canvasX, int16_t canvasY, uint8_t zoom, bool inverted)
{
    if (!img)
        return;
    if (layoutOn())
    {
        LayoutOff off; // the canvas moves with the padding; the pixels keep their size
        drawSpriteImage(img, lay(canvasX), lay(canvasY), zoom, inverted);
        return;
    }
    // Each run of transparent, white or black pixels (runs.h) becomes one rectangle.
    drawRuns(img->runs, img->w, img->h, canvasX + img->x * zoom, canvasY + img->y * zoom, zoom,
             inverted ? BLACK : WHITE, inverted ? WHITE : BLACK);
}

static const SpriteImage *nearest(const SpriteImage *const sizes[SPRITE_SCALES], uint8_t divisor, uint8_t *built)
{
    if (divisor < 1)
        divisor = 1;
    if (divisor > SPRITE_SCALES)
        divisor = SPRITE_SCALES;
    // The asked size, else the closest one built (preferring the bigger of two equally close).
    for (int dist = 0; dist < SPRITE_SCALES; dist++)
        for (int sign = -1; sign <= 1; sign += 2)
        {
            int d = divisor + sign * dist;
            if (d >= 1 && d <= SPRITE_SCALES && sizes[d - 1])
            {
                if (built)
                    *built = d;
                return sizes[d - 1];
            }
        }
    return nullptr;
}

const SpriteImage *characterHead(uint8_t ch, ExpressionId e, uint8_t divisor, uint8_t *builtDivisor)
{
    if (ch >= CHARACTER_COUNT || e >= EXPRESSION_COUNT)
        return nullptr;
    const SpriteImage *img = nearest(SPRITE_HEADS[ch][e], divisor, builtDivisor);
    if (builtDivisor && *builtDivisor != divisor)
        Serial.printf("Sprite: %s expression %d not built at 1/%d, using 1/%d\n", CHARACTER_KEYS[ch], e, divisor,
                      *builtDivisor);
    return img;
}

const SpriteImage *characterHand(uint8_t ch, LimbId l, uint8_t divisor, uint8_t *builtDivisor)
{
    if (ch >= CHARACTER_COUNT || l >= LIMB_COUNT)
        return nullptr;
    return nearest(SPRITE_LIMBS[ch][l], divisor, builtDivisor);
}

void drawHand(LimbId l, uint8_t divisor, int16_t canvasX, int16_t canvasY, int16_t dx, int16_t dy, uint8_t zoom,
              bool inverted)
{
    uint8_t built = divisor;
    const SpriteImage *img = characterHand(character, l, divisor, &built);
    if (!img)
        return;
    // A hand built at another size than asked is scaled to match with zoom where it can.
    uint8_t z = zoom * (built > divisor && built % divisor == 0 ? built / divisor : 1);
    drawSpriteImage(img, canvasX + dx, canvasY + dy, z, inverted);
}

void drawCharacter(ExpressionId e, uint8_t divisor, int16_t canvasX, int16_t canvasY, uint8_t zoom, bool inverted,
                   uint32_t limbs)
{
    uint8_t ch = character < CHARACTER_COUNT ? character : 0;
    uint8_t built = divisor;
    const SpriteImage *head = characterHead(ch, e, divisor, &built);
    if (!head)
        return;
    drawSpriteImage(head, canvasX, canvasY, zoom, inverted);
    uint32_t hands = limbs == LIMBS_DEFAULT ? EXPRESSION_LIMBS[ch][e] : limbs;
    for (int l = 0; l < LIMB_COUNT; l++)
        if (hands & (1u << l))
        {
            // Hands only exist at the sizes in firmware.json; leave them out rather than
            // draw them at the wrong size.
            const SpriteImage *hand = characterHand(ch, (LimbId)l, built, nullptr);
            if (hand && SPRITE_LIMBS[ch][l][built - 1])
                drawSpriteImage(hand, canvasX, canvasY, zoom, inverted);
        }
}

// Character sprites (Dad, Moa, ...) and the Vifta arms, built by
// tools/spritegen.py from art/sprites/ into art/sprites_gen.h / sprites_data.h.
// See docs/sprites.md for adding a character, an expression or an arm set.
//
// Each image is a run-length stream (runs.h) of transparent, white and black
// pixels: transparent ones leave the frame alone, opaque ones are drawn black or
// white, so a face covers whatever is under it (an arm passing behind the head).
#pragma once

#include "art/sprites_gen.h"

extern uint8_t character; // the chosen CharacterId (a setting, "Vem väcker?")

// Draws one image with its canvas's top-left at (canvasX, canvasY), each pixel
// zoom x zoom. inverted: black and white swap (for the dark screens).
void drawSpriteImage(const SpriteImage *img, int16_t canvasX, int16_t canvasY, uint8_t zoom = 1, bool inverted = false);

// The head for an expression at canvas size SPRITE_CANVAS / divisor, falling
// back to the nearest size that was built. nullptr if there's none at all.
const SpriteImage *characterHead(uint8_t ch, ExpressionId e, uint8_t divisor, uint8_t *builtDivisor = nullptr);
const SpriteImage *characterHand(uint8_t ch, LimbId l, uint8_t divisor, uint8_t *builtDivisor = nullptr);

// The chosen character's head, then the hands the manifest gives that
// expression (limbs: a LimbId bit mask; LIMBS_DEFAULT = the manifest's). The
// canvas, SPRITE_CANVAS / divisor * zoom px square, goes at (canvasX, canvasY).
const uint32_t LIMBS_DEFAULT = 0xFFFFFFFFu;
void drawCharacter(ExpressionId e, uint8_t divisor, int16_t canvasX, int16_t canvasY, uint8_t zoom = 1,
                   bool inverted = false, uint32_t limbs = LIMBS_DEFAULT);

// One hand on its own, at its place on the canvas moved by (dx, dy): hands can
// be animated without touching the face.
void drawHand(LimbId l, uint8_t divisor, int16_t canvasX, int16_t canvasY, int16_t dx = 0, int16_t dy = 0,
              uint8_t zoom = 1, bool inverted = false);

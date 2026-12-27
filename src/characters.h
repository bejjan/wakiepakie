// Who wakes her ("Vem väcker?"), and the faces they make. The pictures are in art/pixel_v3/, packed
// by tools/pixel3gen.py; docs/sprites.md tells how to add one.
#pragma once

#include <stdint.h>

enum CharacterId : uint8_t
{
    CHAR_DAD,
    CHAR_MOA,
    CHARACTER_COUNT,
};

extern uint8_t character; // the chosen CharacterId (a setting)

// On the clock face (pageHomeHead()).
enum ExpressionId : uint8_t
{
    EXPR_NEUTRAL,
    EXPR_HAPPY,
    EXPR_LAUGH,
    EXPR_EXCITED,
    EXPR_SHOCKED,
    EXPR_SUSPICIOUS,
    EXPR_THINKING,
    EXPR_SLEEPING,
    EXPR_TIRED,
    EXPR_REFRESHED,
};

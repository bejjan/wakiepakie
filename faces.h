// The character artwork, by role: each ArtId is a place in the UI that shows
// the character (the alarm button, the wake-up show, the volume faces...).
// The pictures come from the sprite library (sprites.h): every role names an
// expression and a size, and is drawn for the chosen character (Dad or Moa).
// The Vifta picker preview is a separate mask + ink bitmap from the design.
#pragma once

#include <stdint.h>

enum ArtId : uint8_t
{
    // Full-screen show faces, drawn 2x (a 300 px canvas filling the screen).
    ART_FACE_PSST,     // I1: wave + hand
    ART_FACE_SHOUT,    // I2: laugh
    ART_FACE_GRIMACE,  // I3: shocked (drawn inverted)
    ART_FACE_HIGHFIVE, // I4: wave + hand
    ART_FACE_ASLEEP,   // I5: sleeping
    ART_FACE_THUMBSUP, // I6, O7: pumped + fists
    ART_FACE_SCRUNCH,  // I7: tired
    ART_FACE_COOL,     // E2c "JAG KOMMER!": cool
    // Heads drawn 1x.
    ART_HEAD_ASLEEP_300,  // E3 night: sleeping
    ART_HEAD_SCRUNCH_300, // E4 too early: tired
    ART_HEAD_ASLEEP_160,
    ART_HEAD_THINKING, // O2 "Ska vi använda Wi-Fi?": thinking
    // Small faces.
    ART_VOL_OFF, // G2a: off, low, normal
    ART_VOL_LOW,
    ART_VOL_NORMAL,
    ART_WILD_LUGN,
    ART_WILD_BUSIG,
    ART_WILD_VILD,
    ART_LANG_SV,
    ART_LANG_EN,
    ART_KNOB_ON,
    ART_KNOB_OFF,
    // Idle clock: the avatar that opens the alarm settings.
    ART_AVATAR_ON,
    ART_AVATAR_OFF,
    ART_AVATAR_DUSK, // E5: tired
    ART_AVATAR_DAWN, // E6: refreshed
    // The Vifta clock face.
    ART_VIFTA_HEAD_ON,
    ART_VIFTA_HEAD_OFF,
    ART_VIFTA_PREVIEW,
    ART_FACE_PRESENT, // O1: both hands up, presenting the languages
    ART_COUNT,
};

// The box a role is laid out in (its canvas is centred in it).
struct Art
{
    const uint8_t *bits; // unused (always null): kept so art(id).w / .h read as before
    int16_t w, h;
};

const Art &art(ArtId id);

// The Vifta clock's arms: drawn pointing up, rotated around a pivot. Each has
// a mask plane (what to draw) and an ink plane (black or white).
struct ArmSprite
{
    const uint8_t *runs; // runs.h; unpacked into RAM the first time it's drawn
    int16_t w, h, pivotX, pivotY, radius;
};
extern const ArmSprite &ARM_HOUR, &ARM_MINUTE;

// Draws a role at (x, y), the top-left of its box. ink WHITE: drawn inverted,
// for the dark screens. Faces are opaque: they cover what's underneath.
void drawArt(ArtId id, int16_t x, int16_t y, uint16_t ink);
void drawArtOpaque(ArtId id, int16_t x, int16_t y, uint16_t ink, uint16_t paper);
void drawArt2x(ArtId id, int16_t x, int16_t y, uint16_t ink);

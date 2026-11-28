// The illustrated faces from the Figma design (1-bit bitmaps).
//
// The bitmaps live in art/faces_show.h and art/faces_small.h. When art/ is
// missing, simple drawn placeholder faces are used instead, so the sketch
// always builds.
#pragma once

#include <stdint.h>

enum ArtId : uint8_t
{
    // Full-screen show faces, 300x300, drawn 2x.
    ART_FACE_PSST,
    ART_FACE_SHOUT,
    ART_FACE_GRIMACE,
    ART_FACE_HIGHFIVE,
    ART_FACE_ASLEEP,
    ART_FACE_THUMBSUP,
    ART_FACE_SCRUNCH,
    // Heads drawn 1x.
    ART_HEAD_ASLEEP_300,
    ART_HEAD_SCRUNCH_300,
    ART_HEAD_ASLEEP_160,
    // Small faces.
    ART_VOL1,
    ART_VOL2,
    ART_VOL3,
    ART_VOL4,
    ART_VOL5,
    ART_WILD_LUGN,
    ART_WILD_BUSIG,
    ART_WILD_VILD,
    ART_LANG_SV,
    ART_LANG_EN,
    ART_KNOB_ON,
    ART_KNOB_OFF,
    ART_COUNT,
};

struct Art
{
    const uint8_t *bits; // null when art/ is missing
    int16_t w, h;
};

const Art &art(ArtId id);
bool haveArt();

// Draws ink pixels only (paper is left as it is), at 1x or 2x.
void drawArt(ArtId id, int16_t x, int16_t y, uint16_t ink);
void drawArt2x(ArtId id, int16_t x, int16_t y, uint16_t ink);

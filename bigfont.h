// Big fonts: 1-bit fonts for large text, drawn at their real size instead of
// scaling a small GFX font up (which gives blocky 2x2-4x4 pixels).
//
// The GFX font format caps glyphs at ~127 px above the baseline and a font at
// 64 KB, so these use a slightly wider format (bitmaps byte-aligned per row).
// Generate them with tools/bigfontconvert.c. Text is UTF-8, drawn in Latin-1
// like the rest of the UI.
#pragma once

#include <stdint.h>

struct BigGlyph
{
    uint32_t offset; // into the font's bitmap
    uint16_t w, h;
    int16_t xAdvance, xOffset, yOffset; // yOffset: from the baseline to the glyph's top row
};

struct BigFont
{
    const uint8_t *bitmap;
    const BigGlyph *glyphs;
    uint16_t first, last;
    int16_t yAdvance;
};

// The fonts (fonts.cpp includes their data).
extern const BigFont BigClockDigits; // FreeSans Bold 112 pt, "0".."9" and ":" - the Normal clock face
extern const BigFont BigFunDigits;   // FreeSans Bold 104 pt, digits - the Rolig (outlined) clock face
extern const BigFont BigCardDigits;  // FreeSans Bold 72 pt, digits - the set-alarm and night-start cards
extern const BigFont BigBold48;      // FreeSans Bold 48 pt, Latin-1 - the night clock and other 2x text
extern const BigFont BigNoteLetters; // FreeSans Bold 77 pt, "A".."G" - the theremin's note (Update 46)
extern const BigFont BigBold12;      // FreeSans Bold 12 pt, Latin-1 - value pills in bold (the theremin's volume)
extern const BigFont BigBold16;      // FreeSans Bold 16 pt, "-" and digits - the Kompis temperature chip

// Width of the text's ink, and its left edge relative to the cursor.
int16_t bigTextWidth(const BigFont &font, const char *utf8, int16_t *left = nullptr);
void bigPrint(const BigFont &font, const char *utf8, int16_t x, int16_t baseline, uint16_t color);
void bigPrintCentered(const BigFont &font, const char *utf8, int16_t centerX, int16_t baseline, uint16_t color);

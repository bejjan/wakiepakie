// Text encoding for the display.
//
// Source strings are plain UTF-8 ("Lördag"), but the GFX fonts are indexed
// by a single byte. The fonts in fonts/ cover Latin-1 (0x20-0xFF), whose code
// points are the same as their byte values, so converting UTF-8 to Latin-1
// lines each character up with its glyph.
//
// No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stddef.h>

// Converts UTF-8 to Latin-1. Characters outside Latin-1 become '?', except
// a few common typographic ones (dashes, curly quotes, ellipsis) that get
// ASCII stand-ins. Always NUL-terminates; returns the output length.
size_t utf8ToLatin1(const char *in, char *out, size_t size);

// Upper-cases the first letter of a UTF-8 string in place: a-z and the
// Latin-1 letters (å ä ö é ...). Anything else is left alone.
void capitalizeFirst(char *s);

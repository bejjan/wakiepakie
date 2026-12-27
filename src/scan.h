// sscanf() for whole numbers and words. The clock's C library has a smaller one for that; the one that
// also reads fractions would take 9 KB more. (For fractions: strtof().)
#pragma once

#include <cstdio> // (first: it takes away such a name)

#ifdef ARDUINO_ARCH_ESP32
#define sscanf siscanf
#endif

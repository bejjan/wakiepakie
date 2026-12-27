#include "text.h"

#include <stdint.h>

void capitalizeFirst(char *s)
{
    uint8_t *p = (uint8_t *)s;
    if (p[0] >= 'a' && p[0] <= 'z')
        p[0] -= 0x20;
    else if (p[0] == 0xC3 && p[1] >= 0xA0 && p[1] <= 0xBE && p[1] != 0xB7) // U+00E0..U+00FE except division sign
        p[1] -= 0x20;
}

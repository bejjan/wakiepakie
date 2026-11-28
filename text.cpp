#include "text.h"

#include <stdint.h>
#include <string.h>

static size_t put(char *out, size_t size, size_t n, const char *s)
{
    while (*s && n + 1 < size)
        out[n++] = *s++;
    return n;
}

void capitalizeFirst(char *s)
{
    uint8_t *p = (uint8_t *)s;
    if (p[0] >= 'a' && p[0] <= 'z')
        p[0] -= 0x20;
    else if (p[0] == 0xC3 && p[1] >= 0xA0 && p[1] <= 0xBE && p[1] != 0xB7) // U+00E0..U+00FE except division sign
        p[1] -= 0x20;
}

size_t utf8ToLatin1(const char *in, char *out, size_t size)
{
    if (size == 0)
        return 0;
    const uint8_t *p = (const uint8_t *)in;
    size_t n = 0;

    while (*p && n + 1 < size)
    {
        uint32_t cp;
        int extra;
        if (*p < 0x80)
        {
            cp = *p;
            extra = 0;
        }
        else if ((*p & 0xE0) == 0xC0)
        {
            cp = *p & 0x1F;
            extra = 1;
        }
        else if ((*p & 0xF0) == 0xE0)
        {
            cp = *p & 0x0F;
            extra = 2;
        }
        else if ((*p & 0xF8) == 0xF0)
        {
            cp = *p & 0x07;
            extra = 3;
        }
        else
        {
            // Stray continuation byte or invalid lead byte.
            out[n++] = '?';
            p++;
            continue;
        }
        p++;

        bool ok = true;
        for (int i = 0; i < extra; i++)
        {
            if ((*p & 0xC0) != 0x80)
            {
                ok = false; // truncated sequence: don't swallow the next character
                break;
            }
            cp = (cp << 6) | (*p++ & 0x3F);
        }

        if (!ok)
            out[n++] = '?';
        else if (cp < 0x100)
            out[n++] = (char)cp;
        else if (cp == 0x2013 || cp == 0x2014 || cp == 0x2212) // en/em dash, minus
            out[n++] = '-';
        else if (cp == 0x2018 || cp == 0x2019) // curly single quotes
            out[n++] = '\'';
        else if (cp == 0x201C || cp == 0x201D) // curly double quotes
            out[n++] = '"';
        else if (cp == 0x2026) // ellipsis
            n = put(out, size, n, "...");
        else
            out[n++] = '?';
    }
    out[n] = 0;
    return n;
}

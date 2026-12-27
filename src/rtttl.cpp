#include "rtttl.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Buzzer range in midi notes: D#5 (622 Hz, played ~14 cents sharp at 627) .. F#7 (2960 Hz).
static const int MIDI_LO = 75;
static const int MIDI_HI = 102;
static const int MAX_NOTES = 256;

uint16_t midiToHz(int midi)
{
    if (midi <= 0)
        return 0;
    return (uint16_t)(440.0f * powf(2.0f, (midi - 69) / 12.0f) + 0.5f);
}

static const char *skipSpace(const char *p)
{
    while (*p && isspace((unsigned char)*p))
        p++;
    return p;
}

static int readInt(const char *&p)
{
    int v = 0;
    bool any = false;
    while (isdigit((unsigned char)*p))
    {
        v = v * 10 + (*p - '0');
        p++;
        any = true;
    }
    return any ? v : -1;
}

int parseRtttl(const char *text, Step *out, int max, RtttlInfo *info)
{
    static int16_t midis[MAX_NOTES]; // 0 = rest
    static uint16_t lengths[MAX_NOTES];

    const char *p = text;
    const char *colon = strchr(p, ':');
    if (!colon)
        return -1;
    const char *colon2 = strchr(colon + 1, ':');
    if (!colon2)
        return -1;

    if (info)
    {
        memset(info, 0, sizeof(*info));
        const char *s = skipSpace(p);
        const char *e = colon;
        while (e > s && isspace((unsigned char)e[-1]))
            e--;
        int len = e - s;
        if (len > (int)sizeof(info->name) - 1)
            len = sizeof(info->name) - 1;
        memcpy(info->name, s, len);
        info->name[len] = 0;
    }

    // Defaults section: d=, o=, b=
    int defLen = 4, defOct = 6, bpm = 63;
    p = colon + 1;
    while (p < colon2)
    {
        p = skipSpace(p);
        if (p >= colon2)
            break;
        if (*p == ',')
        {
            p++;
            continue;
        }
        char key = tolower((unsigned char)*p++);
        p = skipSpace(p);
        if (*p != '=')
            return -1;
        p = skipSpace(p + 1);
        int v = readInt(p);
        if (v <= 0)
            return -1;
        if (key == 'd')
            defLen = v;
        else if (key == 'o')
            defOct = v;
        else if (key == 'b')
            bpm = v;
    }

    // Notes
    const unsigned long wholeMs = 240000UL / bpm;
    int n = 0;
    p = colon2 + 1;
    while (*p && n < MAX_NOTES)
    {
        p = skipSpace(p);
        if (*p == ',')
        {
            p++;
            continue;
        }
        if (!*p)
            break;

        int len = readInt(p);
        if (len <= 0)
            len = defLen;

        int semi;
        switch (tolower((unsigned char)*p))
        {
        case 'c': semi = 0; break;
        case 'd': semi = 2; break;
        case 'e': semi = 4; break;
        case 'f': semi = 5; break;
        case 'g': semi = 7; break;
        case 'a': semi = 9; break;
        case 'b':
        case 'h': semi = 11; break;
        case 'p': semi = -1; break;
        default: return -1;
        }
        p++;
        if (*p == '#')
        {
            if (semi >= 0)
                semi++;
            p++;
        }
        bool dotted = false;
        if (*p == '.')
        {
            dotted = true;
            p++;
        }
        int oct = readInt(p);
        if (oct < 0)
            oct = defOct;
        if (*p == '.')
        {
            dotted = true;
            p++;
        }
        p = skipSpace(p);
        if (*p && *p != ',')
            return -1;

        unsigned long ms = wholeMs / len;
        if (dotted)
            ms += ms / 2;
        midis[n] = semi < 0 ? 0 : 12 * (oct + 1) + semi; // c4 = midi 60
        lengths[n] = ms > 65535 ? 65535 : ms;
        n++;
    }
    if (n == 0)
        return -1;

    // Move by whole octaves into the buzzer's range, as little as possible.
    int lo = 1000, hi = -1;
    for (int i = 0; i < n; i++)
        if (midis[i])
        {
            if (midis[i] < lo)
                lo = midis[i];
            if (midis[i] > hi)
                hi = midis[i];
        }
    int shift = 0;
    bool fits = true;
    if (hi >= 0)
    {
        int best = 99;
        for (int k = -6; k <= 6; k++)
            if (lo + 12 * k >= MIDI_LO && hi + 12 * k <= MIDI_HI && (best == 99 || abs(k) < abs(best)))
                best = k;
        if (best != 99)
            shift = best;
        else
        {
            // Too wide: keep the top in range; the lowest notes get capped.
            fits = false;
            shift = (int)floorf((MIDI_HI - hi) / 12.0f);
        }
    }

    // Steps, with a short silence after each note so repeated notes sound separate.
    int count = 0;
    unsigned long total = 0;
    for (int i = 0; i < n && count + 2 <= max; i++)
    {
        uint16_t ms = lengths[i];
        total += ms;
        if (!midis[i])
        {
            out[count++] = {0, ms};
            continue;
        }
        uint16_t gap = ms / 6 > 30 ? 30 : ms / 6;
        out[count++] = {midiToHz(midis[i] + 12 * shift), (uint16_t)(ms - gap)};
        if (gap)
            out[count++] = {0, gap};
    }

    if (info)
    {
        info->notes = n;
        info->octaveShift = shift;
        info->fits = fits;
        info->totalMs = total;
    }
    return count;
}

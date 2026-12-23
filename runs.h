// Run-length pictures: the characters, on every screen. The format is described in
// tools/imageruns.py, which writes it (through pixel3gen.py): about a third of two bits a cell.
#pragma once

#include <stdint.h>

// Reads one run at a time: its kind and length. Runs go on from the end of a row to the next.
struct RunReader
{
    const uint8_t *p;
    uint8_t kind; // 0 transparent, 1 white, 2 black
    bool first = true;

    explicit RunReader(const uint8_t *runs) : p(runs + 1), kind(runs[0]) {}

    uint32_t next()
    {
        uint8_t v = *p++;
        if (!first)
            kind = (kind + 1 + (v >> 7)) % 3;
        first = false;
        v &= 0x7F;
        if (v < 120)
            return v + 1;
        if (v < 127)
            return 121 + ((uint32_t)(v - 120) << 8 | *p++);
        uint32_t n = (uint32_t)p[0] << 8 | p[1];
        p += 2;
        return n + 1;
    }
};

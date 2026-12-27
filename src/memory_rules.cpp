#include "memory_rules.h"

#include <string.h>

static const struct
{
    uint8_t room, sees, slips;
} WHO[RIVALS] = {{3, 70, 30}, {4, 70, 10}};
static const int MOST_ABOVE = 2, WINS_IN_A_ROW = 2;

MemoryPlayer memoryPlayer(MemoryRival who, int room)
{
    return {(uint8_t)room, WHO[who].sees, WHO[who].slips, 0, {}};
}

static int find(const MemoryPlayer &p, int card)
{
    for (int i = 0; i < p.count; i++)
        if (p.known[i] == card)
            return i;
    return -1;
}

static void forget(MemoryPlayer &p, int i)
{
    memmove(p.known + i, p.known + i + 1, --p.count - i);
}

void memorySees(MemoryPlayer &p, int card, Below below)
{
    const int i = find(p, card);
    if (i >= 0)
        forget(p, i); // it's the latest now
    else if (below(100) >= p.sees)
        return;
    if (p.count == p.room)
        forget(p, 0);
    p.known[p.count++] = card;
}

void memoryGone(MemoryPlayer &p, int a, int b)
{
    const int pair[] = {a, b};
    for (int card : pair)
    {
        const int i = find(p, card);
        if (i >= 0)
            forget(p, i);
    }
}

// One of the cards in a set; -1 if it's empty.
static int pick(uint16_t cards, Below below)
{
    int n = 0;
    for (int c = 0; c < MEMORY_CARDS; c++)
        n += cards >> c & 1;
    if (!n)
        return -1;
    n = below(n);
    int c = 0;
    for (;; c++)
        if (cards >> c & 1 && !n--)
            return c;
}

static uint16_t beside(int card)
{
    uint16_t cards = 0;
    for (int c = 0; c < MEMORY_CARDS; c++)
    {
        const int across = c % 4 - card % 4, down = c / 4 - card / 4;
        if (across * across + down * down == 1)
            cards |= 1 << c;
    }
    return cards;
}

void memoryTurn(const MemoryPlayer &p, MemoryPlayer *const *watching, int watchers, const uint8_t *face, uint16_t down,
                Below below, int *first, int *second)
{
    const auto show = [&](int card) {
        for (int i = 0; i < watchers; i++)
            memorySees(*watching[i], card, below);
    };
    const auto known = [&p] {
        uint16_t cards = 0;
        for (int i = 0; i < p.count; i++)
            cards |= 1 << p.known[i];
        return cards;
    };
    const auto pickFirst = [&](uint16_t cards, uint16_t otherwise) { return pick(cards ? cards : otherwise, below); };

    int a = -1, twin = -1;
    for (int i = 0; i < p.count && a < 0; i++) // two that match
        for (int j = i + 1; j < p.count && a < 0; j++)
            if (face[p.known[i]] == face[p.known[j]])
                a = p.known[i], twin = p.known[j];
    if (a < 0)
    {
        a = pickFirst(down & ~known(), down);
        for (int i = 0; i < p.count && twin < 0; i++) // now that it's up
            if (p.known[i] != a && face[p.known[i]] == face[a])
                twin = p.known[i];
    }
    show(a);
    const uint16_t left = down & ~(1 << a);
    int b = twin;
    if (twin < 0)
        b = pickFirst(left & ~known(), left);
    else if (const uint16_t near = beside(twin) & left)
        if (below(100) < p.slips)
            b = pick(near, below);
    show(b);
    *first = a, *second = b;
}

void memoryDeal(uint8_t *face, Below below)
{
    for (int i = 0; i < MEMORY_CARDS; i++)
        face[i] = i / 2;
    for (int i = MEMORY_CARDS - 1; i > 0; i--)
    {
        const int j = below(i + 1);
        const uint8_t t = face[i];
        face[i] = face[j], face[j] = t;
    }
}

void memoryScoreReset(MemoryScore &s, MemoryRival who)
{
    s = {0, WHO[who].room, 0};
}

void memoryAdjust(MemoryScore &s, MemoryRival who, MemoryResult r)
{
    if (r != MEMORY_WON)
    {
        s.row = 0;
        if (r == MEMORY_LOST && s.room > 1)
            s.room--;
        return;
    }
    if (s.won < UINT16_MAX)
        s.won++;
    if (++s.row < WINS_IN_A_ROW)
        return;
    s.row = 0;
    if (s.room < WHO[who].room + MOST_ABOVE)
        s.room++;
}

bool memorySheStarts(MemoryResult last, bool sheStarted)
{
    return last == MEMORY_DRAW ? !sheStarted : last == MEMORY_LOST;
}

void memoryPack(const MemoryScore *s, uint8_t record, uint8_t *out)
{
    for (int i = 0; i < RIVALS; i++)
    {
        *out++ = s[i].won, *out++ = s[i].won >> 8;
        *out++ = s[i].room, *out++ = s[i].row;
    }
    *out = record;
}

void memoryUnpack(MemoryScore *s, uint8_t *record, const uint8_t *saved, int size)
{
    *record = size == MEMORY_BYTES ? saved[MEMORY_BYTES - 1] : 0;
    for (int i = 0; i < RIVALS; i++, saved += 4)
    {
        memoryScoreReset(s[i], (MemoryRival)i);
        if (size != MEMORY_BYTES)
            continue;
        s[i].won = saved[0] | saved[1] << 8;
        if (saved[2] >= 1 && saved[2] <= WHO[i].room + MOST_ABOVE)
            s[i].room = saved[2];
        s[i].row = saved[3] % WINS_IN_A_ROW;
    }
}

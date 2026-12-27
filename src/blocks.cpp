#include "blocks.h"

#include <string.h>

#include "blocks_levels.h"

static_assert(sizeof(LEVELS) / sizeof(*LEVELS) == BLOCKS_LEVELS, "blocks.h says how many");

void blocksStart(Blocks &b, int level)
{
    const char *map = LEVELS[level % BLOCKS_LEVELS].map;
    memset(&b, 0, sizeof(b));
    b.way = LEVELS[level % BLOCKS_LEVELS].way;
    for (int i = 0; i < BLOCKS_SIDE * BLOCKS_SIDE; i++)
    {
        if (map[i] == '.')
            continue;
        int n = map[i] - 'A';
        Block &k = b.block[n];
        if (!k.length++)
            k.x = i % BLOCKS_SIDE, k.y = i / BLOCKS_SIDE;
        else
            k.across = i / BLOCKS_SIDE == k.y;
        if (n >= b.count)
            b.count = n + 1;
    }
}

int blockAt(const Blocks &b, int x, int y)
{
    for (int i = 0; i < b.count; i++)
    {
        const Block &k = b.block[i];
        int along = k.across ? x - k.x : y - k.y;
        if ((k.across ? y == k.y : x == k.x) && along >= 0 && along < k.length)
            return i;
    }
    return -1;
}

void blockReach(const Blocks &b, int block, int *first, int *last)
{
    const Block &k = b.block[block];
    const bool back = b.way == WAY_LEFT || b.way == WAY_UP;
    const int from = block == 0 && back ? -1 : 0, end = BLOCKS_SIDE + (block == 0 && !back);
    auto empty = [&](int along) {
        return along >= from && along < end && blockAt(b, k.across ? along : k.x, k.across ? k.y : along) < 0;
    };
    *first = k.across ? k.x : k.y;
    *last = *first + k.length - 1;
    while (empty(*first - 1))
        --*first;
    while (empty(*last + 1))
        ++*last;
}

bool blockSlide(Blocks &b, int block, int x, int y)
{
    Block &k = b.block[block];
    int8_t &at = k.across ? k.x : k.y;
    int first, last, to = k.across ? x : y;
    blockReach(b, block, &first, &last);
    if ((k.across ? y != k.y : x != k.x) || to < first || to > last || (to >= at && to < at + k.length))
        return false;
    if (b.slidCount == BLOCKS_UNDO_MAX) // the oldest is forgotten
        memmove(b.slid, b.slid + 1, --b.slidCount * sizeof(*b.slid));
    b.slid[b.slidCount++] = {(uint8_t)block, at};
    at = to < at ? to : to - k.length + 1;
    return true;
}

bool blocksUndo(Blocks &b)
{
    if (!b.slidCount)
        return false;
    Blocks::Slid was = b.slid[--b.slidCount];
    Block &k = b.block[was.block];
    (k.across ? k.x : k.y) = was.from;
    return true;
}

bool blocksWayOut(const Blocks &b)
{
    int first, last;
    blockReach(b, 0, &first, &last);
    return first < 0 || last == BLOCKS_SIDE;
}

bool blocksSolved(const Blocks &b)
{
    const Block &k = b.block[0];
    const int at = k.across ? k.x : k.y;
    return at < 0 || at + k.length > BLOCKS_SIDE;
}

void blocksOutside(const Blocks &b, int *x, int *y)
{
    const int out = b.way == WAY_LEFT || b.way == WAY_UP ? -1 : BLOCKS_SIDE;
    *x = b.block[0].across ? out : b.block[0].x;
    *y = b.block[0].across ? b.block[0].y : out;
}

// ---- How it went ---------------------------------------------------------------------------------

int blocksFewest(int level)
{
    return LEVELS[level].fewest;
}

int blocksMoves(const Blocks &b)
{
    int n = 0;
    for (int i = 0; i < b.slidCount; i++)
        n += !i || b.slid[i].block != b.slid[i - 1].block; // on and on with the same one is one move
    return n;
}

int blocksStars(int level, int moves)
{
    const int fewest = blocksFewest(level);
    return moves <= fewest ? 3 : moves <= fewest + (fewest + 1) / 2 ? 2 : 1;
}

int blocksOpen(const uint8_t *stars)
{
    int last = BLOCKS_LEVELS - 1;
    while (last >= 0 && !stars[last])
        last--;
    return last + 3 < BLOCKS_LEVELS ? last + 3 : BLOCKS_LEVELS;
}

int blocksFromBefore(int next, uint8_t *stars)
{
    const int count = sizeof(WAS);
    next = next < count ? next : count - 1;
    for (int i = 0; i < next; i++)
        stars[WAS[i]] = 1;
    const int open = blocksOpen(stars); // (easier new ones may have come before it)
    return WAS[next] < open ? WAS[next] : open - 1;
}

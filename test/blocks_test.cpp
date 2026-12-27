// Host tests for blocks.cpp: the rules and the levels of "Klossar".
//   c++ -std=c++17 -iquote src test/blocks_test.cpp src/blocks.cpp -o build/blocks_test && build/blocks_test
#include "blocks.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

static std::string places(const Blocks &b)
{
    std::string s;
    for (int i = 0; i < b.count; i++)
        s += (char)(b.block[i].x + b.block[i].y * BLOCKS_SIDE);
    return s;
}

// The fewest moves that get the smiling block out; -1: it can't. movable: a bit for each block that may move
static int fewest(const Blocks &start, unsigned movable = ~0u)
{
    std::set<std::string> seen = {places(start)};
    std::vector<Blocks> now = {start};
    for (int moves = 0; !now.empty(); moves++)
    {
        std::vector<Blocks> then;
        for (const Blocks &b : now)
        {
            if (blocksSolved(b))
                return moves;
            for (int i = 0; i < b.count; i++)
                for (int to = movable >> i & 1 ? -1 : BLOCKS_SIDE + 1; to <= BLOCKS_SIDE; to++) // (the first and the last are outside)
                {
                    Blocks n = b;
                    n.slidCount = 0;
                    if (blockSlide(n, i, n.block[i].across ? to : n.block[i].x, n.block[i].across ? n.block[i].y : to) &&
                        seen.insert(places(n)).second)
                        then.push_back(n);
                }
        }
        now.swap(then);
    }
    return -1;
}

int main()
{
    Blocks b;
    int ways[BLOCKS_WORLDS][4] = {};
    BlocksWay before = WAY_RIGHT;
    for (int level = 0; level < BLOCKS_LEVELS; level++)
    {
        blocksStart(b, level);
        const Block &star = b.block[0];
        const bool sideways = b.way == WAY_RIGHT || b.way == WAY_LEFT;
        assert(star.across == sideways && star.length == 2 && !blocksSolved(b));
        assert(sideways ? star.y == 2 : star.x == 2 || star.x == 3); // the page has room for the door there
        ways[level / BLOCKS_IN_WORLD][b.way]++;
        assert(level < 3 ? b.way == WAY_RIGHT : b.way != before); // she learns it first; then never the same twice in a row
        before = b.way;
        for (int i = 0; i < b.count; i++)
            for (int k = 0; k < b.block[i].length; k++) // whole blocks, none on another
                assert(blockAt(b, b.block[i].x + (b.block[i].across ? k : 0), b.block[i].y + (b.block[i].across ? 0 : k)) == i);
        assert(fewest(b) == blocksFewest(level));
        for (int i = 1; i < b.count && level > 1; i++) // after the first two, moving two of the others is never enough
            for (int k = i + 1; k < b.count; k++)
                assert(fewest(b, 1u | 1u << i | 1u << k) < 0);
        if (level % BLOCKS_IN_WORLD) // harder and harder, and then a little easier in the next world
            assert(blocksFewest(level) >= blocksFewest(level - 1));
        else if (level)
            assert(blocksFewest(level) < blocksFewest(level - 1) && blocksFewest(level) > blocksFewest(level - BLOCKS_IN_WORLD));
    }

    for (const auto &world : ways)
        for (int n : world)
            assert(n == 3);

    // The door is only where it should be, and only for the smiling one.
    for (int level = 0; level < BLOCKS_LEVELS; level++)
    {
        blocksStart(b, level);
        const bool back = b.way == WAY_LEFT || b.way == WAY_UP;
        int x, y, first, last;
        blocksOutside(b, &x, &y);
        Block star = b.block[0];
        b.block[0] = b.block[1], b.block[1] = star, b.count = 2; // alone with one that isn't in its line, or is
        blockReach(b, 1, &first, &last);
        assert(first >= 0 && last < BLOCKS_SIDE);
        b.block[0] = star, b.count = 1;
        blockReach(b, 0, &first, &last);
        assert(first == (back ? -1 : 0) && last == (back ? BLOCKS_SIDE - 1 : BLOCKS_SIDE) && blocksWayOut(b));
        const int wrong = back ? BLOCKS_SIDE : -1; // the other end is closed
        assert(!blockSlide(b, 0, star.across ? wrong : x, star.across ? y : wrong) && !blocksSolved(b));
        assert(blockSlide(b, 0, x, y) && blocksSolved(b) && blockAt(b, x, y) == 0);
        assert((star.across ? b.block[0].x : b.block[0].y) == (back ? -1 : BLOCKS_SIDE - 1));
        assert(blocksUndo(b) && !blocksSolved(b) && b.block[0].x == star.x && b.block[0].y == star.y);
    }

    // "..C..." "..C.F." "..AAF." "......" "DD...B" "..EE.B"
    blocksStart(b, 0);
    int first, last;
    assert(!blocksWayOut(b) && !blockSlide(b, 0, BLOCKS_SIDE, 2) && !blockSlide(b, 5, 4, BLOCKS_SIDE));
    blockReach(b, 0, &first, &last);
    assert(first == 0 && last == 3 && blockAt(b, 4, 2) == 5 && blockAt(b, 0, 0) == -1);
    assert(!blockSlide(b, 0, 4, 2) && !blockSlide(b, 0, 1, 1) && !blockSlide(b, 0, 2, 2)); // taken, another row, itself
    assert(blockSlide(b, 5, 4, 5) && b.block[5].y == 4); // down: its lower end comes there
    assert(blockSlide(b, 0, 4, 2) && b.block[0].x == 3 && blockSlide(b, 0, 0, 2) && b.block[0].x == 0);
    assert(blocksWayOut(b) && blockSlide(b, 0, 5, 2) && b.block[0].x == 4 && !blocksSolved(b)); // at the door isn't out
    assert(blocksUndo(b) && blockSlide(b, 0, BLOCKS_SIDE, 2) && b.block[0].x == 5 && blocksSolved(b));
    assert(blocksUndo(b) && !blocksSolved(b) && b.block[0].x == 0 && blocksUndo(b) && blocksUndo(b) && b.block[0].x == 2);
    assert(blocksUndo(b) && b.block[5].y == 1 && !blocksUndo(b));
    for (int i = 0; i < BLOCKS_UNDO_MAX + 10; i++) // the latest are remembered
        assert(blockSlide(b, 0, i % 2 ? 3 : 0, 2));
    assert(b.slidCount == BLOCKS_UNDO_MAX && blocksMoves(b) == 1); // all with the same one

    // Her moves, and the stars for them
    blocksStart(b, 0);
    assert(blocksMoves(b) == 0 && blockSlide(b, 5, 4, 4) && blockSlide(b, 5, 4, 5) && blocksMoves(b) == 1);
    assert(blockSlide(b, 0, BLOCKS_SIDE, 2) && blocksMoves(b) == 2 && blocksSolved(b) && blocksStars(0, 2) == 3);
    assert(blocksStars(0, 3) == 2 && blocksStars(0, 4) == 1 && blocksStars(95, 22) == 3 && blocksStars(95, 33) == 2 && blocksStars(95, 34) == 1);

    // Two levels ahead are open, so that a hard one can wait.
    uint8_t stars[BLOCKS_LEVELS] = {};
    assert(blocksOpen(stars) == 2);
    stars[1] = 1;
    assert(blocksOpen(stars) == 4);
    stars[94] = 1;
    assert(blocksOpen(stars) == BLOCKS_LEVELS);

    // From when there were 24 levels: where she was then
    memset(stars, 0, sizeof(stars));
    assert(blocksFromBefore(0, stars) == 0 && blocksOpen(stars) == 2);
    int next = blocksFromBefore(5, stars), solved = 0;
    for (uint8_t n : stars)
        solved += n;
    assert(solved == 5 && !stars[next] && next < blocksOpen(stars));
    for (int k = 0; k < 24; k++) // wherever she was, she can go on from there
    {
        memset(stars, 0, sizeof(stars));
        next = blocksFromBefore(k, stars);
        assert(!stars[next] && next < blocksOpen(stars));
    }
    printf("blocks: all tests passed\n");
}

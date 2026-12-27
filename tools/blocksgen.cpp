// Makes the levels of "Klossar" (blocks_levels.h): eight worlds of twelve, each a little harder than the
// one before, and harder from its first level to its last. How hard: the fewest moves that get the smiling
// block out, and how many of the others have to be moved, however it's done. So that one level isn't like
// the next, they take turns at what's special about them (Kind), and those close to each other don't begin
// the same way. The boards are random ones. For each, every position it can reach is found, and how far
// that is from the way out. Here that's always to the right; last of all they're turned, so that it can be on
// any side.
//   c++ -std=c++17 -O2 tools/blocksgen.cpp -o build/blocksgen && build/blocksgen > src/blocks_levels.h
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

static const int N = 6, MOST = 12; // squares along a side; blocks
// The design's own 24 levels (Update 87). Those that ask for enough come where they fit.
static const char *const OLD[] = {
    "..C..." "..C.F." "..AAF." "......" "DD...B" "..EE.B", ".DD..." "...EEE" ".AA.F." "...BF." "..CBGG" "HHCB..",
    "E....." "EFF.DC" "E.AADC" "....DB" ".....B" ".....B", "HBB..." "H.C.FF" "AAC.G." "IIC.G." "JJ.EEE" "DD....",
    "BB.CC." "...DF." ".AADF." ".I.E.H" ".I.E.H" "GG.E.H", "......" "...BF." "AA.BF." "....F." "DD...." ".CCEE.",
    "E.DGGG" "E.D..F" "E.AA.F" "J..II." "J...CH" "..BBCH", "HLL.II" "HGG.B." "HDAABF" ".D...F" ".CCCKK" ".EEEJJ",
    "...GEE" "...G.I" "AA.C.I" "..BCDF" "..B.DF" "HHH..F", "JJCKK." "..CID." "GAAID." "GBB..." "G..FEE" "HH.F..",
    "D.EEF." "D...F." "AAI.F." "BCIH.." "BCGH.." "BCG.JJ", "HH.EE." "J..FBI" "JAAFBI" "D...BI" "DCGGG." ".C....",
    ".B..D." ".B..D." ".AA.D." ".EEHII" "G.CH.." "G.C.FF", ".K.G.." ".K.GDC" "BAA.DC" "B.EFD." "I.EFHH" "I.JJ..",
    "FCCC.." "F..LEE" "FAAL.K" ".IIHJK" "G..HJB" "G..DDB", "..CCG." "E...GI" "EBAA.I" "EB.D.I" ".HHDJJ" ".FF...",
    "L..HH." "L.BEDJ" "AABEDJ" ".GGFFC" "III..C" "...KKK", "....B." "....B." "AAD.BG" "CED..G" "CEFHH." "..F...",
    ".IIIEE" "...HH." "AAFB.." "..FB.G" "JJDDDG" ".CC...", "DDIH.K" "..IH.K" "CAAHEF" "CGGGEF" "..B.E." "..B.JJ",
    "F.BBB." "F.ID.H" "AAIDKH" "....KG" ".CCCKG" ".EE.JJ", "G.HHH." "G.I.F." "AAI.FJ" ".E..DJ" ".ECCD." "BBB...",
    "FFKKD." "..IID." "JAA.D." "J.BB.." ".CHEEE" ".CHGG.", "ELLL.." "EFFFHD" ".AAGHD" "JC.G.D" "JC.II." "KK.BBB",
};
static const int OLDS = 24, WORLDS = 8, EACH = 12, LEVELS = WORLDS * EACH;
static const int MOVES[WORLDS][2] = {{2, 7}, {5, 9}, {6, 10}, {7, 12}, {9, 14}, {10, 16}, {12, 18}, {14, 22}};
static const int FIRST[EACH] = {2, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 7}; // the first world is quicker to get going

enum Kind
{
    ASIDE,   // the smiling one is in the way itself, and has to step back
    CROWDED, // hardly any room
    AGAIN,   // some have to be moved more than once
    LONG,    // many long ones
    ROW,     // three in a row in front of it
    OPEN,    // few blocks, and still not easy
    KINDS
};
static const char *const NAME[] = {"aside", "crowded", "again", "long", "row", "open"};

struct Board
{
    int count = 0;
    int fixed[MOST], length[MOST]; // which row or column
    bool across[MOST];
    uint8_t at[MOST]; // along it
};
typedef uint64_t Squares; // a bit for each

static Squares covers(const Board &b, int i, int at)
{
    Squares s = 0;
    for (int k = 0; k < b.length[i]; k++)
        s |= 1ull << (b.across[i] ? b.fixed[i] * N + at + k : (at + k) * N + b.fixed[i]);
    return s;
}

static Squares covers(const Board &b)
{
    Squares s = 0;
    for (int i = 0; i < b.count; i++)
        s |= covers(b, i, b.at[i]);
    return s;
}

static bool wayOut(const Board &b, Squares all)
{
    for (int x = b.at[0] + 2; x < N; x++)
        if (all >> (2 * N + x) & 1)
            return false;
    return true;
}

static uint64_t key(const Board &b)
{
    uint64_t k = 0;
    for (int i = 0; i < b.count; i++)
        k = k * N + b.at[i];
    return k;
}

static std::string draw(const Board &b)
{
    std::string map(N * N, '.');
    for (int i = 0; i < b.count; i++)
        for (int k = 0; k < b.length[i]; k++)
            map[b.across[i] ? b.fixed[i] * N + b.at[i] + k : (b.at[i] + k) * N + b.fixed[i]] = 'A' + i;
    return map;
}

static Board read(const char *map)
{
    Board b;
    std::fill(b.length, b.length + MOST, 0);
    int from[MOST];
    for (int i = 0; i < N * N; i++)
    {
        if (map[i] == '.')
            continue;
        const int n = map[i] - 'A';
        if (!b.length[n]++)
            from[n] = i;
        else
            b.across[n] = i / N == from[n] / N;
        b.count = std::max(b.count, n + 1);
    }
    for (int i = 0; i < b.count; i++)
        b.fixed[i] = b.across[i] ? from[i] / N : from[i] % N, b.at[i] = b.across[i] ? from[i] % N : from[i] / N;
    return b;
}

template <class F> static void eachMove(const Board &b, unsigned movable, F to)
{
    const Squares all = covers(b);
    for (int i = 0; i < b.count; i++)
        if (movable >> i & 1)
        {
            const Squares others = all & ~covers(b, i, b.at[i]);
            for (int way : {-1, 1})
                for (int at = b.at[i] + way; at >= 0 && at + b.length[i] <= N && !(covers(b, i, at) & others); at += way)
                {
                    Board then = b;
                    then.at[i] = at;
                    to(then, i);
                }
        }
}

// Which blocks are moved, in order, to get it out in the fewest moves (without its own last one). false:
// it can't be done, when only these can be moved.
static bool solve(const Board &start, unsigned movable, std::vector<int> *path = nullptr)
{
    struct Step { Board b; int from, moved; };
    std::vector<Step> all = {{start, -1, 0}};
    std::unordered_set<uint64_t> known = {key(start)};
    for (size_t s = 0; s < all.size(); s++)
    {
        const Board here = all[s].b;
        if (wayOut(here, covers(here)))
        {
            for (int k = s; path && all[k].from >= 0; k = all[k].from)
                path->insert(path->begin(), all[k].moved);
            return true;
        }
        eachMove(here, movable, [&](const Board &then, int moved) {
            if (known.insert(key(then)).second)
                all.push_back({then, (int)s, moved});
        });
    }
    return false;
}

// Whether at least this many of the others have to be moved, however it's done
static bool asksFor(const Board &b, int blocks)
{
    for (unsigned others = 0; others < 1u << (b.count - 1); others++)
        if (__builtin_popcount(others) == std::min(blocks, b.count) - 1 && solve(b, others << 1 | 1))
            return false;
    return true;
}

static int blocksFor(int moves, Kind kind) // to be moved, at least
{
    if (moves < 7) // (one of the few moves is the smiling one's own, or the same one's again)
        return std::min(moves - 1, 4) - (moves == 5 && (kind == ASIDE || kind == AGAIN));
    return moves < 10 ? 5 : 6;
}

static bool is(Kind kind, const Board &b, int moves, const std::vector<int> &path)
{
    const int others = b.count - 1;
    int inRow = 0, longOnes = 0;
    for (int i = 1; i < b.count; i++)
    {
        inRow += !b.across[i] && b.fixed[i] > b.at[0] && b.at[i] <= 2 && b.at[i] + b.length[i] > 2;
        longOnes += b.length[i] == 3;
    }
    switch (kind)
    {
    case ASIDE:
        return !solve(b, ~1u);
    case CROWDED:
        return others >= (moves < 6 ? 8 : 10);
    case AGAIN:
        return (int)path.size() >= (int)std::set<int>(path.begin(), path.end()).size() + (moves < 9 ? 1 : 2);
    case LONG:
        return longOnes >= (moves < 6 ? 3 : 4);
    case ROW:
        return inRow >= 3;
    default:
        return others <= (moves < 6 ? 5 : moves < 9 ? 6 : moves < 13 ? 7 : 8);
    }
}

// How it looks and begins: where the smiling one is, what's next to it, and what has to move first
static bool alike(const Board &a, const std::vector<int> &pathA, const Board &b, const std::vector<int> &pathB)
{
    auto closest = [](const Board &c) {
        int x = c.at[0] + 2;
        const Squares all = covers(c);
        while (x < N && !(all >> (2 * N + x) & 1))
            x++;
        return x;
    };
    const int i = pathA[0], k = pathB[0];
    return (a.at[0] == b.at[0] && closest(a) == closest(b)) ||
           (a.across[i] == b.across[k] && a.fixed[i] == b.fixed[k] && a.length[i] == b.length[k]);
}

// Turned so that the way out is there, and mirrored too if it's up or down and flip. (To the sides it's
// always on the third row: the buttons need the room below.)
enum Way { RIGHT, DOWN, LEFT, UP };
static const char *const WAY[] = {"WAY_RIGHT", "WAY_DOWN", "WAY_LEFT", "WAY_UP"};

static std::string turned(const std::string &map, Way way, bool flip)
{
    std::string to(N * N, '.');
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++)
        {
            const int along = way == LEFT || way == UP ? N - 1 - x : x;
            to[way == RIGHT || way == LEFT ? y * N + along : along * N + (flip ? N - 1 - y : y)] = map[y * N + x];
        }
    return to;
}

// Every way as often in each world, and never the same twice in a row. But the first three are all to the
// right, for her to learn it.
static void chooseWays(Way *way)
{
    std::mt19937 dice(4);
    for (int w = 0; w < WORLDS; w++)
    {
        Way *const all = way + w * EACH;
        const int first = w ? 0 : 3;
        for (int i = 0; i < EACH; i++)
            all[i] = i < first ? RIGHT : (Way)(w ? i % 4 : 1 + i % 3);
        for (bool good = false; !good;)
        {
            for (int i = EACH - 1; i > first; i--)
                std::swap(all[i], all[first + dice() % (i - first + 1)]);
            good = true;
            for (int i = first; i < EACH; i++)
                good = good && (w * EACH + i == 0 || all[i] != all[i - 1]);
        }
    }
}

int main()
{
    std::mt19937 dice(20261227);
    auto roll = [&dice](int n) { return (int)(dice() % n); };
    int want[LEVELS];
    Board level[LEVELS];
    std::vector<int> path[LEVELS]; // empty: there's none yet
    std::set<std::string> used;
    for (int i = 0; i < LEVELS; i++)
    {
        const int *m = MOVES[i / EACH], n = i % EACH;
        want[i] = i < EACH ? FIRST[i] : m[0] + (n * (m[1] - m[0]) + (EACH - 1) / 2) / (EACH - 1);
    }
    auto kindOf = [](int i) { return (Kind)((i + i / EACH) % KINDS); }; // (another one first in each world)
    auto fits = [&](int i, const Board &b, const std::vector<int> &p) {
        for (int k = std::max(0, i - 2); k <= std::min(LEVELS - 1, i + 2); k++)
            if (k != i && !path[k].empty() && alike(b, p, level[k], path[k]))
                return false;
        return asksFor(b, blocksFor(want[i], kindOf(i)));
    };

    int oldAt[OLDS]; // the first free place that's as hard, whether the board is good enough for it or not
    bool taken[LEVELS] = {};
    int kept = 0;
    for (int k = 0; k < OLDS; k++)
    {
        const Board b = read(OLD[k]);
        std::vector<int> p;
        solve(b, ~0u, &p);
        int i = 0;
        while (i < LEVELS && (taken[i] || want[i] < (int)p.size() + 1))
            i++;
        if (i == LEVELS)
            return fprintf(stderr, "no place for old level %d\n", k + 1), 1;
        taken[i] = true, oldAt[k] = i;
        if (want[i] == (int)p.size() + 1 && fits(i, b, p))
            level[i] = b, path[i] = p, used.insert(draw(b)), kept++;
    }
    fprintf(stderr, "%d of the old ones\n", kept);

    for (int left = LEVELS - kept, boards = 0; left; boards++)
    {
        // A random board
        Board b;
        b.count = 1, b.fixed[0] = 2, b.length[0] = 2, b.across[0] = true, b.at[0] = roll(3);
        const int count = 5 + roll(MOST - 4), longOnes = 2 + roll(5); // of ten
        for (int tries = 0; tries < 200 && b.count < count; tries++)
        {
            const int i = b.count;
            b.fixed[i] = roll(N), b.length[i] = roll(10) < longOnes ? 3 : 2, b.across[i] = roll(2);
            b.at[i] = roll(N - b.length[i] + 1);
            if (b.across[i] && b.fixed[i] == 2) // it would never get out of the way
                continue;
            if (!(covers(b) & covers(b, i, b.at[i])))
                b.count++;
        }
        if (b.count < count)
            continue;

        // All it can become, the way between them, and how far they are from the way out
        std::vector<Board> all = {b};
        std::unordered_map<uint64_t, int> known = {{key(b), 0}};
        std::vector<std::vector<int>> next;
        std::vector<int> far, now;
        for (size_t s = 0; s < all.size() && all.size() < 30000; s++)
        {
            const Board here = all[s];
            next.emplace_back();
            far.push_back(wayOut(here, covers(here)));
            if (far[s])
                now.push_back(s);
            eachMove(here, ~0u, [&](const Board &then, int) {
                auto added = known.insert({key(then), (int)all.size()});
                if (added.second)
                    all.push_back(then);
                next[s].push_back(added.first->second);
            });
        }
        if (next.size() != all.size() || now.empty()) // too many, or no way out
            continue;
        std::vector<std::vector<int>> at = {{}, now};
        for (int moves = 2; !now.empty(); moves++)
        {
            std::vector<int> then;
            for (int s : now)
                for (int t : next[s]) // (every move can be made backwards)
                    if (!far[t])
                        far[t] = moves, then.push_back(t);
            now.swap(then);
            at.push_back(now);
        }

        // The hardest place it's good for
        bool found = false;
        for (int i = LEVELS - 1; i >= 0 && !found; i--)
            for (int tries = 0; tries < 4 && !found && path[i].empty() && want[i] < (int)at.size() && !at[want[i]].empty(); tries++)
            {
                int s = at[want[i]][roll(at[want[i]].size())];
                const Board one = all[s];
                std::vector<int> p;
                while (far[s] > 1) // a shortest way
                {
                    const int t = *std::find_if(next[s].begin(), next[s].end(), [&](int n) { return far[n] < far[s]; });
                    for (int k = 0; k < b.count; k++)
                        if (all[s].at[k] != all[t].at[k])
                            p.push_back(k);
                    s = t;
                }
                // (the shortest have no room for being about something)
                if ((want[i] > 4 && !is(kindOf(i), one, want[i], p)) || !fits(i, one, p) ||
                    !used.insert(draw(one)).second)
                    continue;
                level[i] = one, path[i] = p, found = true, left--;
                fprintf(stderr, "board %d: level %d, %d moves, %s; %d left\n", boards, i + 1, want[i], NAME[kindOf(i)], left);
            }
    }
    puts("// Generated by tools/blocksgen.cpp - do not edit. The levels of \"Klossar\", a letter for each block and A for\n"
         "// the smiling one, and the fewest moves each takes. Included by blocks.cpp only.\n#pragma once\n\n"
         "static const struct { const char *map; uint8_t fewest; BlocksWay way; } LEVELS[] = {");
    Way way[LEVELS];
    chooseWays(way);
    for (int i = 0; i < LEVELS; i++)
    {
        if (i % EACH == 0)
            printf("    // World %d\n", i / EACH + 1);
        const std::string map = turned(draw(level[i]), way[i], i % 2);
        printf("    {");
        for (int r = 0; r < N; r++)
            printf("%s\"%s\"", r ? " " : "", map.substr(r * N, N).c_str());
        printf(", %d, %s},\n", want[i], WAY[way[i]]);
    }
    printf("};\n\n// Where she goes on who was on one of the 24 there were at first.\nstatic const uint8_t WAS[] = {");
    for (int k = 0; k < OLDS; k++)
        printf("%s%d", k ? ", " : "", oldAt[k]);
    puts("};");
}

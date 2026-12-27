// Makes the levels of "Klossar" (blocks_levels.h): eight worlds of twelve, each a little harder than the
// one before, and harder from its first level to its last. How hard: the fewest moves that get the smiling
// block out. The boards are random ones. For each, every position it can reach is found, and how far that
// is from the way out, so there's always one with just the right distance.
//   c++ -std=c++17 -O2 tools/blocksgen.cpp -o build/blocksgen && build/blocksgen > src/blocks_levels.h
#include <cstdint>
#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

static const int N = 6;
// The design's own 24 levels (Update 87), which come where they fit.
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
static const int OLD_FEWEST[] = {2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 14, 15};
static const int OLDS = 24, WORLDS = 8, EACH = 12;
static const struct { int low, high, least, most; } WORLD[WORLDS] = { // moves; blocks
    {2, 4, 4, 7}, {3, 6, 5, 9}, {4, 7, 6, 10}, {5, 9, 7, 11}, {6, 11, 8, 12}, {7, 12, 9, 12}, {8, 14, 9, 12}, {10, 17, 10, 12},
};

struct Piece { int fixed, length; bool across; };
typedef std::vector<uint8_t> Places; // along each one's line

static std::string draw(const std::vector<Piece> &p, const Places &at)
{
    std::string map(N * N, '.');
    for (size_t i = 0; i < p.size(); i++)
        for (int k = 0; k < p[i].length; k++)
            map[p[i].across ? p[i].fixed * N + at[i] + k : (at[i] + k) * N + p[i].fixed] = 'A' + i;
    return map;
}

int main()
{
    std::mt19937 dice(20261225);
    auto roll = [&dice](int n) { return (int)(dice() % n); };
    std::vector<int> want;
    for (auto &w : WORLD)
        for (int i = 0; i < EACH; i++)
            want.push_back(w.low + (i * (w.high - w.low) + (EACH - 1) / 2) / (EACH - 1));
    std::vector<std::string> level(want.size());
    std::vector<int> oldAt;
    for (int k = 0; k < OLDS; k++) // the first free place that's as hard
        for (size_t i = 0; i < want.size(); i++)
            if (level[i].empty() && want[i] == OLD_FEWEST[k])
            {
                level[i] = OLD[k], oldAt.push_back(i);
                break;
            }
    if (oldAt.size() != (size_t)OLDS)
        return fprintf(stderr, "no place for all of the old ones\n"), 1;
    std::set<std::string> used(level.begin(), level.end());
    for (size_t slot = 0; slot < level.size(); slot++)
    {
        const auto &w = WORLD[slot / EACH];
        while (level[slot].empty())
        {
            // A random board
            std::vector<Piece> p = {{2, 2, true}};
            Places at = {(uint8_t)roll(3)};
            const int count = w.least + roll(w.most - w.least + 1);
            for (int tries = 0; tries < 200 && (int)p.size() < count; tries++)
            {
                Piece one = {roll(N), roll(10) < 7 ? 2 : 3, roll(2) == 0};
                if (one.across && one.fixed == 2) // it would never get out of the way
                    continue;
                const int place = roll(N - one.length + 1);
                const std::string now = draw(p, at);
                bool free = true;
                for (int k = 0; k < one.length; k++)
                    free = free && now[one.across ? one.fixed * N + place + k : (place + k) * N + one.fixed] == '.';
                if (free)
                    p.push_back(one), at.push_back(place);
            }
            if ((int)p.size() < count)
                continue;
            // All it can become, and the way between them
            std::vector<Places> all = {at};
            std::unordered_map<std::string, int> known = {{draw(p, at), 0}};
            std::vector<std::vector<int>> next;
            std::vector<int> far;
            for (size_t s = 0; s < all.size() && all.size() < 30000; s++)
            {
                next.emplace_back();
                const Places here = all[s];
                const std::string map = draw(p, here);
                bool out = true;
                for (int x = here[0] + 2; x < N; x++)
                    out = out && map[2 * N + x] == '.';
                far.push_back(out ? 1 : 0);
                for (size_t i = 0; i < p.size(); i++)
                    for (int way : {-1, 1})
                        for (int to = here[i] + way;; to += way)
                        {
                            const int edge = way < 0 ? to : to + p[i].length - 1;
                            if (edge < 0 || edge >= N || map[p[i].across ? p[i].fixed * N + edge : edge * N + p[i].fixed] != '.')
                                break;
                            Places then = here;
                            then[i] = to;
                            auto added = known.insert({draw(p, then), (int)all.size()});
                            if (added.second)
                                all.push_back(then);
                            next[s].push_back(added.first->second);
                        }
            }
            if (next.size() != all.size()) // too many
                continue;
            std::vector<int> now, fits;
            for (size_t s = 0; s < all.size(); s++)
                if (far[s])
                    now.push_back(s);
            for (int moves = 2; !now.empty(); moves++)
            {
                std::vector<int> then;
                for (int s : now)
                    for (int t : next[s]) // (every move can be made backwards)
                        if (!far[t])
                            far[t] = moves, then.push_back(t);
                now.swap(then);
            }
            for (size_t s = 0; s < all.size(); s++)
                if (far[s] == want[slot])
                    fits.push_back(s);
            if (fits.empty())
                continue;
            const std::string map = draw(p, all[fits[roll(fits.size())]]);
            if (used.insert(map).second)
                level[slot] = map;
        }
        fprintf(stderr, "level %zu: %d moves\n", slot + 1, want[slot]);
    }
    puts("// Generated by tools/blocksgen.cpp - do not edit. The levels of \"Klossar\", a letter for each block and A for\n"
         "// the smiling one, and the fewest moves each takes. Included by blocks.cpp only.\n#pragma once\n\n"
         "static const struct { const char *map; uint8_t fewest; } LEVELS[] = {");
    for (size_t i = 0; i < level.size(); i++)
    {
        if (i % EACH == 0)
            printf("    // World %zu\n", i / EACH + 1);
        printf("    {");
        for (int r = 0; r < N; r++)
            printf("%s\"%s\"", r ? " " : "", level[i].substr(r * N, N).c_str());
        printf(", %d},\n", want[i]);
    }
    printf("};\n\n// Where the first 24 went, for those who had played them.\nstatic const uint8_t WAS[] = {");
    for (int k = 0; k < OLDS; k++)
        printf("%s%d", k ? ", " : "", oldAt[k]);
    puts("};");
}

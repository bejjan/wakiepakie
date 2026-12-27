// Host test for how the other one plays Memory:
//   c++ -std=c++17 -iquote src test/memory_test.cpp src/memory_rules.cpp -o build/memory_test && build/memory_test
#include "memory_rules.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

// Games of the design's. She plays too: remembers 4 cards, notices 80 %, never slips. Each turn: who
// (0: she), and the cards, a to l.
static const struct
{
    MemoryRival against;
    int room, first;
    uint32_t seed;
    const char *face, *turns;
    int pairs[2];
} GAMES[] = {
    {RIVAL_DAD, 3, 0, 1000, "110433422505",
     "0bh 1lf 0dk 1he 0fe 0bl 1ck 1jg 0lj 0ha 1hd 0gd 0ih 0ba",
     {5, 1}},
    {RIVAL_MOA, 4, 0, 1001, "030251231454",
     "0ib 1le 0kd 1ek 1cl 0hi 1bh 1dj 0lj 0gd 0fa 1ca 1if",
     {2, 4}},
    {RIVAL_DAD, 1, 0, 1002, "124043250135",
     "0di 0af 1ej 0aj 0kf 0bg 0ce 0lh",
     {6, 0}},
    {RIVAL_MOA, 1, 0, 1003, "234215145030",
     "0cd 1gl 0hc 0eg 0kd 1dj 0bi 1ld 0fi 0bk 0jl 0ad",
     {6, 0}},
    {RIVAL_DAD, 5, 1, 1004, "542301304521",
     "1ji 0bi 0kc 0fh 1dg 1aj 1el 0fl 0he",
     {4, 2}},
    {RIVAL_MOA, 5, 1, 1005, "524320314501",
     "1eg 0be 0kl 1ac 0ic 0hl 0ja 0dk 1gd 1fk",
     {4, 2}},
    {RIVAL_DAD, 3, 1, 1006, "430011354252",
     "1ab 0ef 0jh 1dh 0ja 1gl 0jl 0hi 1ca 0ia 0kh 0dc 0bg",
     {6, 0}},
    {RIVAL_MOA, 3, 1, 1007, "013502542143",
     "1lg 0cl 0hi 1bh 0dg 0bj 0ef 1ei 0fi 0ae 0kh",
     {6, 0}},
    {RIVAL_DAD, 3, 0, 1008, "202031541354",
     "0gb 1ec 0lk 1eb 0db 0hg 1ic 0fi 0je 0ka 1gk 1ca 1lh",
     {3, 3}},
    {RIVAL_MOA, 4, 0, 1009, "441231005523",
     "0bi 1cg 0ji 0ab 0hk 1de 0kd 0fg 1gh 1lc 0el 0fc",
     {5, 1}},
    {RIVAL_DAD, 1, 0, 1010, "523153002414",
     "0ic 1cl 0la 1bc 0ib 0de 1fh 0kd 0ae 0jl 0cf 0gh",
     {6, 0}},
    {RIVAL_MOA, 1, 0, 1011, "541032241305",
     "0ea 1ch 0la 0ki 1jd 0kd 0gc 1ec 0je 0hi 1bg 0ci 0fg 0bh",
     {6, 0}},
    {RIVAL_DAD, 5, 1, 1012, "033142124505",
     "1dh 0bk 1cb 1ik 0ak 0de 1ie 1lg 0dg 0fh 0jl",
     {4, 2}},
    {RIVAL_MOA, 5, 1, 1013, "024514123350",
     "1kb 0ci 1ji 1cf 1hb 1el 0al 0dk 0ge",
     {3, 3}},
    {RIVAL_DAD, 3, 1, 1014, "124340552031",
     "1fi 0kh 1cd 0kd 0af 1la 1hj 0fj 0be 1ce 1ib 1hg",
     {2, 4}},
    {RIVAL_MOA, 3, 1, 1015, "115234300452",
     "1ad 0fk 1ej 0ag 1ba 1hf 0eg 0ij 1hi 1lc 0jf 0dl 0kc",
     {4, 2}},
    {RIVAL_DAD, 3, 0, 1016, "320142304551",
     "0aj 1ib 0dh 1kc 0hc 0fi 1ei 1lj 0dl 0ab 1gk 0fb 0ga 0jk",
     {5, 1}},
    {RIVAL_MOA, 4, 0, 1017, "331404255012",
     "0hf 1jb 0ab 0df 0lj 1ci 0hi 0jk 1cl 0kc 0ej 0gl",
     {6, 0}},
    {RIVAL_DAD, 1, 0, 1018, "020343151254",
     "0ca 0gi 0ef 1df 1hj 0kh 0le 0bj",
     {5, 1}},
    {RIVAL_MOA, 1, 0, 1019, "214335020145",
     "0jg 1hc 0ah 0fl 0de 0ik 1jc 0kc 0gb 1ij 0gi 0bj",
     {6, 0}},
    {RIVAL_DAD, 5, 1, 1020, "501221045334",
     "1eb 0hf 1ed 1ic 0fc 0ai 0lh 0bj 1gb 1kj",
     {3, 3}},
    {RIVAL_MOA, 5, 1, 1021, "140045332125",
     "1di 0he 1fj 0lf 0ki 0be 0jg 1aj 1cd 1gh",
     {3, 3}},
    {RIVAL_DAD, 3, 1, 1022, "213454205310",
     "1le 0hl 0ci 1ei 1ag 1bf 0cj 0kb 0df",
     {4, 2}},
    {RIVAL_MOA, 3, 1, 1023, "533042514201",
     "1gl 0ib 1hl 1ia 0ag 0ei 0cb 0fk 1jf 1dk",
     {3, 3}},
};

static uint32_t dice;
static long below(long n)
{
    dice = dice * 1103515245 + 12345;
    return (dice >> 16) % n;
}

// Plays a game and writes its turns.
static void play(MemoryPlayer her, MemoryPlayer other, int who, const uint8_t *face, int *pairs, char *turns)
{
    MemoryPlayer *const both[] = {&her, &other};
    uint16_t down = (1 << MEMORY_CARDS) - 1, up = 0;
    const char *space = "";
    pairs[0] = pairs[1] = 0;
    while (down)
    {
        for (const MemoryPlayer *p : both) // nobody knows of a card that hasn't been turned up, or is gone
        {
            assert(p->count <= p->room);
            for (int i = 0; i < p->count; i++)
                assert(up >> p->known[i] & 1 && down >> p->known[i] & 1);
        }
        int a, b;
        memoryTurn(*both[who], both, 2, face, down, below, &a, &b);
        assert(a != b && down >> a & 1 && down >> b & 1);
        up |= 1 << a | 1 << b;
        turns += snprintf(turns, 6, "%s%d%c%c", space, who, 'a' + a, 'a' + b);
        space = " ";
        if (face[a] != face[b])
        {
            who = !who;
            continue;
        }
        pairs[who]++;
        down &= ~(1 << a | 1 << b);
        for (MemoryPlayer *p : both)
            memoryGone(*p, a, b);
    }
}

static const MemoryPlayer HER = {4, 80, 0, 0, {}};

int main()
{
    uint8_t face[MEMORY_CARDS];
    static char turns[4000];
    int pairs[2];
    for (const auto &g : GAMES)
    {
        dice = g.seed;
        memoryDeal(face, below);
        for (int i = 0; i < MEMORY_CARDS; i++)
            assert(face[i] == g.face[i] - '0');
        play(HER, memoryPlayer(g.against, g.room), g.first, face, pairs, turns);
        if (strcmp(turns, g.turns))
            printf("%u: %s\nwant %s\n", (unsigned)g.seed, turns, g.turns);
        assert(!strcmp(turns, g.turns) && pairs[0] == g.pairs[0] && pairs[1] == g.pairs[1]);
    }

    // 3600 games against each, twelve in a row as they adjust: won, a draw, lost, as in the design's recipe.
    static const int WANT[RIVALS][3] = {{2397, 579, 624}, {2035, 660, 905}};
    for (int who = 0; who < RIVALS; who++)
    {
        int got[3] = {};
        dice = 20261225;
        for (int series = 0; series < 300; series++)
        {
            MemoryScore s;
            memoryScoreReset(s, (MemoryRival)who);
            bool she = true;
            for (int i = 0; i < 12; i++)
            {
                memoryDeal(face, below);
                play(HER, memoryPlayer((MemoryRival)who, s.room), !she, face, pairs, turns);
                const MemoryResult r = pairs[0] > pairs[1] ? MEMORY_WON : pairs[0] < pairs[1] ? MEMORY_LOST : MEMORY_DRAW;
                got[1 - r]++;
                memoryAdjust(s, (MemoryRival)who, r);
                she = memorySheStarts(r, she);
            }
        }
        printf("%s: won %d, a draw %d, lost %d\n", who ? "Moa" : "Dad", got[0], got[1], got[2]);
        assert(!memcmp(got, WANT[who], sizeof(got)));
    }

    // Saved and back, and what isn't that.
    MemoryScore s[RIVALS], back[RIVALS];
    memoryScoreReset(s[0], RIVAL_DAD), memoryScoreReset(s[1], RIVAL_MOA);
    for (int i = 0; i < 301; i++)
        memoryAdjust(s[0], RIVAL_DAD, MEMORY_WON);
    for (int i = 0; i < 9; i++)
        memoryAdjust(s[1], RIVAL_MOA, MEMORY_LOST);
    assert(s[0].won == 301 && s[0].room == 5 && s[0].row == 1 && s[1].won == 0 && s[1].room == 1);
    uint8_t saved[MEMORY_BYTES], record;
    memoryPack(s, 11, saved);
    memoryUnpack(back, &record, saved, sizeof(saved));
    assert(record == 11 && back[0].won == 301 && back[0].room == 5 && back[0].row == 1 && back[1].room == 1);
    memoryUnpack(back, &record, saved, 3);
    assert(!record && !back[0].won && back[0].room == 3 && back[1].room == 4);
    memset(saved, 0xFF, sizeof(saved));
    memoryUnpack(back, &record, saved, sizeof(saved));
    assert(back[0].room == 3 && back[1].room == 4 && back[1].row < 2);
    puts("memory: all tests passed");
}

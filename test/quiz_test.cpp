// Host test for the rules of "Pappa frågar":
//   c++ -std=c++17 -iquote src test/quiz_test.cpp src/quiz_rules.cpp src/memory_rules.cpp -o build/quiz_test && build/quiz_test
#include "quiz_rules.h"

#include <assert.h>
#include <initializer_list>
#include <stdio.h>
#include <string.h>

// The tune of each question in Swedish, as it was for the games below; -1: none.
static const int8_t TUNES[QUIZ_PLACES][8] = {
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {0, 1, 2, 3, 4, 5, 6, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, 8, -1, -1, -1, 9, -1, 10},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    {-1, 11, 12, 13, 1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
};

// Games of the design's, against mom. She knows 60, 35 and 15 %, picks any place and guesses otherwise.
// Each turn: who (0: she), the place (a to l), the question, the order of the answers on the screen, the
// answer, and the other one's.
static const struct
{
    bool fresh; // nothing asked before; otherwise it goes on from the one above
    uint32_t seed;
    int skill, first;
    const char *turns;
    int stars[2];
} GAMES[] = {
    {true, 3000, 0, 0,
     "0l51200- 1g412020 0h201220 1a21020- 0i21020- 1f61020- 0d20210- 1k21200- 0c701212 1e52010- 0b412020 1j120120",
     {12, 11}},
    {false, 3001, -3, 0,
     "0j510210 1e61200- 0h12100- 1d112010 0i412020 1k42010- 0b52100- 1a01020- 0g00210- 1c221010 0f120120 1l12100-",
     {7, 17}},
    {false, 3002, 3, 0,
     "0l621020 1e12100- 0f32010- 1j212021 0b202110 1h31200- 0k002110 1c502120 0a42010- 1g30210- 0i51020- 1d51200-",
     {7, 14}},
    {false, 3003, 1, 0,
     "0c30210- 1f501221 0h521020 1j701220 0l41020- 1e31020- 0d621021 1i320112 0k720112 1a30210- 0b710220 1g62010-",
     {7, 8}},
    {false, 3004, 0, 1,
     "1e71020- 0f021020 1h720120 0j421021 1c42010- 0d020121 1k501212 0b312010 1a72010- 0g220110 1i612020 0l202120",
     {5, 12}},
    {false, 3005, -3, 1,
     "1c12010- 0k321012 1l32100- 0i712020 1h420121 0f212010 1b120120 0e40210- 1a120110 0j30210- 1d412010 0g10120-",
     {10, 9}},
    {false, 3006, 3, 1,
     "1f70210- 0k610212 1b01020- 0a601220 1e02100- 0l001210 1h01200- 0d30210- 1i021012 0c61020- 1g72010- 0j62010-",
     {5, 13}},
    {false, 3007, 1, 1,
     "1h621010 0a50210- 1f401220 0g51020- 1d712010 0c01200- 1l701220 0j001210 1e22100- 0b60210- 1k10210- 0i101220",
     {13, 11}},
    {false, 3008, 0, 0,
     "0j620121 1d32100- 0f621021 1h40210- 0c312020 1b502110 0e40120- 1l60120- 0a21020- 1g00210- 0k42010- 1i401220",
     {10, 9}},
    {false, 3009, -3, 0,
     "0h512021 1b612010 0k120121 1g401210 0d612012 1a60210- 0j001210 1c110221 0l112010 1e10120- 0f520110 1i712012",
     {3, 11}},
    {false, 3010, 3, 0,
     "0k22100- 1j72100- 0f402120 1a30120- 0i221012 1d70120- 0l521012 1c22010- 0g32100- 1e712020 0b72010- 1h32010-",
     {8, 10}},
    {false, 3011, 1, 0,
     "0a50120- 1d50210- 0c02100- 1g50210- 0b31020- 1f302121 0e521012 1l220120 0k712010 1h210220 0i302121 1j312021",
     {8, 6}},
    {true, 3012, 0, 1,
     "1c41200- 0a221021 1f320120 0e701210 1k602112 0l01200- 1h721010 0d10210- 1g42010- 0j10210- 1i70120- 0b220121",
     {11, 8}},
    {false, 3013, -3, 1,
     "1b010210 0i20210- 1j212021 0d321010 1a601220 0k121010 1e520121 0g121020 1l221012 0c62100- 1h501220 0f602120",
     {8, 8}},
    {false, 3014, 3, 1,
     "1d001220 0g22100- 1b52100- 0f102112 1a41020- 0i31020- 1e621020 0j62010- 1k302121 0c101212 1l120121 0h02010-",
     {13, 2}},
    {false, 3015, 1, 1,
     "1f202120 0b70120- 1d510212 0c22010- 1h302120 0a10120- 1l710221 0k71200- 1g61020- 0i41200- 1e220110 0j402120",
     {15, 5}},
    {false, 3016, 0, 0,
     "0i61020- 1b41200- 0h402120 1j00210- 0k41200- 1d720112 0c01020- 1f52010- 0g301210 1a001210 0e420110 1l51020-",
     {8, 15}},
    {false, 3017, -3, 0,
     "0g720110 1j521020 0b610212 1f401210 0e012020 1l41200- 0a520120 1d41020- 0c51200- 1h602120 0k21200- 1i002112",
     {11, 9}},
    {false, 3018, 3, 0,
     "0i10210- 1j31020- 0f02010- 1b312010 0c70120- 1h20210- 0l602120 1e10120- 0d22010- 1g50210- 0k52010- 1a71200-",
     {11, 13}},
    {false, 3019, 1, 0,
     "0l321010 1g01020- 0b121010 1j70210- 0i50120- 1k012021 0d60120- 1a30120- 0h121021 1c32100- 0e302121 1f702110",
     {6, 11}},
    {false, 3020, 0, 1,
     "1b22010- 0k310220 1g720112 0a21200- 1h62010- 0l61020- 1c20120- 0e520120 1d22100- 0i201210 1j62100- 0f321010",
     {4, 18}},
    {false, 3021, -3, 1,
     "1l012020 0i42100- 1f112021 0a120121 1g321021 0c70120- 1k612021 0j002121 1d31200- 0b12010- 1e402112 0h30210-",
     {10, 1}},
    {false, 3022, 3, 1,
     "1b42100- 0h71200- 1g61200- 0c31020- 1l42100- 0j12100- 1k102120 0e121012 1f50210- 0a020120 1i30210- 0d40210-",
     {10, 12}},
    {false, 3023, 1, 1,
     "1e601212 0k72010- 1a70210- 0b521021 1c60120- 0g41200- 1l112020 0d621010 1i51020- 0f012020 1h12010- 0j421012",
     {8, 10}},
};

static uint32_t dice;
static long below(long n)
{
    dice = dice * 1103515245 + 12345;
    return (dice >> 16) % n;
}

static int answer(int who, int stars, int skill, int wrong)
{
    static const int SHE_KNOWS[] = {60, 35, 15};
    if (who)
        return quizMomAnswers(stars, skill, wrong, below);
    if (below(100) < SHE_KNOWS[stars - 1])
        return 0;
    int left[3], n = 0;
    for (int i = 0; i < 3; i++)
        if (i != wrong)
            left[n++] = i;
    return left[below(n)];
}

static void games()
{
    QuizMemory m;
    for (const auto &g : GAMES)
    {
        if (g.fresh)
            quizReset(m);
        dice = g.seed;
        uint16_t left = (1 << QUIZ_PLACES) - 1, played = 0;
        int who = g.first, got[2] = {0, 0};
        char turns[120] = "", *at = turns;
        while (left)
        {
            const int place = quizMomPicks(left, below), stars = quizStars(QUIZ_MEDIUM, place);
            left &= ~(1 << place);
            const int q = quizPick(m, place, 8, TUNES[place], &played, below);
            uint8_t order[3];
            quizShuffle(order, below);
            const int a = answer(who, stars, g.skill, -1), b = a ? answer(!who, stars, g.skill, a) : -1;
            if (!a || !b)
                got[a ? !who : who] += stars;
            at += snprintf(at, turns + sizeof(turns) - at, "%s%d%c%d%d%d%d%d%c", at > turns ? " " : "", who, 'a' + place, q, order[0], order[1], order[2], a,
                          b < 0 ? '-' : '0' + b);
            who = !who;
        }
        assert(!strcmp(turns, g.turns));
        assert(got[0] == g.stars[0] && got[1] == g.stars[1]);
    }
}

// None comes back until all of them have been asked, and then not the latest one; nor a tune in a game.
static void questions()
{
    static const int8_t NONE[QUIZ_MOST] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    for (int count : {2, 8, QUIZ_MOST})
    {
        QuizMemory m;
        quizReset(m);
        uint16_t played = 0;
        for (int round = 0, last = -1; round < 200; round++)
        {
            uint32_t seen = 0;
            for (int i = 0; i < count; i++)
            {
                const int q = quizPick(m, 3, count, NONE, &played, below);
                assert(q >= 0 && q < count && q != last && !(seen >> q & 1));
                seen |= 1u << q, last = q;
            }
        }
        assert(!played);
    }
    for (int i = 0; i < 2000; i++)
    {
        QuizMemory m;
        quizReset(m);
        uint16_t played = 0;
        bool heard[16] = {};
        for (int place : {2, 6, 10, 2, 6, 10})
        {
            const int q = quizPick(m, place, 8, TUNES[place], &played, below), t = TUNES[place][q];
            assert(t < 0 || !heard[t]);
            if (t >= 0)
                heard[t] = true;
        }
    }
}

// On the easy level the three in a column are from the same eight: never the same one twice in a game,
// also when all have been asked and it starts over.
static void easy()
{
    static const int8_t *const SUNG = TUNES[2];
    QuizMemory m;
    quizReset(m);
    for (int game = 0; game < 3000; game++)
    {
        uint16_t taken = 0, played = 0;
        for (int i = 0; i < 3; i++)
        {
            const int slot = quizSlot(QUIZ_EASY, 2, quizStars(QUIZ_EASY, 2 + i * QUIZ_CATEGORIES));
            const int q = quizPick(m, slot, 8, SUNG, &played, below, taken);
            assert(slot == 2 && q >= 0 && q < 8 && !(taken >> q & 1));
            taken |= 1 << q;
        }
    }
    int all = 0;
    for (int i = 0; i < QUIZ_PLACES; i++)
        all += quizStars(QUIZ_EASY, i);
    assert(all == 12);
}

// Four topics a game, in order, with at least two new ones; and all of them come up.
static void topics()
{
    QuizMemory m;
    quizReset(m);
    assert(m.level == QUIZ_MEDIUM);
    m.level = QUIZ_HARD;
    int games[QUIZ_TOPICS] = {};
    for (int i = 0; i < 8000; i++)
    {
        const uint8_t before = m.at[QUIZ_HARD].topics;
        uint8_t topic[QUIZ_CATEGORIES], now = 0;
        quizTopics(m, topic, below);
        int fresh = 0;
        for (int c = 0; c < QUIZ_CATEGORIES; c++)
        {
            assert(topic[c] < QUIZ_TOPICS && (!c || topic[c] > topic[c - 1]));
            now |= 1 << topic[c], fresh += !(before >> topic[c] & 1), games[topic[c]]++;
        }
        assert(now == m.at[QUIZ_HARD].topics && fresh >= 2);
    }
    for (int n : games)
        assert(n > 3600 && n < 4400);
    assert(!m.at[QUIZ_EASY].topics && !m.at[QUIZ_MEDIUM].topics); // each level has its own
    bool used[QUIZ_SLOTS] = {}; // each topic has its own three, and three more for the hard level
    for (QuizLevel level : {QUIZ_MEDIUM, QUIZ_HARD})
        for (int topic = 0; topic < QUIZ_TOPICS; topic++)
            for (int stars = 1; stars <= 3; stars++)
            {
                const int slot = quizSlot(level, topic, stars);
                assert(slot >= 0 && slot < QUIZ_SLOTS && !used[slot] && quizStars(level, slot % QUIZ_PLACES) == stars);
                used[slot] = true;
            }
    for (int topic = 0; topic < QUIZ_TOPICS; topic++)
        assert(quizSlot(QUIZ_EASY, topic, 1) == quizSlot(QUIZ_MEDIUM, topic, 1));
}

static void mom()
{
    QuizMemory::Played p = {};
    quizAdjust(p, MEMORY_WON);
    assert(!p.skill && p.row == 1);
    quizAdjust(p, MEMORY_WON);
    assert(p.skill == 1 && !p.row);
    quizAdjust(p, MEMORY_WON), quizAdjust(p, MEMORY_DRAW), quizAdjust(p, MEMORY_WON);
    assert(p.skill == 1 && p.row == 1);
    for (int i = 0; i < 10; i++)
        quizAdjust(p, MEMORY_LOST);
    assert(p.skill == -3 && !p.row);
    for (int i = 0; i < 20; i++)
        quizAdjust(p, MEMORY_WON);
    assert(p.skill == 3);
    for (int wrong : {-1, 1, 2}) // never the one that's crossed out
        for (int i = 0; i < 500; i++)
        {
            const int a = quizMomAnswers(1 + i % 3, i % 7 - 3, wrong, below);
            assert(a >= 0 && a < 3 && a != wrong);
        }
}

static void saving()
{
    QuizMemory m, back;
    quizReset(m);
    m.asked[0] = 0x8001, m.asked[11] = 0x7FFE, m.last[11] = 14, m.asked[23] = 0x0102, m.last[23] = 8;
    m.asked[47] = 0x000F, m.last[47] = 3, m.level = QUIZ_HARD;
    m.at[QUIZ_EASY] = {12, 2, 0, 0x0F}, m.at[QUIZ_MEDIUM] = {24, -3, 1, 0x93}, m.at[QUIZ_HARD] = {7, 0, 1, 0xF0};
    uint8_t bytes[QUIZ_BYTES];
    quizPack(m, bytes);
    quizUnpack(back, bytes, sizeof(bytes));
    assert(!memcmp(&m, &back, sizeof(m)));
    quizUnpack(back, bytes, 5);
    assert(!back.at[QUIZ_MEDIUM].record && !back.asked[0] && back.last[0] == NO_QUESTION && back.level == QUIZ_MEDIUM);

    // From the versions with one level: nothing she has done is lost, it belongs to the middle one now.
    for (int slots : {QUIZ_SLOTS / 2, QUIZ_PLACES})
    {
        const bool eight = slots > QUIZ_PLACES;
        uint8_t old[1 + 3 * QUIZ_SLOTS + 4];
        const int size = 1 + 3 * slots + (eight ? 4 : 3);
        memcpy(old, bytes, 1 + 3 * slots), memcpy(old + 1 + 3 * slots, bytes + 1 + 3 * QUIZ_SLOTS + 4, 4);
        old[0] = eight ? 2 : 1;
        quizUnpack(back, old, size);
        const QuizMemory::Played &p = back.at[QUIZ_MEDIUM];
        assert(back.asked[0] == 0x8001 && back.last[11] == 14 && p.record == 24 && p.skill == -3 && p.row == 1);
        assert(p.topics == (eight ? 0x93 : 0) && back.asked[23] == (eight ? 0x0102 : 0) && back.last[23] == (eight ? 8 : NO_QUESTION));
        assert(!back.asked[47] && back.last[47] == NO_QUESTION && back.level == QUIZ_MEDIUM);
        assert(!back.at[QUIZ_EASY].record && !back.at[QUIZ_HARD].record && !back.at[QUIZ_HARD].skill);
    }
    bytes[0] = 9;
    quizUnpack(back, bytes, sizeof(bytes));
    assert(!back.at[QUIZ_MEDIUM].record);
}

int main()
{
    games();
    questions();
    easy();
    topics();
    mom();
    saving();
    puts("quiz: all tests passed");
}

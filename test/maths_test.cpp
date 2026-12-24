// Host tests for maths.cpp: the questions, points, cups and races of "Matte".
//   c++ -std=c++17 -I. test/maths_test.cpp maths.cpp -o build/maths_test && build/maths_test
#include "maths.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static long below(long n) { return rand() % n; }

static void questions()
{
    for (int level = 1; level <= MATHS_LEVELS; level++)
        for (int way = 0; way < WAYS; way++)
            for (int i = 0; i < 20000; i++)
            {
                MathsQuestion q;
                mathsAsk(q, level, (MathsWay)way, below);
                int right = 0;
                for (int k = 0; k < MATHS_OPTIONS; k++)
                {
                    assert(q.options[k] <= 100);
                    right += q.options[k] == q.answer;
                    for (int j = 0; j < k; j++)
                        assert(q.options[j] != q.options[k]);
                }
                assert(right == 1 && q.garment < 3);
                assert(!q.pictures || (way == WAY_PRACTICE && level != 10 && q.a <= 10));
                switch (q.sum)
                {
                case SUM_COUNT: assert(level == 1 && way == WAY_PRACTICE && q.answer == q.a); break;
                case SUM_PLUS: assert(q.a && q.b && q.answer == q.a + q.b); break;
                case SUM_MINUS: assert(q.b && q.b < q.a && q.answer == q.a - q.b); break;
                case SUM_TEN: assert(q.answer == 10 - q.a); break;
                case SUM_TIMES: assert(q.answer == q.a * q.b && (!q.pictures || (q.a <= 3 && q.b <= 4))); break;
                case SUM_SHARE: assert(q.a % q.b == 0 && q.answer == q.a / q.b); break;
                }
            }
    char text[24];
    auto shows = [&text](MathsQuestion q, bool whole, bool solved, const char *want) {
        mathsText(q, whole, solved, text, sizeof(text));
        assert(!strcmp(text, want));
    };
    shows({SUM_MINUS, 8, 3, 5, {}, 0, true}, true, false, "8 - 3 = ?");
    shows({SUM_MINUS, 8, 3, 5, {}, 0, true}, true, true, "8 - 3 = 5");
    shows({SUM_TIMES, 3, 4, 12, {}, 0, true}, false, false, "3 · 4");
    shows({SUM_TEN, 7, 3, 3, {}, 0, true}, false, false, "7 + ? = 10"); // (never without what it should be)
    shows({SUM_TEN, 7, 3, 3, {}, 0, true}, true, true, "7 + 3 = 10");
}

static void scores()
{
    assert(mathsPoints(1) == 10 && mathsPoints(2) == 10 && mathsPoints(3) == 20 && mathsPoints(5) == 20 && mathsPoints(6) == 30);
    MathsScores s, t;
    mathsReset(s);
    assert(mathsCups(s) == 0 && s.chosen == 1 && mathsBest(s, 1, PLAYER_DAD) == 300 && mathsBest(s, 1, PLAYER_MOA) == 40);
    assert(mathsBest(s, 1, PLAYER_STAR) == 0);
    assert(!mathsEarn(s, 1, 290) && mathsCups(s) == 0 && mathsEarn(s, 1, 30) && mathsCups(s) == 1 && !mathsEarn(s, 1, 10));
    assert(mathsTotal(s) == 330);

    assert(mathsRecord(s, 1, PLAYER_STAR, 200) && !mathsRecord(s, 1, PLAYER_STAR, 200) && !mathsRecord(s, 1, PLAYER_STAR, 90));
    assert(mathsBest(s, 1, PLAYER_STAR) == 200);
    assert(mathsRecord(s, 1, PLAYER_DAD, 120) && mathsBest(s, 1, PLAYER_DAD) == 120); // lower than his stand-in
    assert(!mathsRecord(s, 1, PLAYER_MOA, 0) && mathsBest(s, 1, PLAYER_MOA) == 0);

    assert(mathsPace(s, 2) == 5000);
    for (int i = 0; i < 9; i++)
        mathsTimed(s, 2, 3000);
    assert(mathsPace(s, 2) == 5000); // not enough of them
    mathsTimed(s, 2, 3000);
    assert(mathsPace(s, 2) == 3000);
    for (int i = 0; i < 100; i++)
        mathsTimed(s, 2, 8000);
    assert(mathsPace(s, 2) > 7500 && mathsPace(s, 2) <= 8000);

    uint8_t saved[MATHS_BYTES + 4];
    memset(saved, 0xEE, sizeof(saved));
    s.level[0].stars = 5, s.chosen = 2;
    mathsRaced(s, true);
    mathsPack(s, saved);
    assert(saved[MATHS_BYTES] == 0xEE && mathsUnpack(t, saved, MATHS_BYTES));
    assert(t.chosen == 2 && t.dad == 110 && t.level[0].stars == 5 && mathsTotal(t) == 330 && mathsPace(t, 2) == mathsPace(s, 2));
    assert(mathsBest(t, 1, PLAYER_DAD) == 120 && mathsBest(t, 1, PLAYER_STAR) == 200 && mathsBest(t, 2, PLAYER_DAD) == 300);
    assert(!mathsUnpack(t, saved, MATHS_BYTES - 1));
    saved[1] = 3; // that one is locked
    assert(!mathsUnpack(t, saved, MATHS_BYTES) && t.chosen == 2);
    saved[1] = 2, saved[0] = 9;
    assert(!mathsUnpack(t, saved, MATHS_BYTES));
}

// She takes 2 to 10 seconds, 6 on average, and one answer in ten is wrong, which costs a second.
static void races()
{
    MathsScores s;
    mathsReset(s);
    for (int i = 0; i < 20; i++)
        mathsTimed(s, 1, 6000);
    int won = 0, moa = 0;
    const int RACES = 20000;
    for (int i = 0; i < RACES; i++)
    {
        uint32_t time[PLAYERS] = {};
        for (int right = 0; right < MATHS_QUESTIONS;)
        {
            const bool ok = below(10) > 0;
            time[PLAYER_STAR] += 2000 + below(8001) + (ok ? 0 : 1000);
            right += ok;
        }
        for (MathsPlayer who : {PLAYER_DAD, PLAYER_MOA})
            for (int k = 0; k < MATHS_QUESTIONS; k++)
                time[who] += mathsStep(s, 1, who, below);
        const bool first = time[PLAYER_STAR] <= time[PLAYER_DAD] && time[PLAYER_STAR] <= time[PLAYER_MOA];
        won += first;
        moa += time[PLAYER_MOA] < time[PLAYER_STAR] && time[PLAYER_MOA] < time[PLAYER_DAD];
        mathsRaced(s, first);
        assert(s.dad >= 100 && s.dad <= 140);
    }
    printf("maths: she wins %d %% of the races, Moa %d\n", won * 100 / RACES, moa);
    assert(won > RACES * .6 && won < RACES * .72 && moa < RACES / 200);
}

int main()
{
    questions();
    scores();
    races();
    puts("maths: all tests passed");
}

// Host tests for maths.cpp: the questions, points, cups and races of "Matte".
//   c++ -std=c++17 -iquote src test/maths_test.cpp src/maths.cpp -o build/maths_test && build/maths_test
#include "maths.h"

#include <cassert>
#include <cmath>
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
    assert(mathsCups(s, WAY_BLITZ) == 0 && s.chosen[WAY_BLITZ] == 1 && s.open[WAY_DUEL] == 1);
    assert(mathsBest(s, 1, PLAYER_DAD) == 450 && mathsBest(s, 1, PLAYER_MOA) == 40);
    assert(mathsBest(s, 1, PLAYER_STAR) == 0);
    // Each game has its own levels.
    assert(!mathsEarn(s, 1, 290) && mathsCups(s, WAY_PRACTICE) == 0 && s.open[WAY_PRACTICE] == 1);
    assert(mathsEarn(s, 1, 30) && mathsHas(s, 1, WAY_PRACTICE) && s.open[WAY_PRACTICE] == 2 && !mathsEarn(s, 1, 10));
    assert(s.level[0].points == 330 && !mathsHas(s, 1, WAY_BLITZ) && s.open[WAY_BLITZ] == 1 && s.open[WAY_DUEL] == 1);
    assert(mathsWin(s, 1, WAY_DUEL) && !mathsWin(s, 1, WAY_DUEL) && mathsWin(s, 2, WAY_DUEL));
    assert(s.open[WAY_DUEL] == 3 && mathsCups(s, WAY_DUEL) == 2 && mathsCups(s, WAY_PRACTICE) == 1);
    s.open[WAY_BLITZ] = 5; // opened before: one that's won again further back opens nothing
    assert(mathsWin(s, 2, WAY_BLITZ) && s.open[WAY_BLITZ] == 5 && mathsWin(s, 5, WAY_BLITZ) && s.open[WAY_BLITZ] == 6);
    s.open[WAY_BLITZ] = 10;
    assert(mathsWin(s, 10, WAY_BLITZ) && s.open[WAY_BLITZ] == 10);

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
    s.chosen[WAY_DUEL] = 3, s.chosen[WAY_BLITZ] = 7;
    mathsRaced(s, true);
    mathsPack(s, saved);
    assert(saved[MATHS_BYTES] == 0xEE && mathsUnpack(t, saved, MATHS_BYTES));
    assert(t.chosen[WAY_DUEL] == 3 && t.chosen[WAY_BLITZ] == 7 && t.chosen[WAY_PRACTICE] == 1 && t.dad == 110);
    assert(t.open[WAY_DUEL] == 3 && t.open[WAY_BLITZ] == 10 && t.level[0].cups == 5 && t.level[0].points == 330);
    assert(mathsPace(t, 2) == mathsPace(s, 2));
    assert(mathsBest(t, 1, PLAYER_DAD) == 120 && mathsBest(t, 1, PLAYER_STAR) == 200 && mathsBest(t, 2, PLAYER_DAD) == 850);
    assert(!mathsUnpack(t, saved, MATHS_BYTES - 1));
    saved[2 + 2 * WAY_DUEL] = 4; // that one is locked
    assert(!mathsUnpack(t, saved, MATHS_BYTES) && t.chosen[WAY_DUEL] == 3);
    saved[2 + 2 * WAY_DUEL] = 3, saved[0] = 9;
    assert(!mathsUnpack(t, saved, MATHS_BYTES));
}

static void crown()
{
    MathsScores s;
    mathsReset(s);
    for (int way = 0; way < WAYS; way++)
        for (int i = 1; i <= MATHS_LEVELS; i++)
        {
            assert(!mathsCrowned(s) && mathsCups(s, (MathsWay)way) == i - 1);
            assert(mathsWin(s, i, (MathsWay)way));
        }
    assert(mathsCrowned(s) && mathsCups(s, WAY_PRACTICE) == MATHS_LEVELS);
}

// Her five best on a level, with dad and Moa among them.
static void lists()
{
    MathsScores s, t;
    mathsReset(s);
    MathsRow row[MATHS_LIST];
    auto plays = [&](int score) {
        mathsRecord(s, 1, PLAYER_STAR, score);
        return mathsList(s, 1, score, row);
    };
    auto is = [&row](int i, MathsPlayer who, int score, int place, bool now) {
        assert(row[i].who == who && row[i].score == score && row[i].place == place && row[i].now == now);
    };
    assert(plays(0) == 3); // dad has 450 and Moa 40
    is(0, PLAYER_DAD, 450, 1, false), is(1, PLAYER_MOA, 40, 2, false), is(2, PLAYER_STAR, 0, 0, true);
    assert(plays(40) == 3);
    is(1, PLAYER_MOA, 40, 2, false), is(2, PLAYER_STAR, 40, 3, true); // as many as Moa isn't past Moa
    assert(plays(500) == 4);
    is(0, PLAYER_STAR, 500, 1, true), is(1, PLAYER_DAD, 450, 2, false), is(3, PLAYER_STAR, 40, 4, false);
    assert(plays(300) == 5 && plays(300) == 5);
    is(2, PLAYER_STAR, 300, 3, false), is(3, PLAYER_STAR, 300, 4, true), is(4, PLAYER_MOA, 40, 5, false);
    assert(plays(20) == 5); // too low: it takes the last row
    is(3, PLAYER_STAR, 300, 4, false), is(4, PLAYER_STAR, 20, 0, true);
    for (int score : {900, 700, 800, 600})
        assert(plays(score) == 5);
    is(0, PLAYER_STAR, 900, 1, false), is(3, PLAYER_STAR, 600, 4, true), is(4, PLAYER_STAR, 500, 5, false);
    assert(mathsBest(s, 1, PLAYER_STAR) == 900);

    uint8_t saved[MATHS_BYTES];
    mathsPack(s, saved);
    assert(mathsUnpack(t, saved, MATHS_BYTES) && mathsList(t, 1, 700, row) == 5);
    is(0, PLAYER_STAR, 900, 1, false), is(2, PLAYER_STAR, 700, 3, true), is(4, PLAYER_STAR, 500, 5, false);
    assert(mathsBest(t, 2, PLAYER_STAR) == 0 && mathsBest(t, 10, PLAYER_DAD) == mathsBest(s, 10, PLAYER_DAD));

    assert(mathsList(t, 1, -1, row) == 5 && !row[0].now && !row[2].now); // only to look at
    assert(mathsList(t, 3, -1, row) == 2);

    // Saved before there was a list: 13 bytes for a level.
    const int OLD = 3 + MATHS_LEVELS * 13;
    uint8_t old[OLD] = {1, 2, 115};
    old[5] = 1 << WAY_PRACTICE | 1 << WAY_DUEL;
    old[3] = 330 & 255, old[4] = 330 >> 8, old[6] = 700 & 255, old[7] = 700 >> 8, old[12] = 1;
    old[16] = 90, old[19] = 1200 & 255, old[20] = 1200 >> 8, old[25] = 1;
    assert(mathsUnpack(t, old, OLD) && t.level[0].points == 330 && t.level[1].points == 90);
    for (int i = 0; i < WAYS; i++) // what was open still is, in all the games
        assert(t.chosen[i] == 2 && t.open[i] == 2);
    assert(mathsHas(t, 1, WAY_PRACTICE) && mathsHas(t, 1, WAY_BLITZ) && mathsHas(t, 1, WAY_DUEL)); // 700 is past dad's
    assert(!mathsHas(t, 2, WAY_PRACTICE) && mathsHas(t, 2, WAY_BLITZ) && !mathsHas(t, 2, WAY_DUEL));
    assert(mathsBest(t, 1, PLAYER_STAR) == 700 && mathsBest(t, 2, PLAYER_STAR) == 1200);
    assert(mathsList(t, 1, 700, row) == 3);
    assert(!mathsUnpack(t, old, OLD - 1) && !mathsUnpack(t, old, 0));
    old[1] = 3; // it was locked
    assert(!mathsUnpack(t, old, OLD));
    old[1] = 2, old[0] = 2;
    assert(!mathsUnpack(t, old, OLD));
    // And before each game had its own levels: with the list, 21 bytes.
    uint8_t two[3 + MATHS_LEVELS * 21] = {2, 3, 115};
    for (int i = 0; i < 2; i++) // two levels with their points
        two[3 + 21 * i] = 300 & 255, two[4 + 21 * i] = 300 >> 8;
    two[3 + 21 * 2 + 9] = 40, two[3 + 21 * 2 + 3] = 50, two[3 + 21 * 2 + 17] = 1;
    assert(mathsUnpack(t, two, sizeof(two)) && t.chosen[WAY_BLITZ] == 3 && t.open[WAY_BLITZ] == 3);
    assert(mathsCups(t, WAY_PRACTICE) == 2 && mathsCups(t, WAY_BLITZ) == 0 && mathsList(t, 3, 40, row) == 4);
    is(2, PLAYER_STAR, 50, 3, false), is(3, PLAYER_STAR, 40, 4, true);
}

static void blitz()
{
    MathsBlitz b = {};
    auto answer = [&b](int level, bool right, int ms, int gained, int times, bool up, bool quick) {
        mathsBlitz(b, level, right, ms);
        assert(b.gained == gained && b.times == times && b.up == up && b.quick == quick);
    };
    answer(1, true, 4000, 10, 1, false, false); // it has 4 s
    assert(mathsCharged(b) > .3f && mathsCharged(b) < .34f);
    answer(1, true, 2000, 30, 2, true, true); // quick: charges twice, and 1.375 times as much
    answer(1, true, 9000, 20, 2, false, false);
    answer(1, true, 4000, 20, 2, false, false);
    answer(1, true, 4000, 30, 3, true, false);
    answer(1, false, 100, 0, 2, false, false); // one step back, not all of them
    assert(b.points == 110 && b.charge == 6 && mathsCharged(b) == 0);
    answer(1, false, 4000, 0, 1, false, false);
    answer(1, false, 4000, 0, 1, false, false);
    answer(7, true, 14000, 70, 2, true, false); // a harder level is worth more, and charges more
    answer(7, true, 0, 35 * 4 * 5 / 2, 4, true, true); // two steps at once
    for (int i = 0; i < 100; i++)
        mathsBlitz(b, 1, true, 4000);
    assert(b.times == BLITZ_MOST && b.charge == 110 && mathsCharged(b) == 1);
    // At the last step too, every bit quicker is worth more.
    int last = 0;
    for (int ms = 5000; ms >= 500; ms -= 250)
    {
        mathsBlitz(b, 2, true, ms);
        assert(ms == 5000 ? b.gained == 150 : b.gained >= last);
        assert(ms > 3000 || b.gained > last);
        last = b.gained;
    }
    assert(last == 330 && b.quick);
    answer(1, false, 4000, 0, BLITZ_MOST - 1, false, false);

    // Never fewer points than the same answers gave before, so old records are still worth beating.
    for (int round = 0; round < 20000; round++)
    {
        const int level = 1 + rand() % MATHS_LEVELS, wrong = 2 + rand() % 12;
        int before = 0, streak = 0;
        b = {};
        for (int i = 0; i < 40; i++)
        {
            const bool right = rand() % wrong > 0;
            streak = right ? streak + 1 : 0;
            before += right ? mathsPoints(streak) : 0;
            mathsBlitz(b, level, right, rand() % 12000);
            assert(b.points >= before && b.charge >= 0 && b.charge <= 110);
        }
    }
}

// The levels can be compared: someone who takes the same part of each level's seconds gets about as many
// points on each. (The first one gives a little less.)
static void fair()
{
    static const int SECONDS[MATHS_LEVELS] = {4, 5, 5, 7, 8, 5, 14, 9, 9, 10};
    for (int percent : {60, 85})
    {
        double least = 1e9, most = 0;
        for (int level = 2; level <= MATHS_LEVELS; level++)
        {
            double sum = 0;
            const int ROUNDS = 4000;
            for (int i = 0; i < ROUNDS; i++)
            {
                MathsBlitz b = {};
                for (int ms = 0; ms < 60000;)
                {
                    const int one = SECONDS[level - 1] * percent * (5 + below(11)); // half to one and a half times that
                    const bool right = below(10) > 0;
                    mathsBlitz(b, level, right, one);
                    ms += one + (right ? 650 : 1050);
                }
                sum += b.points;
            }
            least = fmin(least, sum / ROUNDS), most = fmax(most, sum / ROUNDS);
        }
        printf("maths: Blixt at %d %% of the time gives %.0f to %.0f\n", percent, least, most);
        assert(most < least * 1.45);
    }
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
    crown();
    lists();
    blitz();
    fair();
    races();
    puts("maths: all tests passed");
}

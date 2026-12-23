// Host tests for ask.cpp: how "Fråga pappa" fills the ball, how it sounds, and which answer it gives.
//   c++ -std=c++17 -I. test/ask_test.cpp ask.cpp -o build/ask_test && build/ask_test
#include "ask.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

static long below(long n) { return rand() % n; }

static void testBall()
{
    // Twelve swings fill it, two to a step. The first one only sounds.
    AskBall b = {};
    uint32_t now = 0xFFFFFFFF - 1000; // (and past the end of the clock's time)
    for (int i = 1; i <= ASK_STEPS * ASK_SWINGS; i++, now += 200)
    {
        askSwing(b, now, i % 2 ? -1 : 1);
        askCalm(b, now + 199);
        assert(b.swings == i && askStep(b) == (i == 1 ? 0 : (i + 1) / 2) && b.side == (i % 2 ? -1 : 1));
    }
    askSwing(b, now, 1);
    askCalm(b, now + 60000); // full: it stays
    assert(askStep(b) == ASK_STEPS && b.swings == ASK_STEPS * ASK_SWINGS);

    // Picked up: a swing now and then never shows.
    b = {};
    for (now = 1000; now < 20000; now += 650)
    {
        askSwing(b, now, 1);
        assert(!askStep(b));
    }

    // She stops: after 0.7 s it shrinks a step, and then one every 0.35 s. She can go on from there.
    b = {};
    now = 1000;
    for (int i = 0; i < 8; i++)
        askSwing(b, now += 150, 1);
    assert(askStep(b) == 4);
    askCalm(b, now + 699);
    assert(askStep(b) == 4);
    for (int k = 0; k < 4; k++)
    {
        askCalm(b, now + 700 + 350 * k);
        assert(askStep(b) == 3 - k);
        if (k == 1)
        {
            AskBall again = b;
            askSwing(again, now + 1100, -1);
            assert(again.swings == 5 && askStep(again) == 3);
        }
        askCalm(b, now + 700 + 350 * k + 349);
        assert(askStep(b) == 3 - k);
    }
    assert(!b.swings && !b.begun);
    askSwing(b, now + 9000, 1);
    askSwing(b, now + 9000 + 599, -1);
    assert(askStep(b) == 1);
}

static void testSounds()
{
    Step s[ASK_ROLL_MAX];
    int most = 0;
    auto check = [&](const Step *list, int n) {
        int ms = 0;
        for (int i = 0; i < n; i++)
        {
            assert(!list[i].hz || (list[i].hz >= 627 && list[i].hz <= 2979)); // what the buzzer can play
            ms += list[i].ms;
            most = list[i].hz > most ? list[i].hz : most;
        }
        return ms;
    };
    for (int swing = 1; swing <= ASK_STEPS * ASK_SWINGS; swing++)
        for (float speed : {0.0f, 100.0f, 300.0f, 500.0f, 2000.0f})
        {
            int n = askSlide(s, swing, 1, speed);
            assert(n == ASK_SLIDE && check(s, n) == 54);
            Step back[ASK_SLIDE];
            askSlide(back, swing, -1, speed);
            for (int i = 0; i < n; i++)
                assert(back[n - 1 - i].hz == s[i].hz && (!i || s[i].hz > s[i - 1].hz));
        }
    assert(most == 2964);
    askSlide(s, 1, 1, 0);
    assert(s[0].hz == 740 && s[5].hz == 829);
    int n = askRoll(s, 200);
    assert(n <= ASK_ROLL_MAX && s[0].hz == 0 && s[0].ms == 200);
    int ms = check(s, n);
    assert(ms >= 1400 && ms <= 1450);
    for (int i = 0; i < ASK_ANSWERS; i++)
    {
        const Step *list = askAnswerSound(i, &n);
        assert(n > 0 && check(list, n) < 700);
    }
}

int main()
{
    testBall();
    testSounds();
    const int QUESTIONS = 40000;
    std::vector<int> given;
    int times[ASK_ANSWERS] = {};
    for (int i = 0; i < QUESTIONS; i++)
    {
        int answer = askPick(below);
        assert(answer >= 0 && answer < ASK_ANSWERS);
        for (int back = 1; back <= ASK_NOT_AGAIN && back <= i; back++)
            assert(given[i - back] != answer);
        given.push_back(answer);
        times[answer]++;
    }
    for (int n : times) // all of them as often
        assert(abs(n - QUESTIONS / ASK_ANSWERS) < QUESTIONS / ASK_ANSWERS / 10);
    puts("ask: all tests passed");
}

// Host tests for ask.cpp: which answer "Fråga pappa" gives.
//   c++ -std=c++17 -I. test/ask_test.cpp ask.cpp -o build/ask_test && build/ask_test
#include "ask.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

static long below(long n) { return rand() % n; }

int main()
{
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

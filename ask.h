// "Fråga pappa" (design Updates 94 and 97): how the ball fills while she shakes, how it sounds, and which
// answer comes next. No Arduino dependencies, so it can be tested on the host (see test/). The answers
// themselves are in game_pages.cpp and strings.h.
#pragma once

#include "rtttl.h"

#include <stdint.h>

const int ASK_ANSWERS = 20;
const int ASK_NOT_AGAIN = 5; // none of the last ones

// below(n): a random number, 0 to n - 1.
int askPick(long (*below)(long n));

// ---- While she shakes ----------------------------------------------------------------------------

const int ASK_STEPS = 6;       // the ball is full
const int ASK_SWINGS = 2;      // to a step

struct AskBall // empty: {}
{
    int swings;
    bool begun;      // more than one swing: it shows
    int side;        // the way the last one went
    uint32_t calmAt; // when it shrinks, or forgets the only one
};

int askStep(const AskBall &b);                        // 0 (nothing shows) to ASK_STEPS
void askSwing(AskBall &b, uint32_t now, int side);    // nothing happens once it's full
void askCalm(AskBall &b, uint32_t now);               // as time goes by

// ---- Sounds --------------------------------------------------------------------------------------

// One swing (with its number, from 1), up to the right and down to the left, further the faster the clock
// turned (degrees a second). Returns the number of steps.
const int ASK_SLIDE = 6;
int askSlide(Step *out, int swing, int side, float speed);
// While he thinks: a drum roll that gets quicker, after a silence.
const int ASK_ROLL_MAX = 48;
int askRoll(Step *out, int silenceMs);
const Step *askAnswerSound(int answer, int *count);

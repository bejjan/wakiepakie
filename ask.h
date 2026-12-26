// "Fråga pappa" (design Updates 94, 97 and 114): how the ball fills while she shakes, how it sounds, and which
// answer comes next. No Arduino dependencies, so it can be tested on the host (see test/). The answers
// themselves are in game_pages.cpp and strings.h.
#pragma once

#include "rtttl.h"

#include <stdint.h>

// Every one of them answers any yes or no question: the yeses come first, then the noes, then those in between.
// As a deck gives each of them as often, this is also how often he says yes: about every other time.
const int ASK_YES = 30, ASK_NO = 20, ASK_MAYBE = 11, ASK_ANSWERS = ASK_YES + ASK_NO + ASK_MAYBE;
enum AskKind : uint8_t
{
    ASK_KIND_YES,
    ASK_KIND_NO,
    ASK_KIND_MAYBE,
};
AskKind askKind(int answer);

// Like a deck of cards: none comes back until all of them have been given, and then none of the last ones
// is among the first. Saved as it is.
const int ASK_NOT_AGAIN = 12;
struct AskDeck
{
    uint8_t answers, count; // how many there were when it was saved, and in last
    uint8_t last[ASK_NOT_AGAIN], place;
    uint64_t given; // a bit for each
};
void askShuffle(AskDeck &d);    // a new one
bool askGood(const AskDeck &d); // false: that's something else, or from when there were other answers
int askPick(AskDeck &d, long (*below)(long n)); // below(n): a random number, 0 to n - 1

// ---- While she shakes ----------------------------------------------------------------------------

const int ASK_STEPS = 6;       // the ball is full
const int ASK_SWINGS = 2;      // to a step

struct AskBall // empty: {}
{
    int swings;
    bool begun;      // more than one swing: it shows
    int side;        // the way the last one went
    uint32_t calmAt; // when it shrinks, or forgets the only one
    bool resting;    // she hasn't stopped since it was full
    uint32_t swungAt; // the last time, also when it didn't count
};

int askStep(const AskBall &b);                        // 0 (nothing shows) to ASK_STEPS
bool askSwing(AskBall &b, uint32_t now, int side);    // false: it doesn't count, as it's full or resting
void askCalm(AskBall &b, uint32_t now);               // as time goes by
void askEmpty(AskBall &b);                            // for the next question, once the clock has been still for a moment

// ---- Sounds --------------------------------------------------------------------------------------

// One swing (with its number, from 1), up to the right and down to the left, further the faster the clock
// turned (degrees a second). Returns the number of steps.
const int ASK_SLIDE = 6;
int askSlide(Step *out, int swing, int side, float speed);
// While he thinks: a drum roll that gets quicker, after a silence.
const int ASK_ROLL_MAX = 48;
int askRoll(Step *out, int silenceMs);
const Step *askAnswerSound(int answer, int *count);

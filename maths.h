// The rules of "Matte" (design Update 95): the questions and their wrong answers, points, levels and
// cups, how fast the others are, and what's saved. No Arduino dependencies (test/maths_test.cpp).
// Levels are 1 to 10. below(n) is a random number, 0 to n - 1.
#pragma once

#include <stdint.h>

const int MATHS_LEVELS = 10, MATHS_OPTIONS = 4;
const int MATHS_QUESTIONS = 10; // in "Öva", and how many right it takes in "Duell"
typedef long (*Below)(long n);

enum MathsPlayer : uint8_t
{
    PLAYER_STAR, // her
    PLAYER_DAD,
    PLAYER_MOA,
    PLAYERS,
};
enum MathsWay : uint8_t // to play. Each has a star to win on every level
{
    WAY_PRACTICE, // "Öva"
    WAY_BLITZ,    // "Blixt"
    WAY_DUEL,     // "Duell"
    WAYS,
};

// ---- The questions ------------------------------------------------------------------------------
enum MathsSum : uint8_t
{
    SUM_COUNT, // a things
    SUM_PLUS,
    SUM_MINUS,
    SUM_TEN, // a + ? = 10
    SUM_TIMES,
    SUM_SHARE,
};
struct MathsQuestion
{
    MathsSum sum;
    uint8_t a, b, answer;
    uint8_t options[MATHS_OPTIONS]; // one of them is the answer
    uint8_t garment;                // for the pictures: 0 to 2
    bool pictures;
};
void mathsAsk(MathsQuestion &q, int level, MathsWay way, Below below);
// "8 - 3", or whole: "8 - 3 = ?", with the answer when it's solved. Nothing for SUM_COUNT.
void mathsText(const MathsQuestion &q, bool whole, bool solved, char *out, int size);

int mathsTimes(int streak);  // how much a right answer counts, 1 to 3; streak: in a row, with this one
int mathsPoints(int streak); // for a right answer

// ---- What's been won. Only she has levels, points and stars -------------------------------------
struct MathsLevel
{
    uint16_t points;
    uint8_t stars;           // a bit for each MathsWay
    uint16_t best[PLAYERS];  // in "Blixt"
    uint8_t played;          // a bit for each player: that's a real one. Until then dad and Moa have stand-ins
    uint16_t hundredths;     // of a second: her time for a right answer against the clock, on average
    uint8_t timed;           // how many that's the average of, up to 20
};
struct MathsScores
{
    MathsLevel level[MATHS_LEVELS];
    uint8_t chosen; // the level to play
    uint8_t dad;    // his time for a question, in hundredths of hers
};
void mathsReset(MathsScores &s);
int mathsNeeds(int level);                              // points for its cup
int mathsCups(const MathsScores &s);                    // the levels after that and the next are locked
int mathsTotal(const MathsScores &s);                   // all her points
int mathsBest(const MathsScores &s, int level, MathsPlayer who);
bool mathsEarn(MathsScores &s, int level, int points);  // true: that gave her the cup
bool mathsRecord(MathsScores &s, int level, MathsPlayer who, int score); // true: better than their best
void mathsTimed(MathsScores &s, int level, uint32_t ms); // she had one right after that long
uint32_t mathsPace(const MathsScores &s, int level);     // what she takes, in ms
void mathsRaced(MathsScores &s, bool won);               // dad gets a little quicker, or slower
// How long one of the others takes for a question in "Duell"; usual: on average.
uint32_t mathsStep(const MathsScores &s, int level, MathsPlayer who, Below below, uint32_t *usual = nullptr);

const int MATHS_BYTES = 3 + MATHS_LEVELS * 13;
void mathsPack(const MathsScores &s, uint8_t *out);
bool mathsUnpack(MathsScores &s, const uint8_t *in, int size); // false (and s as it was): that's not one

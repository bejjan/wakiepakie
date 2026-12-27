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
enum MathsWay : uint8_t // three games, each with its own way through the levels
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

// "Blixt" has points of its own, which can be compared between the levels: a sum on a harder one is
// worth more, and any sum the more the quicker it's answered, up to two and a half times as much.
// Right answers charge a bar, harder ones and quick ones more, and each time it's full they count
// once more, up to ten times. A wrong one only takes the last step back.
const int BLITZ_MOST = 10;
struct MathsBlitz
{
    int charge; // since the start; it stops at the last step
    int times;  // what a right answer counts, 1 to BLITZ_MOST
    int points; // all of them
    int gained; // with the last answer
    bool quick, up; // that one was; and it gave a step
};
int mathsWorth(int level); // of a sum, once
void mathsBlitz(MathsBlitz &b, int level, bool right, uint32_t ms); // she has answered, after that long. times 0: a new round
float mathsCharged(const MathsBlitz &b); // of the way to the next step; 1: there are no more

// ---- What's been won -----------------------------------------------------------------------------
// Each level has a cup in each game: "Öva" gives it for enough points, "Blixt" for a better score than
// dad's, and "Duell" for coming first. It opens the next level of that game.
const int MATHS_LIST = 5; // scores on the highscore list
struct MathsLevel
{
    uint16_t points;         // in "Öva"
    uint8_t cups;            // a bit for each MathsWay
    uint16_t best[PLAYERS];  // in "Blixt"
    uint16_t next[MATHS_LIST - 1]; // hers after that one, in order; 0: there isn't one
    uint8_t played;          // a bit for each player: that's a real one. Until then dad and Moa have stand-ins
    uint16_t hundredths;     // of a second: her time for a right answer against the clock, on average
    uint8_t timed;           // how many that's the average of, up to 20
};
struct MathsScores
{
    MathsLevel level[MATHS_LEVELS];
    uint8_t chosen[WAYS]; // the level to play
    uint8_t open[WAYS];   // how many she can choose from
    uint8_t dad;          // his time for a question, in hundredths of hers
};
void mathsReset(MathsScores &s);
int mathsNeeds(int level); // points for its cup in "Öva"
bool mathsHas(const MathsScores &s, int level, MathsWay way); // that cup
int mathsCups(const MathsScores &s, MathsWay way);            // all of them in that game
bool mathsCrowned(const MathsScores &s);                      // she has every cup in all three
bool mathsWin(MathsScores &s, int level, MathsWay way);       // true: she didn't have it
bool mathsEarn(MathsScores &s, int level, int points);        // in "Öva". True: that gave her the cup
int mathsBest(const MathsScores &s, int level, MathsPlayer who);
// The highscore list for a level: her own, and those of dad and Moa for as long as they're good enough.
struct MathsRow
{
    MathsPlayer who;
    int score;
    int place; // from 1; 0: too low for the list
    bool now;  // it's the round she just played
};
// now: that round's score, already recorded. It always gets a row, if need be the last one; -1: there was
// no round. Returns how many.
int mathsList(const MathsScores &s, int level, int now, MathsRow row[MATHS_LIST]);
bool mathsRecord(MathsScores &s, int level, MathsPlayer who, int score); // true: better than their best
void mathsTimed(MathsScores &s, int level, uint32_t ms); // she had one right after that long
uint32_t mathsPace(const MathsScores &s, int level);     // what she takes, in ms
void mathsRaced(MathsScores &s, bool won);               // dad gets a little quicker, or slower
// How long one of the others takes for a question in "Duell"; usual: on average.
uint32_t mathsStep(const MathsScores &s, int level, MathsPlayer who, Below below, uint32_t *usual = nullptr);

const int MATHS_BYTES = 2 + 2 * WAYS + MATHS_LEVELS * (13 + 2 * (MATHS_LIST - 1));
void mathsPack(const MathsScores &s, uint8_t *out);
bool mathsUnpack(MathsScores &s, const uint8_t *in, int size); // false (and s as it was): that's not one

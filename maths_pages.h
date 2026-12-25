// The pages of "Matte" (design Update 95), in pure black and white on the pixel canvas (pixel.h).
// They only draw what they're given; maths_game.cpp has the game. Where a tap goes is T_SPOT_0 and up,
// with a meaning of its own on each page.
#pragma once

#include "maths.h"
#include "pixel.h"

// L6: "Välj spel". SPOT_WAY + MathsWay, SPOT_LEVEL
struct MathsStartPage
{
    int level;
    uint8_t stars; // hers on this level: a bit for each way
    bool cup;      // she has it
};
const uint8_t SPOT_WAY = 0, SPOT_LEVEL = SPOT_WAY + WAYS;
void pageMathsStart(const MathsStartPage &p);

// The question on the page and what has been answered. T_SPOT_0 + 0 to 3: the answers.
struct MathsAnswers
{
    const MathsQuestion *question;
    uint8_t tried; // bits: those that were wrong ("Öva")
    int lit;       // the right one, lit up; -1: she hasn't answered
    int wrong;     // the one she just took, if it was wrong; -1
};
struct MathsPracticePage
{
    MathsAnswers answers;
    uint8_t done[MATHS_QUESTIONS]; // 1: right at once
    int count;                     // of them
    int points, gained;            // gained: with the lit one, 0 for nothing
};
void pageMathsPractice(const MathsPracticePage &p);
void pageMathsReady(int count, bool race); // 3, 2, 1; race: how "Duell" is won, too
struct MathsBlitzPage
{
    MathsAnswers answers;
    float left; // of the time
    int points, times; // times: what a right one counts now
};
void pageMathsBlitz(const MathsBlitzPage &p);
struct MathsDuelPage
{
    MathsAnswers answers;
    struct { MathsPlayer who; int right; bool stuck; } lane[PLAYERS]; // stuck: "öh..."
};
void pageMathsDuel(const MathsDuelPage &p);

// After a round. T_BACK closes; T_SPOT_0: again
void pageMathsResult(int right, int points, float fill); // "Öva". fill: of the bar towards the cup
struct MathsPodiumPage
{
    const char *shout;
    struct { MathsPlayer who; int score; char text[12]; } place[PLAYERS]; // text: under each of them
};
void pageMathsPodium(const MathsPodiumPage &p);
// A cup, and the level that's open now; 0: that was the last one. T_SPOT_0: on
void pageMathsLevel(int cup, int next);
// The map of the levels, with their cups (level_map.h). T_SPOT_0 + level - 1, or SPOT_MAP_PLAY
void pageMathsPrizes(const MathsScores &s);

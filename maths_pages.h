// The pages of "Matte" (design Update 95), in pure black and white on the pixel canvas (pixel.h).
// They only draw what they're given; maths_game.cpp has the game. Where a tap goes is T_SPOT_0 and up,
// with a meaning of its own on each page.
#pragma once

#include "maths.h"
#include "pixel.h"

// L6: "Välj spel". cups: hers in each game. With all of them the star is there, with its crown: SPOT_CROWN.
// T_SPOT_0 + MathsWay
const uint8_t SPOT_CROWN = WAYS;
void pageMathsStart(const int cups[WAYS]);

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
const int READY_PICTURES = 6; // ready, steady, go: each word small, then large
void pageMathsReady(int picture);
struct MathsBlitzPage
{
    MathsAnswers answers;
    float left; // of the time
    const MathsBlitz *score;
    bool past; // the last answer went past her record
};
void pageMathsBlitz(const MathsBlitzPage &p);
struct MathsDuelPage
{
    MathsAnswers answers;
    struct { MathsPlayer who; int right; bool stuck; } lane[PLAYERS]; // stuck: "öh..."
    bool crown;                                                      // the star has won it
};
void pageMathsDuel(const MathsDuelPage &p);

// After a round. T_SPOT_0: on, to the levels
void pageMathsResult(int right, int points, float fill, bool crown); // "Öva". fill: of the bar towards the cup
struct MathsPodiumPage
{
    const char *shout;
    struct { MathsPlayer who; int score; char text[12]; } place[PLAYERS]; // text: under each of them
};
void pageMathsPodium(const MathsPodiumPage &p); // "Duell"
struct MathsListPage
{
    const char *shout;
    int level, count;
    MathsRow row[MATHS_LIST];
    bool crown;
};
void pageMathsList(const MathsListPage &p); // "Blixt"
// A cup. next: the level that it opened; 0: none. T_SPOT_0: on
void pageMathsLevel(int cup, int next);
void pageMathsAllTen(MathsWay way); // all the cups of that game. T_SPOT_0: on
void pageMathsCrown();              // and of all three
// The map of a game's levels, with their cups (level_map.h). at: the one she's at, or looks at if it's
// locked. T_SPOT_0 + level - 1, or SPOT_MAP_PLAY or _LIST
void pageMathsMap(const MathsScores &s, MathsWay way, int at);

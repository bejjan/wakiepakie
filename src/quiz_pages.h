// The pages of "Pappa frågar" (design Updates 117 and 128), in pure black and white on the pixel canvas (pixel.h).
// They only draw what they're given; quiz_game.cpp has the game.
#pragma once

#include "pixel.h"
#include "quiz_rules.h"
#include "strings.h"

// A line break in a text is where the bubble has one.
struct QuizText
{
    const char *question, *right, *wrong[QUIZ_ANSWERS - 1], *learn;
    int8_t tune; // of QUIZ_TUNES; -1: none
};
struct QuizQuestion
{
    QuizText text[2]; // in Swedish and in English
    bool pictures;    // to choose among, instead of texts
    PxSprite picture[QUIZ_ANSWERS]; // the right one is first
};

enum QuizWay : uint8_t
{
    QUIZ_ALONE,
    QUIZ_MOM,
    QUIZ_TWO,
    QUIZ_WAYS,
};
enum QuizPlayer : uint8_t
{
    PLAYS_STAR,
    PLAYS_MOM,
    PLAYS_CAT,
    PLAYS_NOBODY,
    NOT_PLAYED, // a place on the board
};

// L8b: who plays, and how hard. T_SPOT_0 + QuizWay, or SPOT_QUIZ_LEVEL + QuizLevel
const uint8_t SPOT_QUIZ_LEVEL = QUIZ_WAYS;
void pageQuizStart(QuizLevel level, int record); // 0: none yet

// L8c, L8j, L8l, L8u, L8v: the board. T_SPOT_0 + place
struct QuizBoardPage
{
    QuizPlayer other;  // the second one; PLAYS_NOBODY: she's alone
    QuizPlayer turn;
    uint8_t stars[2];
    QuizLevel level;
    const uint8_t *topic; // of each column
    const uint8_t *place; // QUIZ_PLACES: the QuizPlayer who got it, PLAYS_NOBODY or NOT_PLAYED
    bool taps;            // the places can be tapped
    int pressed;          // the one mom picks; -1: none
};
// Where a place is on the board, in cells: its box, which is a little larger than the button in it.
const int QUIZ_BOX_W = 44, QUIZ_BOX_H = 31;
int quizBoxX(int place);
int quizBoxY(int place);
void pageQuizBoard(const QuizBoardPage &p);

enum QuizLook : uint8_t // dad's
{
    LOOKS_HAPPY,
    LOOKS_THINKING,
    LOOKS_NEUTRAL,
    LOOKS_SHOCKED,
    LOOKS_EXCITED,
    LOOKS_SURPRISED,
    LOOKS_LAUGHING,
    LOOKS_SUSPICIOUS,
};

// L8d, L8f to L8h, L8m, L8n: a question. T_SPOT_0 + where the answer is, or SPOT_QUIZ_PLAY
const uint8_t SPOT_QUIZ_PLAY = QUIZ_ANSWERS;
const int QUIZ_NOTES = 7;
struct QuizAskPage
{
    const QuizQuestion *question;
    QuizPlayer who;       // answers; PLAYS_NOBODY: there's only one
    const uint8_t *order; // of the answers: 0 is the right one
    int wrong, chosen;    // where the crossed out one is, and mom's answer; -1: none
    const char *line;     // what dad says; nullptr: the question
    QuizLook look;
    int notes;            // of the tune, so far: 0 to QUIZ_NOTES
    bool taps;
};
void pageQuizAsk(const QuizAskPage &p);

// L8e, L8k, L8o, L8x: the right answer. T_SPOT_0: on
struct QuizAnswerPage
{
    const QuizQuestion *question;
    QuizPlayer who; // got it, or PLAYS_NOBODY: nobody did, or there's only one
    const char *title; // how it went
    QuizLook look;
};
void pageQuizAnswer(const QuizAnswerPage &p);

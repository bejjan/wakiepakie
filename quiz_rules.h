// How "Pappa frågar" is played (design Update 117): which question comes, and how often mom knows the
// answer. The recipe is the design's tools/quiz_rules.py, step by step. No Arduino dependencies, so it
// can be tested on the host (see test/).
#pragma once

#include "memory_rules.h" // the dice, who starts, and how a game went

// The board, row by row: place = (stars - 1) * 4 + column. Each game has four of the topics on it.
const int QUIZ_PLACES = 12, QUIZ_CATEGORIES = 4, QUIZ_ANSWERS = 3;
const int QUIZ_TOPICS = 8;
const int QUIZ_SLOTS = 3 * QUIZ_TOPICS; // where the questions are kept: 12 for the first four topics, then 12 for the others
const int QUIZ_MOST = 16;               // questions in a slot
inline int quizStars(int place) { return place / QUIZ_CATEGORIES + 1; }
inline int quizSlot(int topic, int stars) { return topic / QUIZ_CATEGORIES * QUIZ_PLACES + (stars - 1) * QUIZ_CATEGORIES + topic % QUIZ_CATEGORIES; }

// Kept: what has been asked, her most stars alone (0: none yet), and how good mom is.
struct QuizMemory
{
    uint16_t asked[QUIZ_SLOTS]; // a bit for each question
    uint8_t last[QUIZ_SLOTS];   // the latest one; NO_QUESTION: none yet
    uint8_t record;
    int8_t skill; // steps better than at the start
    uint8_t row;    // games she has won in a row, until mom gets better
    uint8_t topics; // of the latest game, a bit for each
};
const uint8_t NO_QUESTION = 255;
void quizReset(QuizMemory &m);

// The topics for a game, in order: at least two that weren't in the one before.
void quizTopics(QuizMemory &m, uint8_t topic[QUIZ_CATEGORIES], Below below);

// The question for a slot, of count: none comes back until all of them have been asked. tunes: each
// one's tune, or -1; the same one never comes twice in a game (played: a bit for each).
int quizPick(QuizMemory &m, int slot, int count, const int8_t *tunes, uint16_t *played, Below below);
void quizShuffle(uint8_t order[QUIZ_ANSWERS], Below below); // 0 is the right answer
int quizMomPicks(uint16_t left, Below below);               // of the places that are left
// Mom's answer: 0 is the right one. wrong: the one that's crossed out, or -1.
int quizMomAnswers(int stars, int skill, int wrong, Below below);
void quizAdjust(QuizMemory &m, MemoryResult r); // after a game against her

const int QUIZ_BYTES = 1 + 3 * QUIZ_SLOTS + 4;
void quizPack(const QuizMemory &m, uint8_t *out);
void quizUnpack(QuizMemory &m, const uint8_t *saved, int size); // from the start if it's something else

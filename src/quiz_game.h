// "Pappa frågar", a quiz (design Update 117): alone, against mom, or two players. Which question comes
// and what mom knows is in quiz_rules.cpp, the pages in quiz_pages.cpp, the questions in quiz_questions.h.
#pragma once

#include "app.h"

#include <Preferences.h>

bool quizScreen(ScreenId s);
void quizOpen(); // from its title
void drawQuiz(); // on a page that has begun
void quizTarget(uint8_t id);
void quizTick();
bool quizWaits(); // it's mom's turn: a tap now does nothing
void quizLeft();  // another screen is coming
void quizLoad(Preferences &p);
bool quizChanged();
void quizSave(Preferences &p);

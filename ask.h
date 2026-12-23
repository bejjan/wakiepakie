// "Fråga pappa" (design Update 94): which answer comes next. No Arduino dependencies, so it can be
// tested on the host (see test/). The answers themselves are in game_pages.cpp and strings.h.
#pragma once

const int ASK_ANSWERS = 20;
const int ASK_NOT_AGAIN = 5; // none of the last ones

// below(n): a random number, 0 to n - 1.
int askPick(long (*below)(long n));

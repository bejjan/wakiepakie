// The stopwatch and the timer (design Update 52: S1-S3, R1-R3), the two other tabs of the alarm
// screen. They keep counting whatever is on the screen, and while the clock sleeps; when the
// timer is done the clock wakes, lights up and beeps.
#pragma once

#include <stdint.h>

#include "app.h"

void drawStopwatchPage(bool full);
void drawTimerPage(bool full);
void drawTimerUpPage(bool full);
void timersTarget(uint8_t id); // a tap on one of these three screens
void timersTick();             // from screensTick(), every time round: the seconds, and the end
// Counting on the screen: it stays there longer than other screens before going home.
bool timersShowing();
// Milliseconds until the timer is done; UINT32_MAX when it isn't running.
uint32_t timerMsLeft();

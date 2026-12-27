// What Kompis says today (special_days.h has the days), and the birthdays.
//
// Birthdays are typed in over serial ("+ Name 2019-05-03") and kept on the clock only, in
// their own part of the settings memory: updates keep them, a factory reset erases them. The
// people's name days come from the calendar (name_days.h), or are given ("= Name 05-12").
#pragma once

#include "special_days.h"

void greetingsBegin();

// Today's lines, hat and mood; lines is 0 on an ordinary day.
const SpecialToday &greetingToday();
// The line to say: the day's first, or while tapped the one that tap brought up.
int greetingLine(bool tapped);
void greetingNext(); // a tap: the next line

// Serial: '+' (add, or list), '=' (name day), '-' (remove), '#' (pretend it's another date, for testing;
// not saved). False if cmd isn't one of them.
bool greetingsCommand(char cmd, const char *arg);

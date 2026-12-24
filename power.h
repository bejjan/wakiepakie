// Light sleep on battery. Between events the processor pauses instead of
// running its loop flat out (about 68 mA measured, so ~18 h on the 1200 mAh
// cell). It wakes on a touch or the WAKE button (both pull GPIO36 low), a hand
// by the side sensor (GPIO34, wave.cpp), serial input, and just after each
// minute turns, for the clock face and the alarm.
// loop() calls powerSleepIfIdle() last, with whether anything is going on.
#pragma once

#include <stdint.h>

enum SleepMode : uint8_t
{
    SLEEP_AUTO,   // only while running on the battery (the default)
    SLEEP_NEVER,  // never (developer)
    SLEEP_ALWAYS, // on USB too, to try it out over serial (developer)
};

// Running on the battery (by the gauge's current; a 0 keeps the last answer).
bool powerOnBattery();
// Naps when idle and the mode allows it.
void powerSleepIfIdle(bool idle);
// True once after a wake caused by GPIO36: the touch that woke the clock came
// in while asleep, so the touch driver's interrupt flag missed it.
bool powerTakeTouchWake();
// Naps for ms at most, or until a touch or movement (with the touch controller off: only movement).
void powerNap(uint32_t ms);
// The touch controller is powered off (in the box, gift.h, and during "Q sleep test").
bool powerTouchOff();
void powerTouch(bool on);
// No naps for 30 s (serial input arrived).
void powerStayAwake();
void powerSetMode(SleepMode mode);
// Serial "Q sleep": the mode, how often and how long it slept.
void powerPrint();
// Serial "Q sleep test start": measure where the sleeping current goes, on
// battery (see power.cpp); "Q sleep test" prints the results.
void powerTest(bool start, bool fast);


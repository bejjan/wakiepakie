// In its box, as a present: before first-time setup the clock shows them both asleep and a bell to
// drag along a track, which starts it (SCR_GIFT: a tap was too easy, through the paper), with the front
// light off. On battery nearly everything sleeps meanwhile, the touch controller too, which draws 3.5 mA
// by itself: only the accelerometer watches (0.024 mA). Moving the clock, as when it's lifted out of the
// box, turns the touch controller on for a minute.
//
// A new clock starts there, and one that has been reset. "Slå in som present" in the developer tools
// makes the clock like new, but keeps the network and the birthdays (factoryReset()). No alarm rings, and
// the air log waits.
#pragma once
#include <stdint.h>

void giftPreview(); // serial "Q gift": only the page, nothing is erased
void giftMoved(); // from moved.cpp
void giftTick();  // from loop()
void giftTouched(uint16_t x, uint16_t y); // a finger came down on the page; the only way it answers
int giftBell();   // how far the bell has been dragged, in cells
bool giftHeld();
void giftSleep(bool idle); // from loop(), last, instead of powerSleepIfIdle()

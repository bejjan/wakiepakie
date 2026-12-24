// The wake-up show's drawings (design Update 86), and the two full-screen answers in the clock's
// scenery: "JAG KOMMER!" and "För tidigt!" (Update 52). They only draw what they're given; what
// happens when is up to show.cpp and screens_everyday.cpp. character: 0 Johan, 1 Moa.
//
// The show is pure black and white, without a frame, so that it can move with quick updates.
#pragma once

#include "pixel.h"

// Capitals in a burst and talk in a bubble are on one line if it's wide enough, else on two.
void pagePsst(uint8_t character, const char *text, int down); // I1; down: head and hand, on the beat
void pageShout(uint8_t character, const char *text);          // I2
void pageShoutDark(uint8_t character, const char *text);      // I3: black and white swapped
struct HighFivePage // I4
{
    const char *text;
    bool hit;                    // just now: a star behind the hand, not the ring
    bool up;                     // the hand, while it waits
    const char *snooze, *snooze2; // the button; nullptr: no snoozes left
};
void pageHighFive(uint8_t character, const HighFivePage &p); // the hand is T_SHOW_RING, the button T_SHOW_SNOOZE
void pageGift(const char *start); // O0: both asleep in its box, on their own scenery, until T_GIFT_START
void pageGiftAwake(const char *text); // O0b
void pageSnooze(uint8_t character, const char *text, int secondsLeft); // I5
void pageUp(uint8_t character, const char *text);                      // I6, and setup's last page (O7)

void pageConfirm(uint8_t character, const char *text);                             // E2c, on the scenery
void pageTooEarly(uint8_t character, const char *const *lines, int count);         // E4: two lines or four

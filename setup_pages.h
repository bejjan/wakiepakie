// First-time setup's layouts and the theremin's in pure black and white, on the pixel canvas
// (pixel.h). Like settings_pages.h: they only draw what they're given.
#pragma once

#include "settings_pages.h"

void pageHello(int character, PxSteps steps);   // O1: which language
void pageAskWifi(int character, PxSteps steps); // O2
void pageWhere(const char *const *cities, int count, int chosen, PxSteps steps); // O3
void pageSetClock(const char value[5][8], PxSteps steps);                        // O4
void pageFirstAlarm(int hour, int minute, bool on, PxSteps steps);               // O5
void pageReady(int character);                                    // O7

// note: 0 - 7 while one is played, -1: none, then the hint. waves: 0 - 3, more the nearer the hand is.
// volume: on a pill beside the title; nullptr for none.
void pageTheremin(const char *const *notes, int count, int note, int waves, const char *volume);

// The front light. Everything that wants it on asks here, and one set of rules decides:
// - a tap lights it at once; a hand by the side sensor softly; the clock being moved slowly;
// - a rise that has begun goes on as it is, whoever asks meanwhile, except that a tap finishes a soft
//   one, and that it slows down if the hand turns out to be moving the clock. A finger that lands on
//   the glass while the clock is lifted leaves the slow one alone;
// - whoever wants it longest keeps it on, and it always goes out in the same way.
// The wake-up show's sunrise and the theremin have it to themselves while they run.
#pragma once

#include <stdint.h>

const unsigned long TOUCH_LIGHT_MS = 15000;     // after a tap, or being moved
const unsigned long GAME_LIGHT_MS = 2 * 60000UL; // in a game, where she may be thinking

void touchLight();                    // a tap: at once, for the usual time
void touchLightFor(unsigned long ms); // at once, for at least ms
void softLightFor(unsigned long ms);  // softly, for at least ms
void slowLightFor(unsigned long ms);  // slowly, for at least ms
bool lightIsUp();                     // asked for, and not on its way out
bool lightChanging();                 // on its way up or down: a redraw now would make it stutter
bool lightIsOn();                     // shining at all, the auto light's glow included
void lightTaken();                    // something else has used it, and switched it off
void lightTick();                     // from loop()

void frontlightOn(uint8_t level); // the lamp itself, 0 (dark) to 63. Never switch it off: it flashes when it comes on

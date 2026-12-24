// The front light. Everything that wants it on asks here, and one set of rules decides:
// - a tap lights it at once; a hand by the side sensor, or the clock being moved, softly;
// - a soft rise that has begun goes on as it is, whoever asks meanwhile (but a tap finishes it);
// - whoever wants it longest keeps it on, and it always goes out in the same way.
// The wake-up show's sunrise and the theremin have it to themselves while they run.
#pragma once

const unsigned long TOUCH_LIGHT_MS = 15000; // after a tap, or being moved

void touchLight();                    // a tap: at once, for the usual time
void touchLightFor(unsigned long ms); // at once, for at least ms
void softLightFor(unsigned long ms);  // softly, for at least ms
bool lightIsUp();                     // asked for, and not on its way out
bool lightChanging();                 // on its way up or down: a redraw now would make it stutter
bool lightIsOn();                     // shining at all, the auto light's glow included
void lightTaken();                    // something else has used it, and switched it off
void lightTick();                     // from loop()

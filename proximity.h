// The 4TEMPERA's APDS9960 on the side of the clock: proximity (a hand waved by
// it turns the light on, wave.cpp; the theremin) and ambient light (the auto
// light). Its interrupt reaches the ESP32 through the internal I/O expander
// (pin 9) and the expander's INT line on GPIO34, which can wake it from sleep.
#pragma once

#include <stdint.h>

// Wakes and sets up the sensor; false if it doesn't answer.
bool proxBegin();

// ---- Shared: the wave watch and the auto light ----
// Runs the proximity engine on its own (about ten readings a second) and pulls
// GPIO34 low when a reading goes above `above`, latched until proxClearWake().
// Cheap to call again; a new threshold is written only when it changes.
void proxWatch(uint8_t above);
void proxUnwatch();
bool proxWatching();
// The latest proximity reading, 0 (nothing) to 255 (very close); -1 if none.
int proxNow();
void proxClearWake();
// Finds the watch the most sensitive setting that leaves room above "nothing
// there" (nothing should be in front of it then). Takes up to 0.8 s.
bool proxAdapt();
bool proxAdapted(); // it's turned down
bool proxWakePending(); // GPIO34 is low: the watch went off
// The ambient light: the clear channel at 64x gain, 0 to 37888 (dark to
// ordinary indoor light; brighter saturates); -1 without the sensor.
int lightRead();

// ---- Exclusive: the theremin and the developer stream ----
// Takes the sensor over at a sensitivity preset ("normal", "wide", "high",
// "max" or "low"; nullptr = normal): continuous readings, no waiting between them.
// "wide" cancels the reflection off the case first (nothing in front of it then).
bool proxStart(const char *preset);
// "wide": cancel the case's reflection again (nothing should be in front of it).
void proxRecancel();
// Hands it back (normal settings); the watch and the auto light restart on
// their next call.
void proxStop();
// Developer (serial "Q prox [s] [preset]", tools/proxview.py): prints readings
// twenty times a second until the time is up or anything arrives on serial.
void proxStream(unsigned long ms, const char *preset);
// Developer (serial "Q prox sweep"): the reading at rising strengths, with all
// photodiodes and half of them, to tell reflected light from a broken sensor.
void proxSweep();

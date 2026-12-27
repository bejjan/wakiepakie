// Shaking the clock, by the 4TEMPERA's LSM6DS3: a single shake for "Klä på", and each swing for
// "Fråga pappa" and for turning off the alarm. The rest of the time it watches for the clock being
// moved (moved.h).
#pragma once

// Start or stop watching; cheap to call every tick with the same value.
void shakeWatch(bool on);
// True once per shake (then cleared).
bool shakeTake();
// The accelerometer for the theremin's tilt (shared with the shake watch: it
// stays on while either wants it). One reading in g.
void motionOn(bool on);
bool motionRead(float &x, float &y, float &z);
bool motionInUse(); // by either of them
// The swings, one each time the clock turns round (see swings.h; side: -1 left, 1 right; the fastest it
// turned, in degrees a second). Called from the sensor's own task, so it doesn't wait for the screen;
// cheap to call every tick with the same one. nullptr: off, and when that returns none is on its way.
typedef void (*SwingHandler)(int side, float speed);
void swingsWatch(SwingHandler handler);
void swingSimulate(float speed); // serial "Q swing"
extern bool swingsPrint;         // serial "Q swings": how much the clock moves, twice a second
// Pretend it was shaken (serial "Q shake", for testing without picking it up).
void shakeSimulate();

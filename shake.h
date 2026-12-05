// Shake to snooze: the 4TEMPERA's LSM6DS3 accelerometer, watched while the
// alarm is going. Off the rest of the time (it then draws a few uA).
#pragma once

// Start or stop watching; cheap to call every tick with the same value.
void shakeWatch(bool on);
// True once per shake (then cleared).
bool shakeTake();
// The accelerometer for the theremin's tilt (shared with the shake watch: it
// stays on while either wants it). One reading in g.
void motionOn(bool on);
bool motionRead(float &x, float &y, float &z);
// Pretend it was shaken (serial "Q shake", for testing without picking it up).
void shakeSimulate();

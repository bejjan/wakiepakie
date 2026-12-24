// Wake when moved: picking the clock up, tilting it or carrying it turns the front light
// on, as a tap does, and at night wakes the sleeping face. The LSM6DS3 accelerometer
// watches by itself (0.024 mA, against 0.006 switched off) and its interrupt wakes the
// clock from its nap the way the side sensor's does: through the I/O expander, on GPIO34.
#pragma once

void moveTick();    // from loop()
void moveRelease(); // the shake watch or the theremin is about to use the accelerometer
bool moveWatching();
bool moveSettled(); // the sensor is there, watching, and would notice
unsigned long moveNoticedAt(); // the last time it moved, or was tapped hard enough
void moveBeforeNap(); // the clock is about to nap
bool moveWakePending(); // GPIO34 is low: something went off since moveTick() last looked
// Serial "Q move": what it has noticed; "Q move 3": the threshold, in steps of 31 mg (not
// saved); "Q move now": as if it had been moved; "Q move nap": lets the sensor end the next nap.
void moveCommand(const char *arg);

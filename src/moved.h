// Wake when moved: picking the clock up, tilting it or carrying it turns the front light
// on, slowly, and at night wakes the sleeping face. Shaking where it stands doesn't (lifted.h). The LSM6DS3 accelerometer
// watches by itself (0.024 mA, against 0.006 switched off) and its interrupt wakes the
// clock from its nap the way the side sensor's does: through the I/O expander, on GPIO34.
#pragma once

void moveTick();    // from loop()
void moveRelease(); // the shake watch or the theremin is about to use the accelerometer
bool moveWatching();
bool moveSettled(); // the sensor is there, watching, and would notice
bool moveJustNoticed(unsigned long ms); // moved, or tapped, within the last ms; not if only the floor shook
void moveBeforeNap(); // the clock is about to nap
bool moveWakePending(); // GPIO34 is low: something went off since moveTick() last looked
bool moveJudging();     // it went off, and is being looked at for a moment: don't nap
// Serial "Q move": what it has noticed, and how often that was somebody moving it; "Q move 3": the threshold, in steps of 31 mg (not
// saved); "Q move now": as if it had been moved; "Q move nap": lets the sensor end the next nap.
void moveCommand(const char *arg);

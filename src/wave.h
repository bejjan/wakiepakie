// Wave for light: a hand by the sensor on the side of the clock turns the front
// light on at once; it stays on while the hand is there, then two seconds more
// and a quick fade. On battery the sensor's interrupt wakes the
// clock from its nap (power.cpp), which costs about 0.1-0.2 mA.
#pragma once

// From loop(): watches the sensor (about twenty looks a second while awake).
void waveTick();
// Serial "Q wave": the resting reading and whether a hand is there.
void wavePrint();

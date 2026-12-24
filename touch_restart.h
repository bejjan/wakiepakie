// Restarts the touch controller when the cable goes in or out. Without the cable the clock has no ground,
// and the controller then missed most taps (about 70 % by the user's count); it was started with the cable
// in. The idea is that it takes its resting level anew when it starts: its makers don't say so in anything
// public, so "Q tap test" (tap_test.cpp) measures whether it helps.
#pragma once

bool touchRestart();     // as at startup, about 0.2 s; false if it didn't answer
void touchRestartTick(); // from loop()
bool touchRestartDue();  // the cable has just gone in or out: no nap before it

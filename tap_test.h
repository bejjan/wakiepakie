// Counts taps on battery in five conditions, to find out why the touch screen misses them without the cable
// (developer, serial "Q tap test"). It starts when the cable is pulled, and keeps its result over a restart:
// "Q tap result" prints it afterwards.
#pragma once

void runTapTest();
void tapTestPrint();

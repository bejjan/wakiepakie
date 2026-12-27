// Counts taps on battery, ten on each of six pages, to compare one way with another (with and without a
// cable in the clock, say): the touch screen misses them when too little metal is joined to ground
// (developer, serial "Q tap test"). It starts when the cable is pulled, and keeps its result over a restart:
// "Q tap result" prints it afterwards.
#pragma once

void runTapTest();
void tapTestPrint();

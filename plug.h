// The USB cable: a few notes when it goes in, and when it comes out. The fuel gauge needs seconds to
// tell, and a sleeping clock looks at it once a minute; this sees it at once, and wakes for it.
#pragma once

void plugBegin();     // after Serial.begin()
void plugTick();      // from loop()
bool plugChanging();  // it has just gone in or out: look again before sleeping
void plugBeforeNap(); // plugging it in ends the nap
void plugAfterNap();
void plugCommand(const char *arg); // serial "Q plug"

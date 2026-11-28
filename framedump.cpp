// Debug: send the 1-bit frame buffer over serial (the 'Z' command), so a
// screen can be turned into a PNG on a computer and compared with the design.
// The buffer is private in the Inkplate driver; this file alone opens it up.
#define private public
#define protected public
#include "Inkplate.h"
#undef private
#undef protected

extern Inkplate display;

void dumpFrame()
{
    const int bytes = 600 * 600 / 8;
    Serial.printf("FRAME %d\n", bytes);
    Serial.flush();
    Serial.write(display._partial, bytes);
    Serial.flush();
    Serial.println();
}

// Auto light: on USB, the front light follows the room, read by the ambient
// light sensor on the side of the clock - a gentle glow in the dark, more in a
// dim room, off in daylight. Never on battery (it would cost more than the
// clock itself). The touch light still lights up brighter on a tap and fades
// back to this level.
#pragma once

#include <stdint.h>

// From loop(): reads the sensor every couple of seconds.
void autoLightTick();
// The front light level it wants now (0-63; 0 = off).
uint8_t autoLightLevel();
// Serial "Q autolight": the reading and the level.
void autoLightPrint();

// Which day is whose name day in Sweden. No Arduino dependencies, so it can be tested on the host (see
// test/).
#pragma once

#include <stdint.h>

// The first word of it that has one: "farmor Åsa" has Åsa's. false: none has.
bool nameDayOf(const char *name, uint8_t *month, uint8_t *day);

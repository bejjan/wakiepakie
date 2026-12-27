// Small text helpers. No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stddef.h>

// Upper-cases the first letter of a UTF-8 string in place: a-z and the
// Latin-1 letters (å ä ö é ...). Anything else is left alone.
void capitalizeFirst(char *s);

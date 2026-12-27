// The magic wand in "Rita" (design Update 109): it turns the line she has drawn into a vine, grass, houses,
// a caterpillar, a rainbow or paw prints. The recipe is the design's tools/magi_rules.py, step by step. No
// Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include "paper.h"

enum WandPen : uint8_t
{
    WAND_VINE,
    WAND_GRASS,
    WAND_HOUSES,
    WAND_CATERPILLAR,
    WAND_RAINBOW,
    WAND_PAWS,
    WAND_PENS,
};

// The line: at most so many points and so long (in cells). A longer one is several.
const int WAND_POINTS = 400, WAND_LENGTH = 1200;

// n points she touched; just one, or hardly a line, is enough. seed: the number of the stroke on the
// paper. false: there's no memory.
bool wandDraw(Ink &ink, WandPen pen, const Spot *points, int n, int seed);

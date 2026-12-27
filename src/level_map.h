// The map of a game's levels: a path from one to the next, back and forth, twelve at the most. For "Klossar" (eight of them) and "Matte". It only draws what it's given.
#pragma once

#include "pixel.h"

const int MAP_NODES = 12;
struct LevelMap
{
    const char *title;
    int total;  // at the top right: her stars, or her cups
    int first;  // the number of the first level
    int count;
    int here;   // the chosen one; -1: it's on another map. With cups it may be a locked one
    bool cups;  // "Matte": a cup in each place instead of stars, with the number below
    int scenery; // what the arrows to the other maps show: 0 to MAP_SCENERIES - 1
    bool before, after; // there are more maps
    const char *button;
    bool list; // there's a highscore list for the chosen one
    struct
    {
        bool open, done;
        uint8_t stars; // a bit for each of the three (not with cups)
    } node[MAP_NODES];
};
const int MAP_SCENERIES = 8;
// T_BACK, and T_SPOT_0 + the level's place, or one of these:
const uint8_t SPOT_MAP_BEFORE = MAP_NODES, SPOT_MAP_AFTER = MAP_NODES + 1, SPOT_MAP_PLAY = MAP_NODES + 2,
              SPOT_MAP_LIST = MAP_NODES + 3, SPOT_MAP_CUP = MAP_NODES + 4; // the big one, when she has it
void pageMap(const LevelMap &m);

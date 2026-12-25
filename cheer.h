// The games' sounds, and the confetti when she has won something. The buzzer has one volume, so what's
// meant to be softer (the others' steps in "Duell") is shorter instead.
#pragma once

#include <stdint.h>

enum GameSound : uint8_t
{
    SOUND_RIGHT, // n: how many in a row, higher each time
    SOUND_WRONG,
    SOUND_GALLOP, // her step in "Duell"; n: how far she is, 1 to 10
    SOUND_DAD_STEP,
    SOUND_MOA_STEP,
    SOUND_DAD_SLIP,
    SOUND_MOA_SLIP,
    SOUND_PICK, // a block is held
    SOUND_NOTCH, // it's dragged past a square
    SOUND_DROP,
    SOUND_STUCK, // it can't move
    SOUND_OUT,   // the smiling one slides out
    SOUND_THIRD, // from here on: when it's over
    SOUND_SECOND,
    SOUND_WON,
    SOUND_FIRST,
};
void gameSound(GameSound s, int n = 1);
void gameSoundSoftly(GameSound s); // not over another one

// Before the page she's going to. party: with confetti, which falls for as long as the melody plays.
void cheer(GameSound s, bool party);
void drawConfetti(); // before the rest of that page; nothing if there's no party
void cheerTick();

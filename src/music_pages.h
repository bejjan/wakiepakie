// "Gör musik": the layouts of its pages (design Update 80), in pure black and white on the pixel
// canvas (pixel.h). Like pixel_pages.h: they only draw what they're given.
#pragma once

#include "pixel.h"
#include "songs.h"

struct SongRow
{
    const Song *song;
    char name[SONG_NAME_SIZE];
    bool wakes; // it's the alarm's
};
const int SONG_ROWS_SHOWN = 4;
// K1; K1e without any. page: "1/2", or nullptr. canAdd: there's room for another.
void pageSongs(const SongRow *rows, int count, const char *page, bool canAdd);

struct EditorPage // K2, K2s, K2p; K2l long, K2v waltz, K2o two octaves
{
    const Song *song;
    int part;      // which bar
    int view;      // the row at the top (SONG_VIEW_MID with one octave)
    NoteSign sign; // for the next note
    int beat;      // the first of the two steps that sound; -1: it isn't playing
    int downStep, downRow; // the place under the finger, in the bar and from the top; -1: none
};
void pageEditor(const EditorPage &p);
// Where in the grid a cell of the canvas is, in the bar and from the top; the nearest, if it's outside.
void editorCell(const Song &s, int x, int y, int *step, int *row);

const int SONG_SETTINGS = 5; // tempo, length, swing, beat, octaves
void pageSongSettings(const Song &s, bool playing); // K6, K6p

void pageSong(const char *name, const Song &song, bool wakes); // K3, K3a
void pageDeleteSong(const char *name);                         // K4

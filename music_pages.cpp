#include "music_pages.h"

#include "app.h"

static uint8_t paperOn(uint8_t ink)
{
    return 7 - ink;
}

// The melody as a small picture: a mark a step, w cells wide, each row of the grid h cells high.
static void picture(const Song &s, int x, int y, int w, int h, int steps, uint8_t ink)
{
    for (int i = 0; i < steps; i++)
        if (s.steps[i])
            pxRect(x + i * w, y + noteRow(s.steps[i]) * h, w, h - 1, ink);
}

// Something to read where there's a button at other times.
static void flatPlate(int y, int h, int icon, const char *text)
{
    PxFace f = pxPanel(10, y, 180, h);
    pxGroup(10, 190, pxMid(y, h, 0, true), icon, PX_LABEL, text, f.ink, 5);
}

// ---- K1: the songs -------------------------------------------------------------------------

void pageSongs(const SongRow *rows, int count, const char *page, bool canAdd)
{
    pxHeader(tr(page ? S_MUSIC_TITLE_SHORT : S_MUSIC_TITLE), T_BACK);
    if (page)
        pxTextButton(147, 10, 43, 26, page, T_SONG_PAGE, -1, PX_DARK, true);
    if (!count)
    {
        PxFace f = pxPanel(10, 39, 180, 151);
        pxIcon(IC_KEYS, 100, 79, f.ink);
        pxText(PX_LABEL, tr(S_MUSIC_EMPTY), 100, 103, f.ink, PX_CENTER);
        pxTextButton(40, 118, 120, 36, tr(S_MUSIC_NEW), T_SONG_NEW, IC_PLUS, PX_DARK);
        return;
    }
    for (int i = 0; i < count; i++)
    {
        int y = 39 + i * 29;
        PxFace f = pxButton(10, y, 180, 28, PX_LIGHT, T_SONG_0 + i);
        float m = pxMid(y, 28, f.d);
        pxIcon(rows[i].wakes ? IC_BELL : IC_NOTE, 25, m, f.ink);
        pxTextMid(PX_LABEL, rows[i].name, 38, m, f.ink, PX_LEFT);
        picture(*rows[i].song, 133, y + 6 + f.d, 2, 2, 16, f.ink);
        pxIcon(IC_FORWARD, 179.5f, m, f.ink);
    }
    if (canAdd)
        pxTextButton(10, 156, 180, 34, tr(S_MUSIC_NEW), T_SONG_NEW, IC_PLUS, PX_DARK);
    else
        flatPlate(156, 34, -1, tr(S_MUSIC_FULL));
}

// ---- K2: the editor --------------------------------------------------------------------------

static const int GRID_X = 29, GRID_Y = 40, STEP_W = 20, ROW_H = 14, PART_STEPS = 8;

void editorCell(int x, int y, int *step, int *row)
{
    *step = constrain((x - GRID_X) / STEP_W, 0, PART_STEPS - 1);
    *row = constrain((y - GRID_Y) / ROW_H, 0, SONG_ROWS - 1);
}

// A flat plate in parts of which one is chosen. draw(i, x, ink): what's on part i.
template <class Draw>
static void segments(int x, int y, int h, int count, int w, uint8_t firstId, int chosen, Draw draw)
{
    uint8_t ink = pxPanel(x, y, count * w + 5, h).ink;
    for (int i = 0; i < count; i++)
    {
        int left = x + 2 + i * w;
        uint8_t id = firstId + i;
        pxArea(left, y, w, h, id, true);
        bool on = i == chosen, down = !on && pxPressed == id;
        if (!on && i && i - 1 != chosen)
            pxRect(left, y + 8, 1, h - 16, ink);
        if (on)
            pxBox(left, y + 2, w + 1, h - 4, ink);
        else if (down)
            pxBox(left + 1, y + 2, w - 1, h - 4, ink);
        draw(i, left, on || down ? paperOn(ink) : ink);
    }
}

static void note(int step, uint8_t v, uint8_t ink)
{
    int x = GRID_X + step * STEP_W, y = GRID_Y + noteRow(v) * ROW_H + 1;
    pxBox(x, y, 18, 12, ink);
    if (noteSign(v) != NOTE_PLAIN)
        pxIcon(noteSign(v) == NOTE_SHARP ? IC_SHARP : IC_FLAT, x + 9, y + 6, paperOn(ink));
}

// The place under the finger: an outline as large as its cell, a hair inside the notes beside it, so
// it covers none of them. In it, the note that's put there, or
// just its sign, which fills it; empty when one is taken away.
static void pressedNote(int step, int row, uint8_t v, uint8_t ink)
{
    int x = GRID_X + step * STEP_W - 1, y = GRID_Y + row * ROW_H;
    pxBox(x, y, STEP_W, ROW_H, ink);
    pxBox(x + 1, y + 1, STEP_W - 2, ROW_H - 2, paperOn(ink));
    if (v && noteSign(v) == NOTE_PLAIN)
        pxBox(x + 2, y + 2, STEP_W - 4, ROW_H - 4, ink);
    else if (v)
        pxIcon(noteSign(v) == NOTE_SHARP ? IC_SHARP : IC_FLAT, x + 10, y + 7, ink);
}

static void grid(const EditorPage &p)
{
    uint8_t ink = pxPanel(10, 39, 180, 116).ink;
    const int HEIGHT = SONG_ROWS * ROW_H + 1;
    auto dots = [](int step, uint8_t color) {
        for (int row = 0; row < SONG_ROWS; row++)
            pxRect(GRID_X + step * STEP_W + 8, GRID_Y + row * ROW_H + 6, 2, 2, color);
    };
    pxRect(GRID_X - 2, GRID_Y, 1, HEIGHT, ink);
    for (int step = 0; step < PART_STEPS; step++)
        dots(step, ink);
    for (int y = 1; y < HEIGHT; y += 4) // the middle
        pxRect(GRID_X - 1 + 4 * STEP_W, GRID_Y + y, 1, 2, ink);
    const char *names = tr(S_MUSIC_NOTE_NAMES);
    for (int row = 0; row < SONG_ROWS; row++)
    {
        char name[2] = {names[row], 0};
        bool down = row == p.downRow;
        if (down) // beside the finger, which covers the place itself
            pxBox(12, GRID_Y + row * ROW_H, 14, ROW_H, ink);
        pxTextMid(PX_LABEL, name, 19, GRID_Y + row * ROW_H + 7, down ? paperOn(ink) : ink);
    }
    int first = p.part * PART_STEPS, beat = p.beat < 0 ? -9 : p.beat - first;
    if (beat >= 0 && beat < PART_STEPS)
    {
        pxRect(GRID_X - 1 + beat * STEP_W, GRID_Y, 2 * STEP_W, HEIGHT, ink);
        dots(beat, paperOn(ink)), dots(beat + 1, paperOn(ink));
    }
    for (int step = 0; step < PART_STEPS; step++)
        if (uint8_t v = p.song->steps[first + step])
            note(step, v, step == beat || step == beat + 1 ? paperOn(ink) : ink);
    if (p.downStep >= 0)
        pressedNote(p.downStep, p.downRow, p.song->steps[first + p.downStep], ink);
}

void pageEditor(const EditorPage &p)
{
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    segments(40, 10, 26, 3, 33, T_SIGN_0, p.sign, [](int i, int x, uint8_t ink) {
        static const PxIcon ICONS[] = {IC_NOTE, IC_SHARP, IC_FLAT};
        pxIcon(ICONS[i], x + 17, 23, ink);
    });
    pxTextButton(147, 10, 43, 26, tr(S_COMMON_DONE), T_SONG_DONE, -1, PX_DARK);

    pxArea(GRID_X - 1, GRID_Y, PART_STEPS * STEP_W + 1, SONG_ROWS * ROW_H + 1, T_SONG_GRID, true);
    grid(p);

    pxIconButton(10, 158, 43, 32, p.beat < 0 ? IC_PLAY : IC_PAUSE, T_SONG_PLAY, PX_DARK, true);
    segments(56, 158, 32, SONG_STEPS / PART_STEPS, 21, T_SONG_PART_0, p.part, [&](int i, int x, uint8_t ink) {
        bool empty = true;
        for (int k = 0; k < PART_STEPS; k++)
            if (uint8_t v = p.song->steps[i * PART_STEPS + k])
            {
                pxRect(x + 3 + k * 2, 162 + noteRow(v) * 3, 2, 2, ink);
                empty = false;
            }
        char number[2] = {(char)('1' + i), 0};
        if (empty)
            pxTextMid(PX_LABEL, number, x + 11, 174, ink);
    });

    static const Str SPEEDS[SONG_SPEEDS] = {S_MUSIC_SLOW, S_MUSIC_MEDIUM, S_MUSIC_FAST};
    PxFace f = pxButton(149, 158, 41, 32, PX_LIGHT, T_SONG_SPEED, true);
    pxText(PX_SMALL, tr(SPEEDS[p.song->speed]), 169.5f, 184 + f.d, f.ink, PX_CENTER);
    for (int i = 0; i < SONG_SPEEDS; i++)
    {
        int h = 4 + i * 4, x = 157 + i * 9, y = 176 + f.d - h;
        pxBox(x, y, 7, h, f.ink, 1);
        if (i > p.song->speed)
            pxBox(x + 1, y + 1, 5, h - 2, paperOn(f.ink), 0);
    }
}

// ---- K3 and K4: a song -------------------------------------------------------------------------

void pageSong(const char *name, const Song &song, bool wakes)
{
    pxHeader(name, T_BACK);
    pxIconButton(164, 10, 26, 26, IC_TRASH, T_SONG_DELETE, PX_DARK);
    PxFace f = pxPanel(10, 39, 180, 64);
    pxSpriteInPlace(pxNight ? SP_CARD_DAD_EXCITED_56_BLACK : SP_CARD_DAD_EXCITED_56);
    picture(song, 83, 55, 3, 4, SONG_STEPS, f.ink);
    pxTextButton(10, 106, 89, 27, tr(S_TUNE_PLAY), T_SONG_PLAY, IC_PLAY, PX_LIGHT, true);
    pxTextButton(101, 106, 89, 27, tr(S_MUSIC_CHANGE), T_SONG_EDIT, IC_PEN, PX_LIGHT);
    pxTextButton(10, 135, 180, 27, tr(S_MUSIC_RENAME), T_SONG_RENAME, -1, PX_LIGHT);
    if (wakes)
        flatPlate(164, 26, IC_CHECK, tr(S_MUSIC_WAKES));
    else if (songNotes(song) < SONG_ALARM_NOTES)
        flatPlate(164, 26, -1, tr(S_MUSIC_TOO_FEW));
    else
        pxTextButton(10, 164, 180, 26, tr(S_MUSIC_WAKE_ME), T_SONG_WAKE, IC_BELL, PX_DARK, true);
}

void pageDeleteSong(const char *name)
{
    pxHeader(tr(S_MUSIC_DELETE_TITLE), T_BACK);
    PxFace f = pxPanel(10, 39, 180, 83);
    pxSpriteInPlace(pxNight ? SP_CARD_MOA_SURPRISED_62_BLACK : SP_CARD_MOA_SURPRISED_62);
    bool fits = pxTextWidth(PX_TITLE, name) <= 106;
    pxText(fits ? PX_TITLE : PX_LABEL, name, 133, 72, f.ink, PX_CENTER);
    pxText(PX_LABEL, tr(S_MUSIC_DELETE_1), 133, 88, f.ink, PX_CENTER);
    pxText(PX_LABEL, tr(S_MUSIC_DELETE_2), 133, 101, f.ink, PX_CENTER);
    pxTextButton(10, 125, 180, 31, tr(S_MUSIC_KEEP), T_SONG_KEEP, IC_BACK, PX_DARK);
    pxTextButton(10, 159, 180, 31, tr(S_MUSIC_DELETE), T_SONG_REMOVE, IC_TRASH, PX_LIGHT);
}

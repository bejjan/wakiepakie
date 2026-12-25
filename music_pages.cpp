#include "music_pages.h"

#include "app.h"

static uint8_t paperOn(uint8_t ink)
{
    return 7 - ink;
}

// The melody as a small picture: a mark a step, w cells wide, in the height of eight rows, each h cells.
static void picture(const Song &s, int x, int y, int w, int h, int steps, uint8_t ink)
{
    for (int i = 0; i < steps; i++)
        if (uint8_t v = songHeard(s, i))
        {
            if (s.octaves) // twice the rows, half as far apart
                pxRect(x + i * w, y + noteRow(v) * h / 2, w, h / 2, ink);
            else
                pxRect(x + i * w, y + (noteRow(v) - SONG_VIEW_MID) * h, w, h - 1, ink);
        }
}

// Something to read where there's a button at other times.
static void flatPlate(int y, int h, int icon, const char *text)
{
    PxFace f = pxPanel(10, y, 180, h);
    pxGroup(10, 190, pxMid(y, h, 0, true), icon, PX_LABEL, text, f.ink, 5);
}

// ---- K1: the songs -------------------------------------------------------------------------

// A song's name in at most two lines, width wide.
static void drawName(const char *name, int x, float middle, int width, uint8_t ink)
{
    char line[2][SONG_NAME_SIZE + 4];
    snprintf(line[0], sizeof(line[0]), "%s", name);
    if (pxTextWidth(PX_LABEL, name) <= width)
    {
        pxTextMid(PX_LABEL, name, x, middle, ink, PX_LEFT);
        return;
    }
    for (char *space; pxTextWidth(PX_LABEL, line[0]) > width && (space = strrchr(line[0], ' '));)
        *space = 0;
    if (pxTextWidth(PX_LABEL, line[0]) > width) // one long word
    {
        pxFit(PX_LABEL, line[0], width);
        pxTextMid(PX_LABEL, line[0], x, middle, ink, PX_LEFT);
        return;
    }
    snprintf(line[1], sizeof(line[1]), "%s", name + strlen(line[0]) + 1);
    pxFit(PX_LABEL, line[1], width);
    pxTextMid(PX_LABEL, line[0], x, middle - 7, ink, PX_LEFT);
    pxTextMid(PX_LABEL, line[1], x, middle + 5, ink, PX_LEFT);
}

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
        drawName(rows[i].name, 38, m, 91, f.ink);
        picture(*rows[i].song, 133, y + 6 + f.d, 2, 2, 16, f.ink);
        pxIcon(IC_FORWARD, 179.5f, m, f.ink);
    }
    if (canAdd)
        pxTextButton(10, 156, 180, 34, tr(S_MUSIC_NEW), T_SONG_NEW, IC_PLUS, PX_DARK);
    else
        flatPlate(156, 34, -1, tr(S_MUSIC_FULL));
}

// ---- K2: the editor --------------------------------------------------------------------------

static const int GRID_X = 29, GRID_Y = 40, ROW_H = 14;

static int stepWidth(const Song &s)
{
    return s.waltz ? 26 : 20;
}

void editorCell(const Song &s, int x, int y, int *step, int *row)
{
    *step = constrain((x - GRID_X) / stepWidth(s), 0, songBar(s) - 1);
    *row = constrain((y - GRID_Y) / ROW_H, 0, SONG_VIEW - 1);
}

// A flat plate in parts, of which one can be chosen (-1: none). draw(i, x, ink): what's on part i.
struct Segment
{
    uint8_t id; // 0: nothing here
    int width;
    bool line; // a thin line before it, unless one of the two is chosen
    Segment(uint8_t id = 0, int width = 0, bool line = true) : id(id), width(width), line(line) {}
};
template <class Draw>
static void segments(int x, int y, int h, const Segment *parts, int count, int chosen, Draw draw)
{
    int width = 5;
    for (int i = 0; i < count; i++)
        width += parts[i].width;
    uint8_t ink = pxPanel(x, y, width, h).ink;
    int left = x + 2;
    for (int i = 0; i < count; left += parts[i++].width)
    {
        const int w = parts[i].width;
        const uint8_t id = parts[i].id;
        if (!id)
            continue;
        pxArea(left, y, w, h, id, true);
        bool on = i == chosen, down = !on && pxPressed == id;
        if (i && parts[i].line && parts[i - 1].id && !on && i - 1 != chosen)
            pxRect(left, y + 8, 1, h - 16, ink);
        if (on)
            pxBox(left, y + 2, w + 1, h - 4, ink);
        else if (down)
            pxBox(left + 1, y + 2, w - 1, h - 4, ink);
        draw(i, left, on || down ? paperOn(ink) : ink);
    }
}

// What the next tap in the grid places, and with two octaves the way up and down.
static void signs(const EditorPage &p)
{
    const int w = p.song->octaves ? 20 : 33;
    const Segment SIGNS[] = {{T_SIGN_0, w}, {T_SIGN_0 + 1, w}, {T_SIGN_0 + 2, w}};
    segments(40, 10, 26, SIGNS, 3, p.sign, [w](int i, int x, uint8_t ink) {
        static const PxIcon ICONS[] = {IC_NOTE, IC_SHARP, IC_FLAT};
        pxIcon(ICONS[i], x + (w + 1) / 2.0f, 23, ink);
    });
    if (!p.song->octaves)
        return;
    const Segment WAYS[] = {{(uint8_t)(p.view > SONG_VIEW_HIGH ? T_SONG_UP : T_NONE), 15},
                            {(uint8_t)(p.view < SONG_VIEW_LOW ? T_SONG_DOWN : T_NONE), 15}};
    segments(108, 10, 26, WAYS, 2, -1, [](int i, int x, uint8_t ink) {
        pxIcon(i ? IC_DOWN_SMALL : IC_UP_SMALL, x + 8, 23, ink);
    });
}

static void note(int x, int row, int width, uint8_t v, uint8_t ink)
{
    int y = GRID_Y + row * ROW_H + 1;
    pxBox(x, y, width - 2, 12, ink);
    if (noteSign(v) != NOTE_PLAIN)
        pxIcon(noteSign(v) == NOTE_SHARP ? IC_SHARP : IC_FLAT, x + width / 2 - 1, y + 6, paperOn(ink));
}

// The place under the finger: an outline as large as its cell, a hair inside the notes beside it, so
// it covers none of them. In it, the note that's put there, or
// just its sign, which fills it; empty when one is taken away.
static void pressedNote(int x, int row, int width, uint8_t v, uint8_t ink)
{
    int y = GRID_Y + row * ROW_H;
    x--;
    pxBox(x, y, width, ROW_H, ink);
    pxBox(x + 1, y + 1, width - 2, ROW_H - 2, paperOn(ink));
    if (v && noteSign(v) == NOTE_PLAIN)
        pxBox(x + 2, y + 2, width - 4, ROW_H - 4, ink);
    else if (v)
        pxIcon(noteSign(v) == NOTE_SHARP ? IC_SHARP : IC_FLAT, x + width / 2, y + 7, ink);
}

static void grid(const EditorPage &p)
{
    const Song &s = *p.song;
    const int BAR = songBar(s), W = stepWidth(s), HEIGHT = SONG_VIEW * ROW_H + 1;
    uint8_t ink = pxPanel(10, 39, 180, 116).ink;
    auto dots = [W](int step, uint8_t color) {
        for (int row = 0; row < SONG_VIEW; row++)
            pxRect(GRID_X - 2 + step * W + W / 2, GRID_Y + row * ROW_H + 6, 2, 2, color);
    };
    pxRect(GRID_X - 2, GRID_Y, 1, HEIGHT, ink);
    for (int step = 0; step < BAR; step++)
        dots(step, ink);
    for (int middle = s.waltz ? 2 : 4; middle < BAR; middle += 2) // the middle, or a waltz's three beats
    {
        for (int y = 1; y < HEIGHT; y += 4)
            pxRect(GRID_X - 1 + middle * W, GRID_Y + y, 1, 2, ink);
        if (!s.waltz)
            break;
    }
    const char *names = tr(S_MUSIC_NOTE_NAMES) + p.view;
    for (int row = 0; row < SONG_VIEW; row++)
    {
        char name[2] = {names[row], 0};
        bool down = row == p.downRow;
        if (down) // beside the finger, which covers the place itself
            pxBox(12, GRID_Y + row * ROW_H, 14, ROW_H, ink);
        pxTextMid(PX_LABEL, name, 19, GRID_Y + row * ROW_H + 7, down ? paperOn(ink) : ink);
    }
    int first = p.part * BAR, beat = p.beat < 0 ? -9 : p.beat - first;
    if (beat >= 0 && beat < BAR)
    {
        pxRect(GRID_X - 1 + beat * W, GRID_Y, 2 * W, HEIGHT, ink);
        dots(beat, paperOn(ink)), dots(beat + 1, paperOn(ink));
    }
    for (int step = 0; step < BAR; step++)
        if (uint8_t v = songHeard(s, first + step))
        {
            int row = noteRow(v) - p.view, x = GRID_X + step * W;
            uint8_t color = step == beat || step == beat + 1 ? paperOn(ink) : ink;
            if (row >= 0 && row < SONG_VIEW)
                note(x, row, W, v, color);
            else // a small arrow: it's above or below what shows
                for (int i = 0; i < 3; i++)
                    pxRect(x + W / 2 - 2 - i, row < 0 ? 41 + i : 152 - i, 2 + 2 * i, 1, color);
        }
    if (p.downStep >= 0)
        pressedNote(GRID_X + p.downStep * W, p.downRow, W, s.steps[first + p.downStep], ink);
}

// Four of the song's bars: a tap goes there. In a longer song, arrows to the four before and after.
static void barParts(const EditorPage &p)
{
    const Song &s = *p.song;
    const int BAR = songBar(s), first = p.part / 4 * 4, w = songBars(s) > 4 ? 19 : 26;
    const bool more = songBars(s) > 4;
    auto bar = [&](int i, int x, uint8_t ink) {
        bool empty = true;
        for (int k = 0; k < BAR; k++)
            if (uint8_t v = songHeard(s, (first + i) * BAR + k))
            {
                int row = noteRow(v) - (s.octaves ? 0 : SONG_VIEW_MID);
                int y = more ? (s.octaves ? row : row * 2) : s.octaves ? row * 8 / 5 : row * 3;
                pxRect(x + (w + 1 - BAR * 2) / 2 + k * 2, 162 + y, 2, 2, ink);
                empty = false;
            }
        char number[4];
        snprintf(number, sizeof(number), "%d", first + i + 1);
        if (more)
            pxText(PX_SMALL, number, x + 10, 186, ink, PX_CENTER);
        else if (empty)
            pxTextMid(PX_LABEL, number, x + 13.5f, 174, ink);
    };
    if (!more)
    {
        Segment parts[4];
        for (int i = 0; i < 4; i++)
            parts[i] = {(uint8_t)(T_SONG_PART_0 + i), w};
        segments(45, 158, 32, parts, 4, p.part, bar);
        return;
    }
    Segment parts[6];
    parts[0] = {(uint8_t)(first ? T_SONG_BEFORE : T_NONE), 14};
    for (int i = 0; i < 4; i++)
        parts[i + 1] = {(uint8_t)(T_SONG_PART_0 + i), w, i > 0};
    parts[5] = {(uint8_t)(first + 4 < songBars(s) ? T_SONG_AFTER : T_NONE), 14, false};
    segments(45, 158, 32, parts, 6, p.part - first + 1, [&](int i, int x, uint8_t ink) {
        if (i == 0)
            pxIcon(IC_BACK_SMALL, x + 6.5f, 174, ink);
        else if (i == 5)
            pxIcon(IC_FORWARD_SMALL, x + 8.5f, 174, ink);
        else
            bar(i - 1, x, ink);
    });
}

void pageEditor(const EditorPage &p)
{
    const Song &s = *p.song;
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    signs(p);
    pxTextButton(147, 10, 43, 26, tr(S_COMMON_DONE), T_SONG_DONE, -1, PX_DARK);

    pxArea(GRID_X - 1, GRID_Y, songBar(s) * stepWidth(s) + 1, SONG_VIEW * ROW_H + 1, T_SONG_GRID, true);
    grid(p);

    pxIconButton(10, 158, 32, 32, p.beat < 0 ? IC_PLAY : IC_PAUSE, T_SONG_PLAY, PX_DARK, true);
    barParts(p);
    pxIconButton(158, 158, 32, 32, IC_GEAR, T_SONG_SETTINGS, PX_DARK);
}

// ---- K6: the song's settings -------------------------------------------------------------------

// A column from y 11 up, in a picture of 33 x 11 cells.
static void column(int x, int y, int w, int h, bool full, uint8_t ink)
{
    pxBox(x, y + 11 - h, w, h, ink, min(w, h) > 3 ? 1 : 0);
    if (!full)
        pxBox(x + 1, y + 12 - h, w - 2, h - 2, paperOn(ink), 0);
}

static void choicePicture(int setting, int choice, int x, int y, uint8_t ink)
{
    switch (setting)
    {
    case 0: // tempo
        for (int i = 0; i < 3; i++)
            column(x + 5 + i * 8, y, 7, 3 + i * 4, i <= choice, ink);
        break;
    case 2: // swing: long, short, long, short
    {
        static const uint8_t AT[3][5] = {{0, 8, 16, 24, 32}, {0, 10, 16, 26, 32}, {0, 12, 16, 28, 32}};
        for (int i = 0; i < 4; i++)
            column(x + AT[choice][i] + 1, y, AT[choice][i + 1] - AT[choice][i] - 1, 7, true, ink);
        break;
    }
    case 3: // four beats, or three
        for (int i = 0, n = 4 - choice; i < n; i++)
            column(x + (33 - (n * 8 - 1)) / 2 + i * 8, y, 7, i ? 6 : 11, true, ink);
        break;
    case 4: // piano keys
        for (int i = 0, n = 1 + choice; i < n; i++)
        {
            int left = x + (33 - n * 15 - (n - 1)) / 2 + i * 16;
            pxRect(left, y, 15, 11, ink);
            pxRect(left + 1, y + 1, 13, 9, paperOn(ink));
            for (int k = 1; k <= 2; k++)
            {
                pxRect(left + k * 5, y + 1, 1, 9, ink);
                pxRect(left + k * 5 - 1, y + 1, 3, 5, ink);
            }
        }
        break;
    }
}

void pageSongSettings(const Song &s, bool playing)
{
    static const struct
    {
        Str name;
        int count;
        Str words[3];
    } ROWS[SONG_SETTINGS] = {
        {S_MUSIC_TEMPO, 3, {S_MUSIC_SLOW, S_MUSIC_MEDIUM, S_MUSIC_FAST}},
        {S_MUSIC_LENGTH, 3, {S_MUSIC_BARS, S_MUSIC_BARS, S_MUSIC_BARS}},
        {S_MUSIC_SWING, 3, {S_MUSIC_SWING_OFF, S_MUSIC_SWING_SOME, S_MUSIC_SWING_LOTS}},
        {S_MUSIC_BEAT, 2, {S_MUSIC_BEAT_NORMAL, S_MUSIC_BEAT_WALTZ}},
        {S_MUSIC_OCTAVES, 2, {S_MUSIC_OCTAVES_ONE, S_MUSIC_OCTAVES_TWO}},
    };
    const int CHOSEN[SONG_SETTINGS] = {s.speed, s.length, s.swing, s.waltz, s.octaves};
    pxHeader(tr(S_MUSIC_SETTINGS), T_BACK);
    pxIconButton(164, 10, 26, 26, playing ? IC_PAUSE : IC_PLAY, T_SONG_PLAY, PX_DARK, true);
    for (int row = 0; row < SONG_SETTINGS; row++)
    {
        const auto &r = ROWS[row];
        const int y = 39 + row * 30;
        pxTextMid(PX_LABEL, tr(r.name), 12, y + 15, pxInk(), PX_LEFT);
        Segment choices[3];
        for (int i = 0; i < r.count; i++)
            choices[i] = {(uint8_t)(T_SONG_CHOICE_0 + row * 3 + i), r.count == 3 ? (i ? 40 : 39) : 59 + i};
        segments(66, y, 29, choices, r.count, CHOSEN[row], [&](int i, int x, uint8_t ink) {
            const float middle = x + (choices[i].width + 1) / 2.0f;
            if (row == 1)
            {
                char bars[4];
                snprintf(bars, sizeof(bars), "%d", 4 << i);
                pxTextMid(PX_LABEL, bars, middle, y + 9.5f, ink);
            }
            else
                choicePicture(row, i, x + (choices[i].width + 1 - 33) / 2, y + 4, ink);
            pxText(PX_SMALL, tr(r.words[i]), middle, y + 25, ink, PX_CENTER);
        });
    }
}

// ---- K3 and K4: a song -------------------------------------------------------------------------

void pageSong(const char *name, const Song &song, bool wakes)
{
    const bool title = pxTextWidth(PX_TITLE, name) <= 117;
    pxHeader(title ? name : "", T_BACK);
    if (!title)
        drawName(name, 43, 23, 117, pxInk());
    pxIconButton(164, 10, 26, 26, IC_TRASH, T_SONG_DELETE, PX_DARK);
    PxFace f = pxPanel(10, 39, 180, 64);
    pxSpriteInPlace(pxNight ? SP_CARD_DAD_EXCITED_56_BLACK : SP_CARD_DAD_EXCITED_56);
    picture(song, 83, 55, 3, 4, 32, f.ink);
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
    char fitted[SONG_NAME_SIZE + 4];
    snprintf(fitted, sizeof(fitted), "%s", name);
    bool fits = pxTextWidth(PX_TITLE, name) <= 106;
    if (!fits)
        pxFit(PX_LABEL, fitted, 106);
    pxText(fits ? PX_TITLE : PX_LABEL, fitted, 133, 72, f.ink, PX_CENTER);
    pxText(PX_LABEL, tr(S_MUSIC_DELETE_1), 133, 88, f.ink, PX_CENTER);
    pxText(PX_LABEL, tr(S_MUSIC_DELETE_2), 133, 101, f.ink, PX_CENTER);
    pxTextButton(10, 125, 180, 31, tr(S_MUSIC_KEEP), T_SONG_KEEP, IC_BACK, PX_DARK);
    pxTextButton(10, 159, 180, 31, tr(S_MUSIC_DELETE), T_SONG_REMOVE, IC_TRASH, PX_LIGHT);
}

#include "songs.h"

#include <string.h>

Song songs[SONGS_MAX];
int songCount = 0;

static const uint8_t MIDI[SONG_ROWS] = {101, 100, 98, 96, 95, 93, 91, 89, 88, 86, 84, 83, 81, 79, 77}; // F7 E7 D7 C7 B6 .. F5
static const uint16_t STEP_MS[SONG_SPEEDS] = {400, 280, 200};
static const uint8_t SWING[SONG_SWINGS] = {50, 58, 67}; // % of each two steps' time for the first
static const uint8_t VERSION = 2;

int songAdd()
{
    if (songCount >= SONGS_MAX)
        return -1;
    int number = 1;
    while (songFind(number) >= 0)
        number++;
    Song &s = songs[songCount];
    memset(&s, 0, sizeof(s));
    s.number = number;
    s.speed = 1;
    return songCount++;
}

void songRemove(int i)
{
    if (i < 0 || i >= songCount)
        return;
    songCount--;
    memmove(songs + i, songs + i + 1, (songCount - i) * sizeof(Song));
}

int songFind(int number)
{
    for (int i = 0; i < songCount; i++)
        if (songs[i].number == number)
            return i;
    return -1;
}

uint8_t songHeard(const Song &s, int step)
{
    uint8_t note = step < songRoom(s) ? s.steps[step] : 0;
    int row = noteRow(note) - SONG_VIEW_MID;
    return s.octaves || (row >= 0 && row < SONG_VIEW) ? note : 0;
}

bool songEmpty(const Song &s)
{
    for (uint8_t note : s.steps)
        if (note)
            return false;
    return true;
}

int songNotes(const Song &s)
{
    int n = 0;
    for (int i = 0; i < SONG_STEPS; i++)
        n += songHeard(s, i) != 0;
    return n;
}

int songLength(const Song &s)
{
    int n = songRoom(s);
    while (n && !songHeard(s, n - 1))
        n--;
    return n;
}

bool songTap(Song &s, int step, int row, NoteSign sign)
{
    uint8_t &is = s.steps[step], note = songNote(row, sign);
    is = is == note ? 0 : note;
    return is;
}

uint16_t songNoteHz(uint8_t note)
{
    if (!note)
        return 0;
    int midi = MIDI[noteRow(note)];
    return midiToHz(noteSign(note) == NOTE_SHARP ? midi + 1 : noteSign(note) == NOTE_FLAT ? midi - 1 : midi);
}

uint16_t songStepMs(const Song &s)
{
    return STEP_MS[s.speed % SONG_SPEEDS];
}

uint32_t songStartMs(const Song &s, int step)
{
    uint32_t two = 2 * songStepMs(s);
    return step / 2 * two + (step % 2 ? two * SWING[s.swing % SONG_SWINGS] / 100 : 0);
}

int songLoopLength(const Song &s)
{
    int bar = songBar(s);
    return (songLength(s) + bar - 1) / bar * bar;
}

int songPlayable(const Song &s, Step *out, int max, bool loop)
{
    const uint16_t gap = 30; // as in parseRtttl()
    int n = 0, length = loop ? songLoopLength(s) : songLength(s);
    for (int i = 0; i < length && n + 2 <= max; i++)
    {
        out[n++] = {songNoteHz(songHeard(s, i)), (uint16_t)(songStartMs(s, i + 1) - songStartMs(s, i) - gap)};
        out[n++] = {0, gap};
    }
    return n;
}

// ---- Saving ------------------------------------------------------------------------------------
//
// Version 2, for each song: number, settings, the name's length and the name, how many steps and the
// steps, up to the last note (hidden ones too).
// Version 1: number, speed, the name in SONG_NAME_SIZE bytes and 32 steps, with row 0 = C7.

int songsPack(uint8_t *out)
{
    uint8_t *p = out;
    *p++ = VERSION;
    uint8_t &count = *p++;
    count = 0;
    for (int i = 0; i < songCount; i++)
    {
        const Song &s = songs[i];
        if (songEmpty(s))
            continue;
        count++;
        *p++ = s.number;
        *p++ = s.speed | s.length << 2 | s.swing << 4 | s.waltz << 6 | s.octaves << 7;
        int name = strnlen(s.name, SONG_NAME_SIZE - 1), steps = SONG_STEPS;
        while (!s.steps[steps - 1])
            steps--;
        *p++ = name;
        memcpy(p, s.name, name), p += name;
        *p++ = steps;
        memcpy(p, s.steps, steps), p += steps;
    }
    return p - out;
}

static bool good(const Song &s)
{
    bool ok = s.number >= 1 && s.number <= SONGS_MAX && songFind(s.number) < 0 && s.speed < SONG_SPEEDS &&
              s.length < SONG_LENGTHS && s.swing < SONG_SWINGS;
    for (uint8_t note : s.steps)
        ok = ok && (!note || (noteRow(note) >= 0 && noteRow(note) < SONG_ROWS && noteSign(note) <= NOTE_FLAT));
    return ok;
}

static bool unpack1(const uint8_t *in, int size)
{
    const int STEPS = 32, ROWS = 8, EACH = 2 + SONG_NAME_SIZE + STEPS;
    if (in[1] > SONGS_MAX || size != 2 + in[1] * EACH)
        return false;
    for (int i = 0; i < in[1]; i++)
    {
        const uint8_t *p = in + 2 + i * EACH;
        Song s = {};
        s.number = p[0];
        s.speed = p[1];
        memcpy(s.name, p + 2, SONG_NAME_SIZE - 1);
        bool ok = true;
        for (int k = 0; k < STEPS; k++)
            if (uint8_t note = p[2 + SONG_NAME_SIZE + k])
            {
                ok = ok && noteRow(note) >= 0 && noteRow(note) < ROWS;
                s.steps[k] = note + SONG_VIEW_MID;
            }
        if (ok && good(s)) // a damaged one is left out
            songs[songCount++] = s;
    }
    return true;
}

bool songsUnpack(const uint8_t *in, int size)
{
    songCount = 0;
    if (size >= 2 && in[0] == 1)
        return unpack1(in, size);
    if (size < 2 || in[0] != VERSION || in[1] > SONGS_MAX)
        return false;
    const uint8_t *p = in + 2, *end = in + size;
    for (int i = 0; i < in[1]; i++)
    {
        Song s = {};
        if (end - p < 3 || p[2] >= SONG_NAME_SIZE || end - p < 4 + p[2] || p[3 + p[2]] > SONG_STEPS ||
            end - p < 4 + p[2] + p[3 + p[2]])
        {
            songCount = 0;
            return false; // cut short
        }
        s.number = p[0];
        s.speed = p[1] & 3, s.length = p[1] >> 2 & 3, s.swing = p[1] >> 4 & 3, s.waltz = p[1] >> 6 & 1, s.octaves = p[1] >> 7;
        memcpy(s.name, p + 3, p[2]);
        p += 3 + p[2];
        memcpy(s.steps, p + 1, p[0]);
        p += 1 + p[0];
        if (good(s)) // a damaged one is left out
            songs[songCount++] = s;
    }
    if (p == end)
        return true;
    songCount = 0;
    return false;
}

#include "songs.h"

#include <string.h>

Song songs[SONGS_MAX];
int songCount = 0;

static const uint8_t MIDI[SONG_ROWS] = {96, 95, 93, 91, 89, 88, 86, 84}; // C7 B6 A6 G6 F6 E6 D6 C6
static const uint16_t STEP_MS[SONG_SPEEDS] = {400, 280, 200};
static const uint8_t VERSION = 1;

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

int songNotes(const Song &s)
{
    int n = 0;
    for (uint8_t note : s.steps)
        n += note != 0;
    return n;
}

int songLength(const Song &s)
{
    int n = SONG_STEPS;
    while (n && !s.steps[n - 1])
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

int songLoopLength(const Song &s)
{
    return (songLength(s) + SONG_PART - 1) / SONG_PART * SONG_PART;
}

int songPlayable(const Song &s, Step *out, int max, bool loop)
{
    const uint16_t ms = songStepMs(s), gap = 30; // as in parseRtttl()
    int n = 0, length = loop ? songLoopLength(s) : songLength(s);
    for (int i = 0; i < length && n + 2 <= max; i++)
    {
        out[n++] = {songNoteHz(s.steps[i]), (uint16_t)(ms - gap)};
        out[n++] = {0, gap};
    }
    return n;
}

int songsPack(uint8_t *out)
{
    uint8_t *p = out;
    *p++ = VERSION;
    uint8_t &count = *p++;
    count = 0;
    for (int i = 0; i < songCount; i++)
    {
        const Song &s = songs[i];
        if (!songNotes(s))
            continue;
        count++;
        *p++ = s.number;
        *p++ = s.speed;
        memcpy(p, s.name, SONG_NAME_SIZE), p += SONG_NAME_SIZE;
        memcpy(p, s.steps, SONG_STEPS), p += SONG_STEPS;
    }
    return p - out;
}

bool songsUnpack(const uint8_t *in, int size)
{
    songCount = 0;
    const int each = 2 + SONG_NAME_SIZE + SONG_STEPS;
    if (size < 2 || in[0] != VERSION || in[1] > SONGS_MAX || size != 2 + in[1] * each)
        return false;
    for (int i = 0; i < in[1]; i++)
    {
        const uint8_t *p = in + 2 + i * each;
        Song s;
        s.number = p[0];
        s.speed = p[1];
        memcpy(s.name, p + 2, SONG_NAME_SIZE);
        s.name[SONG_NAME_SIZE - 1] = 0;
        memcpy(s.steps, p + 2 + SONG_NAME_SIZE, SONG_STEPS);
        bool good = s.number >= 1 && s.number <= SONGS_MAX && s.speed < SONG_SPEEDS && songFind(s.number) < 0;
        for (uint8_t note : s.steps)
            good = good && (!note || (noteRow(note) >= 0 && noteRow(note) < SONG_ROWS && noteSign(note) <= NOTE_FLAT));
        if (good) // a damaged one is left out
            songs[songCount++] = s;
    }
    return true;
}

// Host tests for songs.cpp: her own songs.
//   c++ -std=c++17 -iquote src test/songs_test.cpp src/songs.cpp src/rtttl.cpp src/tunes.cpp -o build/songs_test && build/songs_test
#include "songs.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

int main()
{
    // Placing, changing and taking away.
    assert(songAdd() == 0 && songs[0].number == 1 && songs[0].speed == 1);
    Song &s = songs[0];
    assert(!songNotes(s) && !songLength(s));
    assert(songTap(s, 3, 5, NOTE_PLAIN) && songNotes(s) == 1 && songLength(s) == 4 && !songEmpty(s));
    assert(songTap(s, 3, 5, NOTE_FLAT) && songNotes(s) == 1); // another sign: changed
    assert(noteRow(s.steps[3]) == 5 && noteSign(s.steps[3]) == NOTE_FLAT);
    assert(songTap(s, 3, 6, NOTE_SHARP) && songNotes(s) == 1); // one note a step
    assert(!songTap(s, 3, 6, NOTE_SHARP) && !songNotes(s) && songEmpty(s));

    // The notes, all within what the buzzer can play. E flat and D sharp sound the same, but aren't.
    assert(songNoteHz(0) == 0);
    assert(songNoteHz(songNote(3, NOTE_PLAIN)) == 2093 && songNoteHz(songNote(10, NOTE_PLAIN)) == 1047); // C7, C6
    assert(songNoteHz(songNote(3, NOTE_SHARP)) == 2217 && songNoteHz(songNote(10, NOTE_FLAT)) == 988);
    assert(songNoteHz(songNote(4, NOTE_PLAIN)) == 1976); // B, "H" in Swedish
    assert(songNoteHz(songNote(0, NOTE_SHARP)) == 2960 && songNoteHz(songNote(14, NOTE_FLAT)) == 659); // the ends
    assert(songNoteHz(songNote(8, NOTE_FLAT)) == songNoteHz(songNote(9, NOTE_SHARP)));
    assert(songNote(8, NOTE_FLAT) != songNote(9, NOTE_SHARP));
    for (int row = 0; row < SONG_ROWS; row++)
        for (NoteSign sign : {NOTE_PLAIN, NOTE_SHARP, NOTE_FLAT})
        {
            uint16_t hz = songNoteHz(songNote(row, sign));
            assert(hz >= BUZZER_MIN_HZ && hz <= BUZZER_MAX_HZ);
        }

    // Playing: rests count, but not those after the last note.
    songTap(s, 1, 10, NOTE_PLAIN), songTap(s, 4, 3, NOTE_PLAIN);
    Step steps[2 * SONG_STEPS];
    for (int speed = 0; speed < SONG_SPEEDS; speed++)
    {
        s.speed = speed;
        assert(songPlayable(s, steps, 2 * SONG_STEPS) == 10);
        int ms = 0;
        for (int i = 0; i < 10; i++)
            ms += steps[i].ms;
        assert(ms == 5 * songStepMs(s) && songStepMs(s) == (speed == 0 ? 400 : speed == 1 ? 280 : 200));
    }
    assert(steps[0].hz == 0 && steps[2].hz == 1047 && steps[3].hz == 0 && steps[8].hz == 2093);
    for (int i = 0; i < SONG_STEPS; i++)
        s.steps[i] = songNote(3 + i % 8, NOTE_PLAIN);
    assert(songPlayable(s, steps, 2 * SONG_STEPS) == 2 * 32); // four bars: the rest is hidden
    s.length = 2;
    assert(songPlayable(s, steps, 2 * SONG_STEPS) == 2 * SONG_STEPS);
    assert(songPlayable(s, steps, 2 * SONG_STEPS, true) == 2 * SONG_STEPS);

    // Over and over: to the end of the part, so that it starts again on the beat.
    memset(s.steps, 0, sizeof(s.steps));
    assert(songLoopLength(s) == 0 && songPlayable(s, steps, 2 * SONG_STEPS, true) == 0);
    for (int last : {0, 5, 6, 7, 8, 15, 16, 31, 95, 96, 127})
    {
        s.waltz = last % 2 && last < 96;
        memset(s.steps, 0, sizeof(s.steps));
        s.steps[last] = songNote(5, NOTE_PLAIN);
        int bar = s.waltz ? 6 : 8, length = (last / bar + 1) * bar;
        assert(songLoopLength(s) == length && songPlayable(s, steps, 2 * SONG_STEPS, true) == 2 * length);
        assert(steps[2 * last].hz == songNoteHz(s.steps[last]) && steps[2 * length - 1].hz == 0);
    }

    // Swing: two steps take as long as before, the first of them longer. Every other step is on the beat.
    s.waltz = false, s.length = 1;
    for (int i = 0; i < 16; i++)
        s.steps[i] = songNote(5, NOTE_PLAIN);
    for (int speed = 0; speed < SONG_SPEEDS; speed++)
        for (int swing = 0; swing < SONG_SWINGS; swing++)
        {
            s.speed = speed, s.swing = swing;
            int n = songPlayable(s, steps, 2 * SONG_STEPS), ms = songStepMs(s);
            uint32_t at = 0;
            for (int i = 0; i < n; i++)
            {
                if (i % 2 == 0)
                    assert(songStartMs(s, i / 2) == at);
                if (i % 4 == 0)
                    assert(at == (uint32_t)(i / 2 * ms));
                at += steps[i].ms;
            }
            assert(n == 32 && at == (uint32_t)(16 * ms));
            uint32_t first = songStartMs(s, 1) * 100 / (2 * ms);
            assert(swing == 0 ? first == 50 : swing == 1 ? first >= 57 && first <= 58 : first >= 66 && first <= 67);
        }

    // A setting hides notes and never takes them away.
    s = Song{};
    s.number = 1, s.speed = 1, s.length = 2, s.octaves = true;
    s.steps[0] = songNote(0, NOTE_PLAIN), s.steps[1] = songNote(3, NOTE_PLAIN), s.steps[2] = songNote(10, NOTE_PLAIN);
    s.steps[3] = songNote(11, NOTE_PLAIN), s.steps[26] = songNote(5, NOTE_PLAIN), s.steps[127] = songNote(5, NOTE_FLAT);
    const Song all = s;
    assert(songNotes(s) == 6 && songLength(s) == 128);
    s.octaves = false;
    assert(songNotes(s) == 4 && !songHeard(s, 0) && songHeard(s, 1) && songHeard(s, 2) && !songHeard(s, 3));
    songPlayable(s, steps, 2 * SONG_STEPS);
    assert(steps[0].hz == 0 && steps[2].hz == 2093 && steps[6].hz == 0);
    s.waltz = true; // 96 steps
    assert(songRoom(s) == 96 && songNotes(s) == 3 && songLength(s) == 27);
    s.length = 0; // 24
    assert(songRoom(s) == 24 && songNotes(s) == 2 && !songEmpty(s));
    s.waltz = false, s.octaves = true, s.length = 2;
    assert(!memcmp(&s, &all, sizeof(Song)));
    s.steps[1] = s.steps[2] = s.steps[26] = s.steps[127] = 0, s.octaves = false;
    assert(songNotes(s) == 0 && !songEmpty(s) && songLength(s) == 0 && songLoopLength(s) == 0);

    // Up to eight. A number stays with its song when others go, and is free again when it has gone.
    for (int i = 1; i < SONGS_MAX; i++)
        assert(songAdd() == i && songs[i].number == i + 1);
    assert(songAdd() == -1);
    songRemove(2); // number 3
    assert(songCount == 7 && songFind(3) < 0 && songFind(8) == 6 && songs[2].number == 4);
    assert(songAdd() == 7 && songs[7].number == 3);

    // Saved and read back, without the empty ones.
    strcpy(songs[7].name, "Kaninhopp");
    songs[7].speed = 2, songs[7].length = 2, songs[7].swing = 1, songs[7].octaves = true;
    songs[0].waltz = true;
    songTap(songs[7], 127, 8, NOTE_FLAT);
    uint8_t saved[SONGS_BYTES];
    int size = songsPack(saved);
    assert(size == 2 + (4 + 4) + (4 + 9 + 128) && size <= SONGS_BYTES);
    Song first = songs[0], last = songs[7];
    songCount = 0;
    assert(songsUnpack(saved, size) && songCount == 2);
    assert(!memcmp(&songs[0], &first, sizeof(Song)) && !memcmp(&songs[1], &last, sizeof(Song)));
    assert(songFind(3) == 1 && noteSign(songs[1].steps[127]) == NOTE_FLAT);

    // Nothing saved, cut short, or damaged.
    assert(!songsUnpack(saved, 0) && songCount == 0);
    for (int cut = 0; cut < size; cut++)
        assert(!songsUnpack(saved, cut) && songCount == 0);
    saved[2 + 4] = 16; // a row that doesn't exist
    assert(songsUnpack(saved, size) && songCount == 1 && songs[0].number == 3);
    saved[0] = 77;
    assert(!songsUnpack(saved, size) && songCount == 0);

    // The most there can be.
    songCount = 0;
    for (int i = 0; i < SONGS_MAX; i++)
    {
        Song &each = songs[songAdd()];
        memset(each.name, 'x', SONG_NAME_SIZE - 1);
        each.length = each.swing = 2, each.octaves = true;
        memset(each.steps, songNote(14, NOTE_FLAT), SONG_STEPS);
    }
    size = songsPack(saved);
    assert(size <= SONGS_BYTES && songsUnpack(saved, size) && songCount == SONGS_MAX && songNotes(songs[7]) == 128);

    // Songs saved before there were settings (version 1: 32 steps, row 0 = C7) sound as they did.
    uint8_t old[2 + 2 * (2 + SONG_NAME_SIZE + 32)] = {1, 2, 1, 2};
    strcpy((char *)old + 4, "Första");
    uint8_t *notes = old + 4 + SONG_NAME_SIZE;
    notes[0] = 1 + 0, notes[1] = 1 + 7, notes[4] = 1 + 5 + (2 << 4), notes[31] = 1 + 1 + (1 << 4);
    uint8_t *second = notes + 32;
    second[0] = 5, second[1] = 0, second[2 + SONG_NAME_SIZE + 3] = 1 + 2;
    assert(songsUnpack(old, sizeof(old)) && songCount == 2);
    const Song &was = songs[0];
    assert(was.number == 1 && was.speed == 2 && !strcmp(was.name, "Första") && songs[1].number == 5 && songs[1].speed == 0);
    assert(!was.length && !was.swing && !was.waltz && !was.octaves && songRoom(was) == 32 && songNotes(was) == 4);
    assert(songPlayable(was, steps, 2 * SONG_STEPS) == 64 && steps[0].hz == 2093 && steps[2].hz == 1047);
    assert(steps[8].hz == 1245 && steps[62].hz == 2093 && steps[0].ms == 170 && steps[1].ms == 30); // E flat; B sharp
    size = songsPack(saved);
    assert(saved[0] == 2 && songsUnpack(saved, size) && songCount == 2 && songNotes(songs[0]) == 4);
    assert(!songsUnpack(old, sizeof(old) - 1) && songCount == 0);
    notes[0] = 1 + 8; // version 1 had no such row
    assert(songsUnpack(old, sizeof(old)) && songCount == 1 && songs[0].number == 5);

    puts("song tests passed");
}

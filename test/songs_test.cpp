// Host tests for songs.cpp: her own songs.
//   c++ -std=c++17 -I. test/songs_test.cpp songs.cpp rtttl.cpp tunes.cpp -o build/songs_test && build/songs_test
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
    assert(songTap(s, 3, 5, NOTE_PLAIN) && songNotes(s) == 1 && songLength(s) == 4);
    assert(songTap(s, 3, 5, NOTE_FLAT) && songNotes(s) == 1); // another sign: changed
    assert(noteRow(s.steps[3]) == 5 && noteSign(s.steps[3]) == NOTE_FLAT);
    assert(songTap(s, 3, 6, NOTE_SHARP) && songNotes(s) == 1); // one note a step
    assert(!songTap(s, 3, 6, NOTE_SHARP) && !songNotes(s));

    // The notes, all within what the buzzer can play. E flat and D sharp sound the same, but aren't.
    assert(songNoteHz(0) == 0);
    assert(songNoteHz(songNote(0, NOTE_PLAIN)) == 2093 && songNoteHz(songNote(7, NOTE_PLAIN)) == 1047);
    assert(songNoteHz(songNote(0, NOTE_SHARP)) == 2217 && songNoteHz(songNote(7, NOTE_FLAT)) == 988);
    assert(songNoteHz(songNote(1, NOTE_PLAIN)) == 1976); // B, "H" in Swedish
    assert(songNoteHz(songNote(5, NOTE_FLAT)) == songNoteHz(songNote(6, NOTE_SHARP)));
    assert(songNote(5, NOTE_FLAT) != songNote(6, NOTE_SHARP));
    for (int row = 0; row < SONG_ROWS; row++)
        for (NoteSign sign : {NOTE_PLAIN, NOTE_SHARP, NOTE_FLAT})
        {
            uint16_t hz = songNoteHz(songNote(row, sign));
            assert(hz >= BUZZER_MIN_HZ && hz <= BUZZER_MAX_HZ);
        }

    // Playing: rests count, but not those after the last note.
    songTap(s, 1, 7, NOTE_PLAIN), songTap(s, 4, 0, NOTE_PLAIN);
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
        s.steps[i] = songNote(i % 8, NOTE_PLAIN);
    assert(songPlayable(s, steps, 2 * SONG_STEPS) == 2 * SONG_STEPS);
    assert(songPlayable(s, steps, 2 * SONG_STEPS, true) == 2 * SONG_STEPS);

    // Over and over: to the end of the part, so that it starts again on the beat.
    memset(s.steps, 0, sizeof(s.steps));
    assert(songLoopLength(s) == 0 && songPlayable(s, steps, 2 * SONG_STEPS, true) == 0);
    for (int last : {0, 6, 7, 8, 15, 16, 31})
    {
        memset(s.steps, 0, sizeof(s.steps));
        s.steps[last] = songNote(2, NOTE_PLAIN);
        int length = (last / SONG_PART + 1) * SONG_PART;
        assert(songLoopLength(s) == length && songPlayable(s, steps, 2 * SONG_STEPS, true) == 2 * length);
        assert(steps[2 * last].hz == songNoteHz(s.steps[last]) && steps[2 * length - 1].hz == 0);
    }

    // Up to eight. A number stays with its song when others go, and is free again when it has gone.
    for (int i = 1; i < SONGS_MAX; i++)
        assert(songAdd() == i && songs[i].number == i + 1);
    assert(songAdd() == -1);
    songRemove(2); // number 3
    assert(songCount == 7 && songFind(3) < 0 && songFind(8) == 6 && songs[2].number == 4);
    assert(songAdd() == 7 && songs[7].number == 3);

    // Saved and read back, without the empty ones.
    strcpy(songs[7].name, "Kaninhopp");
    songs[7].speed = 2;
    songTap(songs[7], 31, 5, NOTE_FLAT);
    uint8_t saved[SONGS_BYTES];
    int size = songsPack(saved);
    assert(size == 2 + 2 * (2 + SONG_NAME_SIZE + SONG_STEPS) && size <= SONGS_BYTES);
    Song first = songs[0], last = songs[7];
    songCount = 0;
    assert(songsUnpack(saved, size) && songCount == 2);
    assert(!memcmp(&songs[0], &first, sizeof(Song)) && !memcmp(&songs[1], &last, sizeof(Song)));
    assert(songFind(3) == 1 && noteSign(songs[1].steps[31]) == NOTE_FLAT);

    // Nothing saved, cut short, or damaged.
    assert(!songsUnpack(saved, 0) && songCount == 0);
    assert(!songsUnpack(saved, size - 1) && songCount == 0);
    saved[2 + 2 + SONG_NAME_SIZE] = 9; // a row that doesn't exist
    assert(songsUnpack(saved, size) && songCount == 1 && songs[0].number == 3);
    saved[0] = 77;
    assert(!songsUnpack(saved, size) && songCount == 0);

    puts("song tests passed");
}

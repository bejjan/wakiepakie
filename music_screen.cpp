// "Gör musik" (design Update 80): the list of her own songs (K1), the editor (K2), a song's page (K3),
// deleting it (K4) and how it's played (K6). The songs themselves are in songs.h, the drawing in music_pages.cpp.

#include "music_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "touch_catch.h"

#include <Preferences.h>

static int number = 0;   // of the song on K2 - K6
static uint8_t page = 0; // of the list

// The editor.
static bool editing = false;
static int part = 0;             // which bar
static int view = SONG_VIEW_MID; // the row at the top
static NoteSign sign = NOTE_PLAIN;
static bool playing = false;
static int beat = -1; // the marker: the first of the two steps that sound
// The marker is on its way for about this long before it shows on the panel.
static const unsigned long PANEL_MS = 200;
static int beatsShown = 0, beatsSkipped = 0;
static long latest = 0;
static int downStep = -1, downRow = -1; // the place in the grid that was tapped last

// Changes are saved once she pauses for a moment, and when she leaves the editor.
static bool unsaved = false;
static unsigned long changedAt = 0;
static const unsigned long SAVE_AFTER_MS = 2000;

static Song *current()
{
    int i = songFind(number);
    return i < 0 ? nullptr : &songs[i];
}

// ---- Saving and names ------------------------------------------------------------------------

static const char *const STORE = "wakiesongs"; // (factoryReset() clears it)

// "songs2" since the songs have settings; "songs" before that. The old one is left as it was, for a
// clock that goes back to older firmware.
static const char *const KEY = "songs2", *const OLD_KEY = "songs";
static uint8_t saved[SONGS_BYTES];

void songsLoad()
{
    Preferences p;
    if (!p.begin(STORE, true))
        return; // none yet
    for (const char *key : {KEY, OLD_KEY})
    {
        size_t size = p.isKey(key) ? p.getBytesLength(key) : 0;
        if (size && size <= sizeof(saved) && songsUnpack(saved, p.getBytes(key, saved, sizeof(saved))))
            break;
    }
    p.end();
}

static void songsSave()
{
    int size = songsPack(saved);
    unsaved = false;
    Preferences p;
    if (!p.begin(STORE, false) || p.putBytes(KEY, saved, size) != (size_t)size)
        Serial.println("The songs couldn't be saved");
    p.end();
}

static void changed()
{
    unsaved = true;
    changedAt = millis();
}

void songName(const Song &s, char *out, size_t size)
{
    if (s.name[0])
        snprintf(out, size, "%s", s.name);
    else
        snprintf(out, size, tr(S_MUSIC_SONG_NAME), s.number);
}

bool songNameFits(const char *name)
{
    return strlen(name) < SONG_NAME_SIZE && pxTextWidth(PX_LABEL, name) <= 91 && pxTextWidth(PX_TITLE, name) <= 117;
}

void songRenamed(const char *name)
{
    if (Song *s = current())
    {
        while (*name == ' ')
            name++;
        snprintf(s->name, sizeof(s->name), "%s", name);
        for (int n = strlen(s->name); n && s->name[n - 1] == ' ';)
            s->name[--n] = 0;
        songsSave();
    }
    goTo(SCR_SONG);
}

// The alarm's tune after a song has changed or gone: with too few notes to wake anyone, it's the
// first of the built-in ones again.
static void alarmTuneCheck()
{
    if (!tuneExists(tuneIndex))
        chooseTune(0);
    else if (tuneIndex == SONG_TUNE + number)
        chooseTune(tuneIndex); // its notes, as they are now
}

// ---- Pages -----------------------------------------------------------------------------------

void drawSongsPage(bool full)
{
    if (!pxBeginPlain())
        return;
    int pages = max(1, (songCount + SONG_ROWS_SHOWN - 1) / SONG_ROWS_SHOWN);
    if (page >= pages)
        page = 0;
    char text[8];
    snprintf(text, sizeof(text), "%d/%d", page + 1, pages);
    SongRow rows[SONG_ROWS_SHOWN];
    int n = 0;
    for (int i = page * SONG_ROWS_SHOWN; i < songCount && n < SONG_ROWS_SHOWN; i++, n++)
    {
        rows[n].song = &songs[i];
        songName(songs[i], rows[n].name, sizeof(rows[n].name));
        rows[n].wakes = tuneIndex == SONG_TUNE + songs[i].number;
    }
    pageSongs(rows, n, pages > 1 ? text : nullptr, songCount < SONGS_MAX);
    pxShow(full);
}

void drawSongEditor(bool full)
{
    const Song *s = current();
    if (!s || !pxBeginPlain())
        return;
    pxCounting(); // no refresh that flashes in the middle of a melody; it comes when she leaves
    if (playing)
        pxMoreSoon(); // the marker's next move
    bool down = pxPressed == T_SONG_GRID;
    pageEditor({s, part, view, sign, beat, down ? downStep : -1, down ? downRow : -1});
    pxShow(full);
}

void drawSongPage(bool full)
{
    const Song *s = current();
    if (!s || !pxBeginPlain())
        return;
    char name[SONG_NAME_SIZE];
    songName(*s, name, sizeof(name));
    pageSong(name, *s, tuneIndex == SONG_TUNE + number);
    pxShow(full);
}

void drawSongSettings(bool full)
{
    const Song *s = current();
    if (!s || !pxBeginPlain())
        return;
    pageSongSettings(*s, playing);
    pxShow(full);
}

void drawDeleteSongPage(bool full)
{
    const Song *s = current();
    if (!s || !pxBeginPlain())
        return;
    char name[SONG_NAME_SIZE];
    songName(*s, name, sizeof(name));
    pageDeleteSong(name);
    pxShow(full);
}

// ---- The editor ------------------------------------------------------------------------------

static void openEditor()
{
    editing = true;
    playing = false;
    beat = -1;
    part = 0;
    view = SONG_VIEW_MID;
    sign = NOTE_PLAIN;
    goTo(SCR_SONG_EDIT);
}

// Left, by a button or because something else came up. A song without notes isn't kept (one
// whose notes are all hidden by its settings is).
static void editorLeft()
{
    editing = false;
    if (playing && audioPosition(tuneSteps, nullptr, nullptr))
        audioStop();
    playing = false;
    beat = -1;
    const Song *s = current();
    if (s && songEmpty(*s))
        songRemove(songFind(number));
    songsSave();
    alarmTuneCheck();
}

// Over and over, until she stops it.
static void startPlaying(const Song &s)
{
    playing = playSong(s, true);
    beat = playing ? 0 : -1;
    beatsShown = playing;
    beatsSkipped = 0;
    latest = 0;
    if (!playing)
        audioPlay(MISS_SOUND, 1, false); // nothing to play yet
}

static void stopPlaying()
{
    if (playing)
        Serial.printf("Song: %d beats shown, %d skipped, the marker at most %ld ms late\n", beatsShown, beatsSkipped, latest);
    if (playing && audioPosition(tuneSteps, nullptr, nullptr))
        audioStop();
    playing = false;
    beat = -1;
}

// How far this round of the melody has come, in ms by its own count; -1: something else sounds.
static long playedMs(const Song &s)
{
    int step;
    unsigned long into;
    if (!audioPosition(tuneSteps, &step, &into))
        return -1;
    return songStartMs(s, step / 2) + (step % 2 ? tuneSteps[step - 1].ms : 0) + into;
}

// The marker follows the sound, never the other way round: if the panel is slow, it skips a beat.
static void playingTick()
{
    const Song *s = current();
    long at = s ? playedMs(*s) : -1;
    if (at < 0)
    {
        stopPlaying();
        drawScreen(false);
        return;
    }
    if (screen == SCR_SONG_SETTINGS)
        return; // no marker there
    // It moves every second step: those are as far apart with swing as without.
    const int length = songLoopLength(*s);
    const long round = songStartMs(*s, length);
    int now = (at + PANEL_MS) % round / (2 * songStepMs(*s)) * 2;
    if (now == beat)
        return;
    beatsSkipped += (now - beat + length) % length / 2 - 1;
    beatsShown++;
    beat = now;
    part = now / songBar(*s);
    TouchCatch keep; // taps while the panel is busy
    drawScreen(false);
    if ((at = playedMs(*s)) >= 0)
    {
        long late = (at - (long)songStartMs(*s, now) + round) % round;
        if (late < round / 2) // (otherwise it's early)
            latest = max(latest, late);
    }
}

bool editorTakes(uint8_t id)
{
    return screen == SCR_SONG_EDIT && (id == T_SONG_GRID || id == T_SONG_UP || id == T_SONG_DOWN ||
                                       (id >= T_SIGN_0 && id <= T_SIGN_2));
}

static void editorTarget(uint8_t id)
{
    Song *s = current();
    if (!s)
        return;
    if (id == T_BACK || id == T_SONG_DONE)
    {
        editorLeft();
        goTo(current() ? SCR_SONG : SCR_MUSIC);
        return;
    }
    bool wasPlaying = playing;
    stopPlaying(); // (the tap's click ended the melody already)
    if (id >= T_SIGN_0 && id <= T_SIGN_2)
        sign = (NoteSign)(id - T_SIGN_0);
    else if (id == T_SONG_GRID)
    {
        int step, row;
        editorCell(*s, tapX / 3, tapY / 3, &step, &row);
        downStep = step, downRow = row;
        step += part * songBar(*s);
        if (songTap(*s, step, view + row, sign))
        {
            static Step sound[1];
            sound[0] = {songNoteHz(s->steps[step]), 220};
            audioPlay(sound, 1, false);
        }
        else
            audioPlay(CLICK_SOUND, 1, false);
        changed();
    }
    else if (id == T_SONG_PLAY)
    {
        if (!wasPlaying)
            startPlaying(*s);
        if (playing)
            part = 0;
    }
    else if (id >= T_SONG_PART_0 && id <= T_SONG_PART_3)
        part = part / 4 * 4 + id - T_SONG_PART_0;
    else if (id == T_SONG_BEFORE)
        part = max(part / 4 * 4 - 4, 0);
    else if (id == T_SONG_AFTER)
        part = min(part / 4 * 4 + 4, songBars(*s) - 4);
    else if (id == T_SONG_UP)
        view = view == SONG_VIEW_LOW ? SONG_VIEW_MID : SONG_VIEW_HIGH;
    else if (id == T_SONG_DOWN)
        view = view == SONG_VIEW_HIGH ? SONG_VIEW_MID : SONG_VIEW_LOW;
    else if (id == T_SONG_SETTINGS)
    {
        goTo(SCR_SONG_SETTINGS);
        return;
    }
    drawScreen(false);
}

// ---- K6: how it's played ---------------------------------------------------------------------

static void songSettingsTarget(Song &s, uint8_t id)
{
    bool wasPlaying = playing;
    stopPlaying(); // (the tap's click ended the melody already)
    if (id == T_BACK)
    {
        goTo(SCR_SONG_EDIT);
        return;
    }
    if (id >= T_SONG_CHOICE_0 && id <= T_SONG_CHOICE_14)
    {
        const int choice = (id - T_SONG_CHOICE_0) % 3;
        const Song before = s;
        switch ((id - T_SONG_CHOICE_0) / 3)
        {
        case 0: s.speed = choice; break;
        case 1: s.length = choice; break;
        case 2: s.swing = choice; break;
        case 3: s.waltz = choice; break;
        case 4: s.octaves = choice; break;
        }
        if (memcmp(&before, &s, sizeof(s)))
            changed();
        part = min(part, songBars(s) - 1);
        if (!s.octaves)
            view = SONG_VIEW_MID;
    }
    // A choice while it plays: from the beginning, so that she hears the difference.
    if (id == T_SONG_PLAY ? !wasPlaying : wasPlaying)
        startPlaying(s);
    drawScreen(false);
}

// ---- Taps and time -----------------------------------------------------------------------------

void musicTarget(uint8_t id)
{
    switch (screen)
    {
    case SCR_MUSIC:
        if (id == T_BACK)
            goTo(SCR_SETTINGS);
        else if (id == T_SONG_PAGE)
        {
            page++;
            drawScreen(false);
        }
        else if (id == T_SONG_NEW)
        {
            int i = songAdd();
            if (i < 0)
                break;
            number = songs[i].number;
            page = i / SONG_ROWS_SHOWN; // where it is when she comes back
            openEditor();
        }
        else if (id >= T_SONG_0 && id <= T_SONG_3 && page * SONG_ROWS_SHOWN + id - T_SONG_0 < songCount)
        {
            number = songs[page * SONG_ROWS_SHOWN + id - T_SONG_0].number;
            goTo(SCR_SONG);
        }
        break;

    case SCR_SONG_EDIT:
        editorTarget(id);
        break;

    case SCR_SONG_SETTINGS:
        if (Song *s = current())
            songSettingsTarget(*s, id);
        break;

    case SCR_SONG:
    {
        const Song *s = current();
        if (id == T_BACK || !s)
            goTo(SCR_MUSIC);
        else if (id == T_SONG_PLAY)
            playSong(*s);
        else if (id == T_SONG_EDIT)
            openEditor();
        else if (id == T_SONG_RENAME)
            openNameKeyboard(s->name);
        else if (id == T_SONG_DELETE)
            goTo(SCR_SONG_DELETE);
        else if (id == T_SONG_WAKE)
        {
            chooseTune(SONG_TUNE + number);
            drawScreen(false);
            playSong(*s);
        }
        break;
    }

    case SCR_SONG_NAME:
        if (id == T_BACK)
            goTo(SCR_SONG);
        else
            nameKeyboardTap(id);
        break;

    case SCR_SONG_DELETE:
        if (id == T_BACK || id == T_SONG_KEEP)
            goTo(SCR_SONG);
        else if (id == T_SONG_REMOVE)
        {
            songRemove(songFind(number));
            songsSave();
            alarmTuneCheck();
            goTo(SCR_MUSIC);
        }
        break;

    default:
        break;
    }
}

void musicTick()
{
    if (showActive()) // it plays the alarm's tune: leave that alone
        return;
    if (editing && screen != SCR_SONG_EDIT && screen != SCR_SONG_SETTINGS)
        editorLeft();
    if (playing)
        playingTick();
    else if (unsaved && millis() - changedAt > SAVE_AFTER_MS)
        songsSave();
}

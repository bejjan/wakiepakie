#include "cheer.h"

#include "app.h"
#include "pixel_panel.h"
#include "screens.h"

static const int LONGEST = 40;

struct Sound
{
    Step steps[LONGEST];
};
static const Sound SOUNDS[] = {
    {{{0, 15}, {1568, 60}, {2093, 120}}}, // (SOUND_RIGHT and SOUND_GALLOP are written below)
    {{{0, 15}, {880, 110}, {0, 25}, {698, 110}, {0, 25}, {640, 260}}},
    {{{0, 15}, {784, 60}, {0, 10}, {659, 130}}},
    {{{1175, 9}}},
    {{{880, 9}}},
    {{{0, 15}, {1047, 60}, {0, 50}, {1047, 170}}},
    {{{0, 1}}},
    {{{784, 9}, {0, 45}, {988, 9}}},
    {{{1319, 9}, {0, 45}, {1568, 9}}},
    {{{740, 10}, {0, 40}, {660, 14}}},
    {{{1109, 10}, {0, 40}, {932, 14}}},
    {{{1175, 18}, {0, 12}, {1760, 28}}},
    {{{1568, 9}}},
    {{{1175, 22}, {0, 14}, {740, 45}}},
    {{{660, 35}, {0, 35}, {660, 60}}},
    {{{880, 45}, {988, 45}, {1109, 45}, {1245, 45}, {1397, 45}, {1568, 45}, {1760, 45}, {1976, 45}, {2217, 90}}},
    {{{784, 130}, {0, 20}, {1047, 130}, {0, 20}, {1319, 130}, {0, 20}, {1175, 130}, {0, 20}, {1047, 320}}},
    {{{1047, 100}, {0, 20}, {1319, 100}, {0, 20}, {1568, 220}, {0, 20}, {1319, 100}, {0, 20}, {1568, 100}, {0, 20},
      {2093, 380}}},
    {{{1047, 90}, {0, 15}, {1175, 90}, {0, 15}, {1319, 90}, {0, 15}, {1568, 200}, {0, 20}, {1319, 90}, {0, 15},
      {1568, 90}, {0, 15}, {2093, 260}, {0, 30}, {1568, 90}, {0, 15}, {2093, 480}}},
    {{{784, 100}, {0, 15}, {1047, 100}, {0, 15}, {1319, 100}, {0, 15}, {1568, 330}, {0, 20}, {1319, 110}, {0, 10},
      {1568, 420}, {0, 30}, {1760, 110}, {0, 10}, {1760, 110}, {0, 10}, {1976, 110}, {0, 10}, {1976, 110}, {0, 10},
      {2093, 180}, {2637, 90}, {2093, 90}, {2637, 600}}},
    {{{0, 15}, {784, 110}, {0, 20}, {784, 110}, {0, 20}, {784, 110}, {0, 20}, {1047, 380}, {0, 30}, {784, 110}, {0, 20},
      {1047, 110}, {0, 20}, {1319, 420}, {0, 40}, {1047, 110}, {0, 15}, {1319, 110}, {0, 15}, {1568, 420}, {0, 40},
      {1397, 110}, {0, 10}, {1568, 110}, {0, 10}, {1760, 110}, {0, 10}, {1976, 110}, {0, 10}, {2093, 200}, {1568, 90},
      {2093, 90}, {2637, 90}, {2093, 800}}},
};
static_assert(sizeof(SOUNDS) / sizeof(*SOUNDS) == SOUND_FANFARE + 1, "one for each GameSound");

void gameSound(GameSound s, int n)
{
    static const uint16_t SCALE[] = {784, 880, 988, 1047, 1175, 1319, 1397, 1568, 1760, 2093};
    static Step own[2][6]; // one plays while the next is written
    static int at = 0;
    const Step *steps = SOUNDS[s].steps;
    int count = 0;
    if (s == SOUND_RIGHT || s == SOUND_GALLOP)
    {
        const uint16_t hz = SCALE[constrain(n, 1, 10) - 1], up = hz * 4 / 3;
        at = !at;
        const Step right[6] = {{0, 15}, {hz, 60}, {up, 120}}, gallop[6] = {{0, 15}, {hz, 45}, {0, 25}, {hz, 45}, {0, 25}, {up, 120}};
        memcpy(own[at], s == SOUND_RIGHT ? right : gallop, sizeof(right));
        steps = own[at];
        count = s == SOUND_RIGHT ? 3 : 6;
    }
    else
        while (count < LONGEST && steps[count].ms)
            count++;
    audioPlay(steps, count, false);
}

void readySound(int word)
{
    static const Step GO[] = {{0, 15}, {880, 45}, {1047, 45}, {1319, 45}, {1568, 150}, {0, 25}, {1319, 60}, {1568, 320}};
    const int STEPS = 24;
    static Step own[2][STEPS]; // one plays while the next is written
    static int at = 0;
    if (word > 1)
    {
        audioPlay(GO, sizeof(GO) / sizeof(*GO), false);
        return;
    }
    // It slides up a fourth while the word grows, and stays there. (Steps this short sound at every volume.)
    const float from = word ? 784 : 659;
    Step *s = own[at = !at];
    s[0] = {0, 15};
    for (int i = 1; i < STEPS; i++)
        s[i] = {(uint16_t)lrintf(from * powf(4 / 3.0f, (i - 1) / (float)(STEPS - 2))), (uint16_t)(i < STEPS - 1 ? 10 : 180)};
    audioPlay(s, STEPS, false);
}

// Kept below 1600 Hz: the buzzer is shrill above that, and this is heard over and over.
void blitzSound(int n, int times, bool quick, bool up)
{
    static const uint16_t CHORDS[8][3] = {{784, 1047, 1319}, {880, 1047, 1319}, {880, 1047, 1397}, {784, 988, 1175},
                                          {784, 1047, 1319}, {784, 988, 1319},  {880, 1175, 1397}, {988, 1175, 1568}};
    static const uint8_t BITS[4][4] = {{0, 1, 2, 1}, {2, 1, 0, 1}, {1, 2, 0, 2}, {0, 2, 1, 2}}; // four to a chord
    static Step own[2][LONGEST]; // one plays while the next is written
    static int at = 0;
    const int k = max(n, 1) - 1;
    const uint16_t *chord = CHORDS[k / 4 % 8];
    const uint8_t *bit = BITS[k % 4];
    Step *s = own[at = !at];
    int count = 0;
    s[count++] = {0, 15};
    if (quick) // a little run-up
        s[count++] = {(uint16_t)(chord[bit[0]] * 8 / 9), 22};
    const int notes = times >= 7 ? 4 : times >= 4 ? 3 : 2;
    for (int i = 0; i < notes; i++)
        s[count++] = {chord[bit[i]], (uint16_t)(i < notes - 1 ? 55 : 95)};
    if (up)
        for (int i = 0; i < 3; i++)
            s[count++] = {0, 12}, s[count++] = {chord[i], (uint16_t)(i < 2 ? 45 : 150)};
    audioPlay(s, count, false);
}

void gameSoundSoftly(GameSound s)
{
    if (!audioBusy())
        gameSound(s);
}

// ---- Confetti ------------------------------------------------------------------------------------

static const int FRAMES = 10, PIECES = 52, PIECES_BETWEEN = 200; // (most of those don't fit)
static const int LOWEST = 148;
static_assert(FRAMES * 30 - 135 > LOWEST, "all of them have fallen past it");
static const unsigned long FRAME_MS = 60; // between the updates, which take about 0.3 s
static int frame = -1; // -1: no party
static unsigned long frameAt = 0;
static ScreenId partyOn;
static bool begins = false; // its page hasn't been drawn yet

void cheer(GameSound s, bool party)
{
    gameSound(s);
    frame = party ? 0 : -1;
    begins = party;
}

// Room for a piece. More at its sides: right beside a number, one looks like a minus or a plus.
static bool empty(int x, int y)
{
    for (int j = y - 1; j < y + 10; j++)
        for (int i = x - 7; i < x + 16; i++)
            if (i < 0 || j < 0 || i >= PX_N || j >= PX_N || pxCanvas[j * PX_N + i] == pxInk())
                return false;
    return true;
}

void drawConfetti(bool between)
{
    if (begins)
        partyOn = screen, begins = false;
    if (frame < 0 || screen != partyOn)
    {
        frame = -1;
        return;
    }
    if (frame)
        pxCounting(); // no full refresh in the middle of it
    if (frame < FRAMES)
        pxMoreSoon();
    uint32_t dice = 20261225; // the same pieces in every picture
    auto roll = [&dice](int n) { return (int)((dice = dice * 1103515245 + 12345) >> 16) % n; };
    for (int i = 0; i < (between ? PIECES_BETWEEN : PIECES); i++)
    {
        const int kind = roll(5), sway = roll(4), fall = 30 + roll(9); // the last picture is empty again
        const int x = 10 + roll(172) + ((frame + sway) / 2 % 2 ? 3 : 0), y = roll(140) - 135 + frame * fall;
        if (y < 8 || y > LOWEST || (between && !empty(x, y)))
            continue;
        const bool turned = (frame + i) % 2;
        switch (kind)
        {
        case 0: pxRect(x, y, 6, 6, pxInk()); break;
        case 1: pxRect(x, y, turned ? 9 : 3, turned ? 3 : 9, pxInk()); break;
        case 2: pxBox(x, y, 9, 9, pxInk(), 2), pxBox(x + 2, y + 2, 5, 5, 7 - pxInk(), 1); break;
        case 3: pxRect(x + 3, y, 3, 9, pxInk()), pxRect(x, y + 3, 9, 3, pxInk()); break;
        default:
            for (int k = 0; k < 7; k++) // a streamer
                pxRect(x + (turned ? 6 - k : k), y + k, 3, 2, pxInk());
            break;
        }
    }
    frameAt = millis();
}

void cheerTick()
{
    if (frame < 0 || frame >= FRAMES || begins || screen != partyOn || pxPressed || millis() - frameAt < FRAME_MS)
        return;
    frame++;
    drawScreen(false);
}

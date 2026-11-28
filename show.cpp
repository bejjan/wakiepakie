// The wake-up show (Figma section 1, I1-I6): the illustrated parent peeks
// (I1), then shouts (I2), strobing to an inverted grimace (I3) on the beat.
// A tap asks for high fives (I4): three hits in the ring and she's up (I6).
// "5 till" snoozes (I5) for five minutes, at most twice.
//
// "Hur vild?" sets how far it escalates:
//   Lugn  - I1, then I2 only, slower, no inverted strobe
//   Busig - I2 with an I3 strobe every ~6 s
//   VILD! - I3 every ~4 s, and the shout cycles through all its lines
//
// It runs until she gets up: there's no timeout. Snoozing resets the streak.

#include "screens.h"

#include <Preferences.h>

enum Phase : uint8_t
{
    PH_OFF,
    PH_PSST,     // I1
    PH_SHOUT,    // I2 / I3
    PH_HIGHFIVE, // I4
    PH_SNOOZE,   // I5
    PH_DONE,     // I6
};

static Phase phase = PH_OFF;
static unsigned long startedAt, phaseAt, lastBeat, lastHit, lastLight;
static int beat, hits, snoozes, light;
static bool snoozed, inverted;
static uint8_t userVolume;
static int startHour;
static int snoozeShown; // minutes left, as last drawn

static const unsigned long PSST_MS = 20000;
static const unsigned long SNOOZE_MS = 5UL * 60 * 1000;
static const unsigned long HIGHFIVE_IDLE_MS = 20000;
static const unsigned long DONE_MS = 60000;
static const int MAX_SNOOZES = 2;
static const int HITS_NEEDED = 3;

static unsigned long beatMs()
{
    return wildLevel == WILD_CALM ? 1200 : 600;
}

// The I3 strobe: every Nth beat (0 = never). ~6 s for Busig, ~4 s for VILD!.
static int strobeEvery()
{
    return wildLevel == WILD_CALM ? 0 : wildLevel == WILD_SILLY ? 10 : 7;
}

// Quiet "psst" beeps for I1.
static const Step PSST_BEEPS[] = {{1760, 40}, {0, 160}, {1760, 40}, {0, 1260}};
// A little fanfare for I6.
static const Step FANFARE[] = {{1175, 120}, {0, 30}, {1480, 120}, {0, 30}, {1760, 120}, {0, 30}, {2349, 500}};

bool showActive()
{
    return phase != PH_OFF;
}

// ---- Streak ------------------------------------------------------------------

static Preferences &streakPrefs()
{
    static Preferences p;
    static bool open = false;
    if (!open)
        open = p.begin("wakiestreak", false);
    return p;
}

static uint32_t today()
{
    display.rtc.getRtcData();
    return display.rtc.getYear() * 10000UL + display.rtc.getMonth() * 100 + display.rtc.getDay();
}

static int streak()
{
    return streakPrefs().getUShort("n", 0);
}

static void finishStreak(bool good)
{
    Preferences &p = streakPrefs();
    if (!good)
    {
        p.putUShort("n", 0);
        return;
    }
    uint32_t day = today();
    if (p.getULong("day", 0) != day) // at most once a day
    {
        p.putUShort("n", p.getUShort("n", 0) + 1);
        p.putULong("day", day);
    }
}

// ---- Phases --------------------------------------------------------------------

static void enter(Phase p, bool full)
{
    phase = p;
    phaseAt = lastBeat = millis();
    beat = 0;
    inverted = false;
    drawScreen(full);
}

static void playAlarm()
{
    audioSetVolume(userVolume);
    audioPlay(alarmSteps, alarmStepCount, true);
}

void showStart()
{
    if (phase == PH_OFF)
        userVolume = audioGetVolume();
    display.rtc.getRtcData();
    startHour = display.rtc.getHour();
    startedAt = millis();
    hits = 0;
    if (phase == PH_OFF)
        snoozes = 0, snoozed = false;
    light = 0;
    lastLight = 0;
    if (sunriseLight)
    {
        display.frontlight.setState(true);
        display.frontlight.setBrightness(0);
    }
    audioSetVolume(VOLUME_MIN);
    audioPlay(PSST_BEEPS, sizeof(PSST_BEEPS) / sizeof(*PSST_BEEPS), true);
    Serial.println("Show: start");
    screen = SCR_SHOW;
    enter(PH_PSST, true);
}

void showStop()
{
    if (phase == PH_OFF)
        return;
    phase = PH_OFF;
    audioStop();
    audioSetVolume(userVolume);
    display.frontlight.setState(false);
    Serial.println("Show: stop");
}

static void enterShout()
{
    playAlarm();
    enter(PH_SHOUT, true);
}

static void enterHighfive()
{
    if (!audioBusy())
        playAlarm();
    hits = 0;
    lastHit = millis();
    enter(PH_HIGHFIVE, true);
}

static void enterSnooze()
{
    snoozes++;
    snoozed = true;
    audioStop();
    enter(PH_SNOOZE, true);
}

static void enterDone()
{
    finishStreak(!snoozed);
    audioSetVolume(userVolume);
    audioPlay(FANFARE, sizeof(FANFARE) / sizeof(*FANFARE), false);
    Serial.printf("Show: up! streak %d\n", streak());
    enter(PH_DONE, true);
}

static int snoozeMinutesLeft()
{
    unsigned long left = SNOOZE_MS - min(SNOOZE_MS, millis() - phaseAt);
    return (left + 59999) / 60000;
}

// ---- Tick and taps ---------------------------------------------------------------

void showTick()
{
    unsigned long now = millis();

    // Sunrise light: fades up over ~30 s while the show runs.
    if (sunriseLight && phase != PH_SNOOZE && light < 63 && now - lastLight > 500)
    {
        lastLight = now;
        display.frontlight.setBrightness(++light);
    }

    switch (phase)
    {
    case PH_PSST:
        if (now - phaseAt > PSST_MS)
            enterShout();
        else if (now - lastBeat > beatMs())
        {
            lastBeat = now;
            beat++;
            drawScreen(false); // the head bobs on the beat
        }
        break;

    case PH_SHOUT:
        if (now - lastBeat > beatMs())
        {
            lastBeat = now;
            beat++;
            int every = strobeEvery();
            bool strobe = every && beat % every == 0;
            if (strobe)
            {
                inverted = true;
                drawScreen(true); // the strobe "hit" is the full refresh
            }
            else if (inverted || (wildLevel == WILD_WILD && beat % 2 == 0))
            {
                inverted = false;
                drawScreen(false); // back to I2 (VILD!: next shout line)
            }
        }
        break;

    case PH_HIGHFIVE:
        if (now - lastHit > HIGHFIVE_IDLE_MS)
            enterShout(); // stopped trying: back to shouting
        break;

    case PH_SNOOZE:
        if (now - phaseAt > SNOOZE_MS)
            showStart(); // snooze over: the show starts again
        else if (snoozeMinutesLeft() != snoozeShown)
            drawScreen(false); // the countdown, once a minute
        break;

    case PH_DONE:
        if (now - phaseAt > DONE_MS)
        {
            showStop();
            goTo(homeScreen(), true);
        }
        break;

    default:
        break;
    }
}

void showTarget(uint8_t id)
{
    switch (phase)
    {
    case PH_PSST:
    case PH_SHOUT:
        enterHighfive();
        break;
    case PH_HIGHFIVE:
        if (id == T_SHOW_RING)
        {
            lastHit = millis();
            if (++hits >= HITS_NEEDED)
                enterDone();
            else
                drawScreen(false);
        }
        else if (id == T_SHOW_SNOOZE)
            enterSnooze();
        break;
    case PH_SNOOZE:
        enterHighfive();
        break;
    case PH_DONE:
        showStop();
        goTo(homeScreen(), true);
        break;
    default:
        break;
    }
}

// ---- Drawing -----------------------------------------------------------------------

// A white box in the top-left corner with one or more lines of 18 pt text.
static void cornerBox(const char *text)
{
    display.setFont(&FreeSans18pt8b);
    int16_t w = 0, lines = 1;
    char line[64];
    const char *p = text;
    while (true)
    {
        const char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : strlen(p);
        n = min(n, sizeof(line) - 1);
        memcpy(line, p, n);
        line[n] = 0;
        w = max(w, (int16_t)textWidth(line));
        if (!nl)
            break;
        lines++;
        p = nl + 1;
    }
    drawSpeechBox(20, 20, w + 24, lines * 34 + 16, 3);
    textLines(text, 32, 52, 34, false);
}

static void showBurst(const char *text, int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t fill, uint16_t ink)
{
    drawBurst(cx, cy, rx, ry, fill, ink);
    display.setTextColor(ink);
    display.setFont(&FreeSansBold24pt8b);
    if (textWidth(text) > rx * 2 - 150) // the burst narrows towards its ends
        display.setFont(&FreeSans18pt8b);
    printCentered(text, cx, cy + 13, rx * 2 - 40);
    display.setTextColor(BLACK);
}

void drawShow(bool full)
{
    char buf[64];
    switch (phase)
    {
    case PH_PSST:
    {
        int bob = (beat % 2) ? (wildLevel == WILD_WILD ? 10 : 6) : 0;
        drawArt2x(ART_FACE_PSST, 0, bob, BLACK);
        snprintf(buf, sizeof(buf), tr(S_SHOW_PSST), hourWord(startHour));
        cornerBox(buf);
        addTarget(T_ANYWHERE, 0, 0, 600, 600);
        break;
    }
    case PH_SHOUT:
        if (inverted)
        {
            display.fillScreen(BLACK);
            drawArt2x(ART_FACE_GRIMACE, 0, 0, WHITE);
            showBurst(tr(S_SHOW_WAKE), 300, 548, 280, 44, BLACK, WHITE);
        }
        else
        {
            static const Str lines[] = {S_SHOW_SHOUT, S_SHOW_SHOUT_ALT, S_SHOW_UP, S_SHOW_BOING};
            Str line = wildLevel == WILD_WILD ? lines[(beat / 2) % 4] : S_SHOW_SHOUT;
            drawArt2x(ART_FACE_SHOUT, 0, 0, BLACK);
            showBurst(tr(line), 300, 548, 280, 44, WHITE, BLACK);
        }
        addTarget(T_ANYWHERE, 0, 0, 600, 600);
        break;

    case PH_HIGHFIVE:
    {
        drawArt2x(ART_FACE_HIGHFIVE, 0, 0, BLACK);
        showBurst(tr(S_SHOW_HIGHFIVE), 168, 64, 150, 46, WHITE, BLACK);
        // Hit counter.
        drawSpeechBox(20, 112, 140, 48, 3);
        for (int i = 0; i < HITS_NEEDED; i++)
        {
            int16_t x = 50 + i * 40;
            display.fillCircle(x, 136, 12, BLACK);
            if (i >= hits)
                display.fillCircle(x, 136, 9, WHITE);
        }
        // The target ring around the hand.
        drawDashedCircle(492, 400, 104, 6, BLACK);
        addTarget(T_SHOW_RING, 388, 296, 208, 208);
        if (snoozes < MAX_SNOOZES)
        {
            display.fillRoundRect(24, 500, 190, 84, 16, BLACK);
            display.fillRoundRect(28, 504, 182, 76, 13, WHITE);
            iconZzz(48, 540, 26, BLACK);
            display.setFont(&FreeSans18pt8b);
            printLeft(tr(S_SHOW_SNOOZE_BUTTON), 104, 555);
            addTarget(T_SHOW_SNOOZE, 24, 500, 190, 84);
        }
        break;
    }
    case PH_SNOOZE:
    {
        drawArt2x(ART_FACE_ASLEEP, 0, 0, BLACK);
        cornerBox(tr(S_SHOW_SNOOZING));
        iconZzz(466, 190, 44, BLACK);
        int mins = snoozeShown = snoozeMinutesLeft();
        display.fillRoundRect(390, 506, 186, 76, 20, BLACK);
        iconBell(432, 544, 36, WHITE);
        snprintf(buf, sizeof(buf), "%d:00", mins);
        display.setFont(&FreeSansBold24pt8b);
        display.setTextColor(WHITE);
        printLeft(buf, 470, 561);
        display.setTextColor(BLACK);
        addTarget(T_ANYWHERE, 0, 0, 600, 600);
        break;
    }
    case PH_DONE:
    {
        drawArt2x(ART_FACE_THUMBSUP, 0, 0, BLACK);
        showBurst(tr(S_SHOW_DONE), 300, 548, 280, 44, WHITE, BLACK);
        display.rtc.getRtcData();
        int n = streak();
        if (n == 1)
            snprintf(buf, sizeof(buf), "%02d:%02d\n%s", display.rtc.getHour(), display.rtc.getMinute(),
                     tr(S_SHOW_STREAK_ONE));
        else if (n > 1)
        {
            char s[40];
            snprintf(s, sizeof(s), tr(S_SHOW_STREAK), n);
            snprintf(buf, sizeof(buf), "%02d:%02d\n%s", display.rtc.getHour(), display.rtc.getMinute(), s);
        }
        else
            snprintf(buf, sizeof(buf), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
        cornerBox(buf);
        addTarget(T_ANYWHERE, 0, 0, 600, 600);
        break;
    }
    default:
        break;
    }
    show(full);
}

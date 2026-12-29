// The wake-up show (Figma section 1, I1-I6): the illustrated parent peeks
// (I1), then shouts (I2), strobing to an inverted grimace (I3) on the beat.
// A tap asks for high fives (I4): three hits on the bobbing hand and she's up
// (I6). "Snooza" snoozes (I5) for five minutes, at most twice. Shaking the
// clock while it's calling her (I1-I4) turns it off, just as three high fives
// do, if "Skaka klockan" is on.
//
// "Hur vild?" sets how far it escalates:
//   Lugn  - I1, then I2 only, slower, no inverted strobe
//   Busig - I2 with an I3 strobe every ~6 s
//   VILD! - I3 every ~4 s, and the shout cycles through all its lines
//
// It runs until she gets up, but not to an empty house: after a quarter of an
// hour without a tap or a shake it stops by itself. Afterwards the clock shows
// the morning, even if it's still night by the clock (wokeUp()).
//
// This file is what happens; the drawings are in show_pages.cpp.

#include "characters.h"
#include "pixel_panel.h"
#include "games.h"
#include "light.h"
#include "screens.h"
#include "ask.h"
#include "shake.h"
#include "show_pages.h"
#include "touch_catch.h"

#include <mutex>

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
static unsigned long heardAt; // the latest sign of anybody: a tap, a shake, or the start
static unsigned long phaseAt, lastBeat, lastHit, lastLight, hitFlashUntil;
static int beat, hits, snoozes, light;
static bool inverted;
static uint8_t userVolume;
static int startHour;
static int snoozeShown; // seconds left, as last drawn

static const unsigned long ALONE_MS = 15UL * 60 * 1000;
static const unsigned long PSST_MS = 20000;
static const unsigned long SNOOZE_MS = 5UL * 60 * 1000;
static const unsigned long HIGHFIVE_IDLE_MS = 20000;
static const unsigned long DONE_MS = 5000;    // on the screen, then back to the clock by itself
// After a hit the star stays behind the hand this long, and the hand only starts
// bobbing again this long after the last hit: while she's hitting it, it holds still.
static const unsigned long HIT_FLASH_MS = 1200, BOB_AFTER_MS = 2500;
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
// A hit: a quick two-note slap, higher each time.
static const Step HIT_1[] = {{1568, 40}, {0, 15}, {2093, 70}};
static const Step HIT_2[] = {{1760, 40}, {0, 15}, {2349, 70}};
// A little fanfare for I6.
static const Step FANFARE[] = {{1175, 120}, {0, 30}, {1480, 120}, {0, 30}, {1760, 120}, {0, 30}, {2349, 500}};

bool showActive()
{
    return phase != PH_OFF;
}

uint8_t showVolume()
{
    return userVolume;
}

// ---- Shaking it ----------------------------------------------------------------
//
// It counts and sounds like the ball in "Fråga pappa" (ask.h): twelve swings, and if she stops halfway
// it goes back down and the alarm goes on. The swings come from the sensor's own task, with their
// sounds, so that they don't wait for the screen.

static std::mutex shakeLock;
static AskBall shaking = {};
static bool rattled = false;                    // the alarm's tune has given way
static int shownStep = 0, shownSide = 0;        // on the screen
static unsigned long turnedAt = 0;
static const unsigned long TURN_MS = 250;       // between two pictures, at least
static const unsigned long IN_BITS_MS = 600;    // the last one stays for this long

static void swung(int side, float speed)
{
    static Step slides[2][ASK_SLIDE]; // (one plays while the next is written)
    static int at = 0;
    std::lock_guard<std::mutex> hold(shakeLock);
    if (!askSwing(shaking, millis(), side) || !shaking.begun) // (the first: it may only have been moved)
        return;
    Serial.printf("Show: swing %d of %d\n", shaking.swings, ASK_STEPS * ASK_SWINGS);
    rattled = true;
    at = !at;
    audioSetVolume(userVolume);
    audioPlay(slides[at], askSlide(slides[at], shaking.swings, side, speed), false);
}

static void listen(bool on)
{
    swingsWatch(on ? swung : nullptr); // (when that returns, none is on its way)
    if (on)
        return;
    shaking = {};
    rattled = false;
    shownStep = 0;
}

// ---- Phases --------------------------------------------------------------------

static void enter(Phase p, bool full)
{
    phase = p;
    phaseAt = lastBeat = millis();
    beat = 0;
    inverted = false;
    drawScreen(full);
    dropCaughtTaps(); // they were meant for the picture before
}

static void playAlarm()
{
    audioSetVolume(userVolume);
    audioPlay(alarmSteps, alarmStepCount, true);
}

static void playPsst() // quietly (or not at all when the sound is off)
{
    audioSetVolume(min(userVolume, VOLUME_LOW));
    audioPlay(PSST_BEEPS, sizeof(PSST_BEEPS) / sizeof(*PSST_BEEPS), true);
}

void showStart()
{
    if (phase == PH_OFF)
        userVolume = audioGetVolume();
    if (gameScreen(screen))
        gameLeft(); // it's still there afterwards
    screen = SCR_SHOW;
    thereminTick(); // if it was playing: it turns off the light and the sound as it ends
    wifiRelease();  // if a Wi-Fi page was open
    display.rtc.getRtcData();
    startHour = display.rtc.getHour();
    hits = 0;
    if (phase == PH_OFF)
        snoozes = 0;
    heardAt = millis(); // (after a snooze, too)
    light = 0;
    lastLight = 0;
    if (sunriseLight)
        frontlightOn(0);
    playPsst();
    Serial.println("Show: start");
    enter(PH_PSST, true);
}

void showStop()
{
    if (phase == PH_OFF)
        return;
    phase = PH_OFF;
    audioStop();
    audioSetVolume(userVolume);
    frontlightOn(0);
    listen(false);
    wokeUp(); // she's up: the clock shows the morning, not the night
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
    hitFlashUntil = 0;
    enter(PH_HIGHFIVE, true);
}

static void enterSnooze()
{
    listen(false);
    snoozes++;
    audioStop();
    enter(PH_SNOOZE, true);
}

static void enterDone()
{
    listen(false);
    audioSetVolume(userVolume);
    audioPlay(FANFARE, sizeof(FANFARE) / sizeof(*FANFARE), false);
    Serial.println("Show: up!");
    enter(PH_DONE, true);
    phaseAt = millis(); // from when it can be seen: the full refresh takes a second
}

static int snoozeSecondsLeft()
{
    unsigned long left = SNOOZE_MS - min(SNOOZE_MS, millis() - phaseAt);
    return (left + 999) / 1000;
}

// ---- Tick and taps ---------------------------------------------------------------

// True while she shakes it: nothing else happens then.
static bool shakeTick()
{
    const bool calling = phase == PH_PSST || phase == PH_SHOUT || phase == PH_HIGHFIVE;
    listen(calling && shakeStops);
    if (!calling || !shakeStops)
        return false;
    AskBall b;
    bool stopped;
    {
        std::lock_guard<std::mutex> hold(shakeLock);
        askCalm(shaking, millis());
        b = shaking;
        stopped = rattled && !askStep(b);
        rattled = rattled && !stopped;
    }
    const int step = askStep(b);
    if (b.swings == ASK_STEPS * ASK_SWINGS && shownStep == ASK_STEPS && millis() - turnedAt >= IN_BITS_MS)
    {
        Serial.println("Show: shaken");
        enterDone();
        return true;
    }
    if (stopped)
    {
        // Not all the way: it goes on where it was.
        phase == PH_PSST ? playPsst() : playAlarm();
        lastBeat = lastHit = millis();
    }
    if (step == shownStep && (!step || b.side == shownSide))
        return step;
    if (step)
        heardAt = millis();
    if (step && shownStep && millis() - turnedAt < TURN_MS)
        return true;
    shownStep = step, shownSide = b.side;
    turnedAt = millis();
    if (step)
        pxMoreSoon();
    drawScreen(false);
    return step;
}

void showTick()
{
    unsigned long now = millis();

    if (shakeTick())
        return;
    now = millis(); // (a picture takes a while)

    if (phase != PH_SNOOZE && phase != PH_DONE && now - heardAt > ALONE_MS)
    {
        Serial.println("Show: nobody here");
        showStop();
        goTo(homeScreen(), true);
        return;
    }

    // Sunrise light: fades up over ~30 s while the show runs.
    if (sunriseLight && phase != PH_SNOOZE && light < 63 && now - lastLight > 500)
    {
        lastLight = now;
        frontlightOn(++light);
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
        else if (hitFlashUntil && (long)(now - hitFlashUntil) >= 0)
        {
            hitFlashUntil = 0;
            drawScreen(false);
        }
        else if (!hitFlashUntil && now - lastHit > BOB_AFTER_MS && now - lastBeat > 2 * beatMs())
        {
            lastBeat = now;
            beat++; // waiting for her: the hand bobs, every other beat
            drawScreen(false);
        }
        break;

    case PH_SNOOZE:
        if (now - phaseAt > SNOOZE_MS)
            showStart(); // snooze over: the show starts again
        else if (snoozeSecondsLeft() != snoozeShown)
            drawScreen(false); // the countdown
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
    if (shownStep)
        return; // her hands are all over it
    heardAt = millis();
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
            {
                // A slap you can hear and see: the tune gives way to it, and a star
                // flashes behind the hand.
                audioSetVolume(userVolume);
                if (hits == 1)
                    audioPlay(HIT_1, sizeof(HIT_1) / sizeof(*HIT_1), false);
                else
                    audioPlay(HIT_2, sizeof(HIT_2) / sizeof(*HIT_2), false);
                hitFlashUntil = millis() + HIT_FLASH_MS;
                if (!hitFlashUntil)
                    hitFlashUntil = 1;
                drawScreen(false);
            }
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

void drawShow(bool full)
{
    snoozeShown = snoozeSecondsLeft();
    if (!pxBeginPlain())
    {
        addTarget(T_SHOW_RING, 0, 0, 600, 600); // no memory for pictures: it can still be stopped
        return;
    }
    if (shownStep)
    {
        static const Str SHAKEN[] = {S_SHOW_SHAKEN_1, S_SHOW_SHAKEN_2, S_SHOW_SHAKEN_3};
        pageShaken(character, tr(SHAKEN[(shownStep - 1) / 2]), shownStep, shownSide);
        pxShow(full);
        return;
    }
    char buf[64];
    switch (phase)
    {
    case PH_PSST:
        snprintf(buf, sizeof(buf), tr(S_SHOW_PSST), hourWord(startHour));
        pagePsst(character, buf, beat % 2 ? (wildLevel == WILD_WILD ? 3 : 2) : 0);
        break;

    case PH_SHOUT:
        if (inverted)
            pageShoutDark(character, tr(S_SHOW_WAKE));
        else
        {
            static const Str LINES[] = {S_SHOW_SHOUT, S_SHOW_SHOUT_ALT, S_SHOW_UP, S_SHOW_BOING};
            pageShout(character, tr(wildLevel == WILD_WILD ? LINES[(beat / 2) % 4] : S_SHOW_SHOUT));
        }
        break;

    case PH_HIGHFIVE:
    {
        static const Str ASK[] = {S_SHOW_HIGHFIVE, S_SHOW_TWO_MORE, S_SHOW_ONE_MORE};
        bool canSnooze = snoozes < MAX_SNOOZES;
        pageHighFive(character, {tr(ASK[min(hits, 2)]), hitFlashUntil != 0, beat % 2 != 0,
                                 canSnooze ? tr(S_SHOW_SNOOZE_BUTTON) : nullptr, tr(S_SHOW_SNOOZE_MORE)});
        break;
    }

    case PH_SNOOZE:
        pageSnooze(character, tr(S_SHOW_SNOOZING), snoozeShown);
        break;

    case PH_DONE:
        pageUp(character, tr(S_SHOW_DONE));
        break;

    default:
        break;
    }
    pxShow(full);
}

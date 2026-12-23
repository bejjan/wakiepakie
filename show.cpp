// The wake-up show (Figma section 1, I1-I6): the illustrated parent peeks
// (I1), then shouts (I2), strobing to an inverted grimace (I3) on the beat.
// A tap asks for high fives (I4): three hits on the bobbing hand and she's up
// (I6). "Snooza" snoozes (I5) for five minutes, at most twice - and so does
// shaking the clock, while it's calling her (I1-I4), if "Skaka = snooza" is on.
//
// "Hur vild?" sets how far it escalates:
//   Lugn  - I1, then I2 only, slower, no inverted strobe
//   Busig - I2 with an I3 strobe every ~6 s
//   VILD! - I3 every ~4 s, and the shout cycles through all its lines
//
// It runs until she gets up: there's no timeout. Afterwards the clock shows
// the morning, even if it's still night by the clock (wokeUp()).
//
// Everything here is drawn in final screen coordinates (LayoutOff): the
// speech bubbles and bursts are sized to their text.

#include "screens.h"
#include "shake.h"
#include "sprites.h"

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
static unsigned long startedAt, phaseAt, lastBeat, lastHit, lastLight, hitFlashUntil;
static int beat, hits, snoozes, light;
static bool inverted;
static uint8_t userVolume;
static int startHour;
static int snoozeShown; // seconds left, as last drawn

static const unsigned long PSST_MS = 20000;
static const unsigned long SNOOZE_MS = 5UL * 60 * 1000;
static const unsigned long HIGHFIVE_IDLE_MS = 20000;
static const unsigned long DONE_MS = 30000;   // then back to the clock by itself
// After a hit the burst stays behind the hand this long, and the hand only starts
// bobbing again this long after the last hit: while she's hitting it the screen
// holds still, because a quick tap during a redraw (~0.45 s) can be missed.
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
static const Step SHAKEN[] = {{1319, 60}, {0, 20}, {988, 60}, {0, 20}, {659, 160}}; // down to sleep
static const Step FANFARE[] = {{1175, 120}, {0, 30}, {1480, 120}, {0, 30}, {1760, 120}, {0, 30}, {2349, 500}};

bool showActive()
{
    return phase != PH_OFF;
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
    screen = SCR_SHOW;
    thereminTick(); // if it was playing: it turns off the light and the sound as it ends
    wifiRelease();  // if a Wi-Fi page was open
    display.rtc.getRtcData();
    startHour = display.rtc.getHour();
    startedAt = millis();
    hits = 0;
    if (phase == PH_OFF)
        snoozes = 0;
    light = 0;
    lastLight = 0;
    if (sunriseLight)
    {
        display.frontlight.setState(true);
        display.frontlight.setBrightness(0);
    }
    audioSetVolume(min(userVolume, VOLUME_LOW)); // psst quietly (or not at all when the sound is off)
    audioPlay(PSST_BEEPS, sizeof(PSST_BEEPS) / sizeof(*PSST_BEEPS), true);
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
    display.frontlight.setState(false);
    shakeWatch(false);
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
    snoozes++;
    audioStop();
    enter(PH_SNOOZE, true);
}

static void enterDone()
{
    audioSetVolume(userVolume);
    audioPlay(FANFARE, sizeof(FANFARE) / sizeof(*FANFARE), false);
    Serial.println("Show: up!");
    enter(PH_DONE, true);
}

static int snoozeSecondsLeft()
{
    unsigned long left = SNOOZE_MS - min(SNOOZE_MS, millis() - phaseAt);
    return (left + 999) / 1000;
}

static void drawSnoozeCountdown();

// ---- Tick and taps ---------------------------------------------------------------

void showTick()
{
    unsigned long now = millis();

    // Shake to snooze: while it's calling her, and snoozes are left.
    bool calling = phase == PH_PSST || phase == PH_SHOUT || phase == PH_HIGHFIVE;
    bool canShake = shakeSnooze && calling && snoozes < MAX_SNOOZES;
    shakeWatch(canShake);
    if (canShake && shakeTake())
    {
        Serial.println("Show: shaken");
        enterSnooze();
        audioSetVolume(userVolume);
        audioPlay(SHAKEN, sizeof(SHAKEN) / sizeof(*SHAKEN), false);
        return;
    }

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
        {
            // The countdown, every second: only the pill is repainted (the rest of the
            // frame and the tap targets stay as they are), then a partial update.
            extern unsigned long drawStartedAt; // for show()'s slow-draw check
            drawStartedAt = now;
            LayoutOff off;
            drawSnoozeCountdown();
            show(false);
        }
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
            {
                // A slap you can hear and see: the tune gives way to it, and a burst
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

// Text set to fit a plate: one or two lines in one font.
struct Plate
{
    const GFXfont *font;
    char line[2][64];
    int lines;
    int16_t width; // the widest line
};

struct Try
{
    const GFXfont *font;
    uint8_t lines;
};

// The first try that fits: its font on one line, or (lines == 2) split at the
// space that makes the longer line shortest. maxWidth(lines) gives the room.
// If nothing fits, the last try stays, too wide but readable.
template <typename Room> static void setPlate(Plate &p, const char *text, const Try *tries, int count, Room maxWidth)
{
    for (int k = 0; k < count; k++)
    {
        p.font = tries[k].font;
        display.setFont(p.font);
        snprintf(p.line[0], sizeof(p.line[0]), "%s", text);
        p.lines = 1;
        p.width = textWidth(text);
        if (p.width <= maxWidth(1))
            return;
        if (tries[k].lines < 2)
            continue;
        int best = -1;
        int16_t bestWidth = 0x7FFF;
        char a[64], b[64];
        for (int i = 0; text[i]; i++)
            if (text[i] == ' ')
            {
                snprintf(a, sizeof(a), "%.*s", i, text);
                snprintf(b, sizeof(b), "%s", text + i + 1);
                int16_t w = max(textWidth(a), textWidth(b));
                if (w < bestWidth)
                    bestWidth = w, best = i;
            }
        if (best < 0)
            continue;
        snprintf(p.line[0], sizeof(p.line[0]), "%.*s", best, text);
        snprintf(p.line[1], sizeof(p.line[1]), "%s", text + best + 1);
        p.lines = 2;
        p.width = bestWidth;
        if (bestWidth <= maxWidth(2))
            return;
    }
}

static int16_t capHeight()
{
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds("H", 0, 0, &x1, &y1, &w, &h);
    return h;
}

// The plate's lines centred on (cx, cy).
static void printPlate(const Plate &p, int16_t cx, int16_t cy, uint16_t ink)
{
    display.setFont(p.font);
    display.setTextColor(ink);
    int16_t cap = capHeight(), gap = cap * 3 / 5;
    int16_t base = cy - (p.lines * cap + (p.lines - 1) * gap) / 2 + cap;
    for (int i = 0; i < p.lines; i++)
        printCentered(p.line[i], cx, base + i * (cap + gap), 600);
    display.setTextColor(BLACK);
}

// A shout: a burst rx wide (half), centred on cx with its points down to the
// bottom of the screen, its text in bold 24, else bold 18, on two lines if need be
// (the burst grows taller for them).
static void textBurst(const char *text, int16_t cx, int16_t rx, uint16_t fill, uint16_t ink)
{
    static const Try FONTS[] = {{&FreeSansBold24pt8b, 1}, {&FreeSansBold18pt8b, 2}, {&FreeSans18pt8b, 2}};
    Plate p;
    // The room between the burst's inner points, less for two lines (the ellipse narrows).
    setPlate(p, text, FONTS, 3, [rx](int lines) { return (int16_t)(rx * (lines == 1 ? 1.36f : 1.25f) - 20); });
    int16_t ry = p.lines == 1 ? 42 : 62, cy = 583 - ry;
    drawBurst(cx, cy, rx, ry, fill, ink);
    printPlate(p, cx, cy, ink);
}

// A speech bubble (as in the setup: a 5 px outline and a solid shadow) with its
// tail up from baseX on its top edge to (tipX, tipY).
static void talkBubble(int16_t x, int16_t y, int16_t w, int16_t h, int16_t baseX, int16_t tipX, int16_t tipY)
{
    const int16_t r = 24, b = 5, half = 20;
    fillRoundRectF(x + 6, y + 6, w, h, r, BLACK); // shadow
    display.fillTriangle(baseX - half - b, y + b, baseX + half + b, y + b, tipX, tipY, BLACK);
    fillRoundRectF(x, y, w, h, r, BLACK);
    fillRoundRectF(x + b, y + b, w - 2 * b, h - 2 * b, r - b, WHITE);
    // The inside of the tail, its tip pulled in so the outline stays 5 px thick.
    float len = y - tipY;
    int16_t innerTipX = tipX + (int16_t)((baseX - tipX) * 2.4f * b / len), innerTipY = tipY + 2.4f * b;
    display.fillTriangle(baseX - half, y + b + 1, baseX + half, y + b + 1, innerTipX, innerTipY, WHITE);
}

// Quiet talk at the bottom of the screen: a bubble sized to its text (one line,
// or two), its left edge at x (or centred when x < 0), at most maxWidth wide, its
// tail up towards (tipX, tipY).
static void speech(const char *text, int16_t x, int16_t maxWidth, int16_t tipX, int16_t tipY)
{
    static const Try FONTS[] = {{&FreeSans18pt8b, 2}};
    const int16_t pad = 28;
    Plate p;
    setPlate(p, text, FONTS, 1, [maxWidth](int) { return (int16_t)(maxWidth - 2 * pad); });
    int16_t w = p.width + 2 * pad, h = p.lines == 1 ? 76 : 116, y = 568 - h;
    if (x < 0)
        x = (600 - w) / 2;
    int16_t baseX = constrain(tipX, x + 48, x + w - 48);
    talkBubble(x, y, w, h, baseX, tipX, tipY);
    printPlate(p, x + w / 2, y + h / 2, BLACK);
}

// I5's countdown, bottom right: a bell and m:ss, white on a black pill.
static void drawSnoozeCountdown()
{
    int secs = snoozeShown = snoozeSecondsLeft();
    char buf[8];
    snprintf(buf, sizeof(buf), "%d:%02d", secs / 60, secs % 60);
    fillRoundRectF(404, 492, 164, 76, 20, BLACK);
    iconBell(440, 530, 36, WHITE);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextColor(WHITE);
    printLeft(buf, 466, 547);
    display.setTextColor(BLACK);
}

// I4's snooze button, top left: zzz, "Snooza" and "fem minuter till".
static void snoozeButton()
{
    const int16_t x = 32, y = 32, h = 96, textX = x + 74;
    display.setFont(&FreeSansBold18pt8b);
    int16_t w1 = textWidth(tr(S_SHOW_SNOOZE_BUTTON));
    display.setFont(&FreeSans18pt8b);
    int16_t w2 = textWidth(tr(S_SHOW_SNOOZE_MORE));
    int16_t w = textX - x + max(w1, w2) + 24;
    fillRoundRectF(x + 8, y + 8, w, h, 16, BLACK); // the shadow says "press me"
    fillRoundRectF(x, y, w, h, 16, BLACK);
    fillRoundRectF(x + 4, y + 4, w - 8, h - 8, 13, WHITE);
    iconZzz(x + 2, y + h / 2 + 4, 44, BLACK); // the 44 px icon, centred 40 px in
    display.setFont(&FreeSansBold18pt8b);
    printLeft(tr(S_SHOW_SNOOZE_BUTTON), textX, y + 42);
    display.setFont(&FreeSans18pt8b);
    printLeft(tr(S_SHOW_SNOOZE_MORE), textX, y + 78);
    addTarget(T_SHOW_SNOOZE, x, y, w + 8, h + 8);
}

// I4: the head, and the hand on its own so it can bob, with its ring (or, just
// after a hit, a burst behind it).
static void drawHighFive()
{
    const int16_t bob = (beat % 2) ? -14 : 0;
    drawCharacter(EXPR_WAVE, 1, 0, 0, 2, false, 0);
    // A ring around the hand, behind it (a halo), wherever this character's hand is.
    int16_t hx = 460, hy = 380, hr = 132;
    uint8_t built = 1;
    if (const SpriteImage *hand = characterHand(character, LIMB_WAVE_RIGHT, 1, &built))
    {
        int16_t z = 2 * built;
        hx = (hand->x + hand->w / 2) * z;
        hy = (hand->y + hand->h / 2) * z;
        hr = max(hand->w, hand->h) * z / 2 + 2;
    }
    hy += bob;
    if (hitFlashUntil)
        drawBurst(hx, hy, hr + 6, hr + 6, BLACK, WHITE);
    else
        drawDashedCircle(hx, hy, hr, 6, BLACK);
    drawHand(LIMB_WAVE_RIGHT, 1, 0, 0, 0, bob, 2);
    addTarget(T_SHOW_RING, hx - hr, hy - hr, 2 * hr, 2 * hr);

    static const Str ASK[] = {S_SHOW_HIGHFIVE, S_SHOW_TWO_MORE, S_SHOW_ONE_MORE};
    textBurst(tr(ASK[min(hits, 2)]), 220, 188, WHITE, BLACK);
    if (snoozes < MAX_SNOOZES)
        snoozeButton();
}

void drawShow(bool full)
{
    char buf[64];
    {
        LayoutOff off;
        switch (phase)
        {
        case PH_PSST:
        {
            int bob = (beat % 2) ? (wildLevel == WILD_WILD ? 10 : 6) : 0;
            drawArt2x(ART_FACE_PSST, 0, bob, BLACK);
            snprintf(buf, sizeof(buf), tr(S_SHOW_PSST), hourWord(startHour));
            speech(buf, -1, 536, 268, 446);
            addTarget(T_ANYWHERE, 0, 0, 600, 600);
            break;
        }
        case PH_SHOUT:
            if (inverted)
            {
                fillScreenF(BLACK);
                drawArt2x(ART_FACE_GRIMACE, 0, 0, WHITE);
                textBurst(tr(S_SHOW_WAKE), 300, 276, BLACK, WHITE);
            }
            else
            {
                static const Str lines[] = {S_SHOW_SHOUT, S_SHOW_SHOUT_ALT, S_SHOW_UP, S_SHOW_BOING};
                Str line = wildLevel == WILD_WILD ? lines[(beat / 2) % 4] : S_SHOW_SHOUT;
                drawArt2x(ART_FACE_SHOUT, 0, 0, BLACK);
                textBurst(tr(line), 300, 276, WHITE, BLACK);
            }
            addTarget(T_ANYWHERE, 0, 0, 600, 600);
            break;

        case PH_HIGHFIVE:
            drawHighFive();
            break;

        case PH_SNOOZE:
        {
            drawArt2x(ART_FACE_ASLEEP, 0, 0, BLACK);
            iconZzz(466, 190, 44, BLACK);
            speech(tr(S_SHOW_SNOOZING), 32, 356, 300, 452);
            drawSnoozeCountdown();
            addTarget(T_ANYWHERE, 0, 0, 600, 600);
            break;
        }
        case PH_DONE:
            drawArt2x(ART_FACE_THUMBSUP, 0, 0, BLACK);
            textBurst(tr(S_SHOW_DONE), 300, 276, WHITE, BLACK);
            addTarget(T_ANYWHERE, 0, 0, 600, 600);
            break;

        default:
            break;
        }
    }
    show(full);
}

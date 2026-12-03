// The theremin (screen SCR_THEREMIN): the proximity sensor on the side of the
// clock plays the buzzer. A hand coming closer raises the pitch, snapped to a
// pentatonic scale (any wave sounds like a tune, and the pitch chip's 128 steps
// don't show) unless "smooth" is asked for over serial. The front light is at
// full brightness while it's open.
//
// A task on core 0 reads the sensor fifty times a second and plays, so the
// sound keeps up while the e-paper redraws (about half a second at a time, on
// core 1). The screen shows how near the hand is, the note, and a xylophone
// with the note being played, redrawn a couple of times a second at most.
// Tilting the clock sets the volume (the accelerometer, see volumeFor()).
//
// The range: with the library's default sensitivity the whole scale was
// squeezed into a few centimetres. The "wide" preset turns the sensitivity up
// and cancels the reflection off the case with the sensor's offset registers,
// so a hand is seen from further away; the scale has eight notes rather than
// eleven, and the pitch follows the distance evenly (the reflection grows with
// the inverse square of the distance, so the reading is mapped by its log).

#include "app.h"
#include "bigfont.h"
#include "proximity.h"
#include "screens.h"
#include "shake.h"
#include "strings.h"

#include <math.h>

static char preset[8] = "wide";
static bool cancelling = true; // the preset cancels the case's reflection ("wide")
static bool smooth = false;

// C major pentatonic, G5 to C7: inside the buzzer's 627-2979 Hz.
static const uint16_t NOTES[] = {784, 880, 1047, 1175, 1319, 1568, 1760, 2093};
static const char *const NOTE_NAMES[] = {"G", "A", "C", "D", "E", "G", "A", "C"};
static const int NOTE_COUNT = sizeof(NOTES) / sizeof(NOTES[0]);
static const unsigned long READ_EVERY_MS = 20; // the hand
static const unsigned long TILT_EVERY_MS = 50; // the volume
static const unsigned long CHOP_MS = 3;        // the task's beat: half a period of the "soft" chop
static const float SOFT_FROM_DEG = 20, SILENT_FROM_DEG = 45;
static const unsigned long RECANCEL_AFTER_MS = 2000;
static const float DEFAULT_GATE = 8;
static const unsigned long QUIET_AFTER_MS = 80; // hand gone this long: silence
static const unsigned long REDRAW_GAP_MS = 300;
static const uint8_t LIGHT_FULL = 63;

// Shared with the task.
static volatile bool running = false;
static volatile int16_t nearness = -1; // 0-1000 while a hand is there, -1 when not
static volatile int8_t playingNote = -1;
static volatile int8_t thereminVolume = VOLUME_NORMAL;
static float rest, gate, range; // set before running, then the task's

#if __has_include(<freertos/FreeRTOS.h>)
static TaskHandle_t task = nullptr;
#endif
static ScreenId openedFrom = SCR_DEV_TOOLS;
static unsigned long lastDraw = 0;
static int16_t drawnNearness = -2;
static int8_t drawnNote = -2;
static int8_t drawnVolume = -1;

void thereminConfigure(const char *p, bool glide)
{
    snprintf(preset, sizeof(preset), "%s", p && *p ? p : "wide");
    smooth = glide;
}

bool thereminActive()
{
    return running;
}

static void setLight(uint8_t level)
{
    display.i2cLock();
    display.frontlight.setState(level > 0);
    if (level)
        display.frontlight.setBrightness(level);
    display.i2cUnlock();
}

// The volume, from how far the clock is tilted from where it stood when the
// theremin opened: upright full, a little tilted soft, tilted well over
// silent. The buzzer has no volume control, so "soft" is the same trick as the
// "Låg" volume: the tone switched on and off every few milliseconds.
static float upX = 0, upY = 0, upZ = 1; // gravity at the start
static int volumeFor(float x, float y, float z, int now)
{
    float n = sqrtf(x * x + y * y + z * z);
    if (n < 0.5f)
        return now; // in free fall or a bad reading
    float c = (x * upX + y * upY + z * upZ) / n;
    float deg = acosf(constrain(c, -1.0f, 1.0f)) * 180 / PI;
    // With a few degrees of stickiness at each step.
    if (now == VOLUME_NORMAL)
        return deg > SOFT_FROM_DEG + 4 ? (deg > SILENT_FROM_DEG + 4 ? VOLUME_OFF : VOLUME_LOW) : now;
    if (now == VOLUME_LOW)
        return deg < SOFT_FROM_DEG - 4 ? VOLUME_NORMAL : deg > SILENT_FROM_DEG + 4 ? VOLUME_OFF : now;
    return deg < SILENT_FROM_DEG - 4 ? (deg < SOFT_FROM_DEG - 4 ? VOLUME_NORMAL : VOLUME_LOW) : now;
}

#if __has_include(<freertos/FreeRTOS.h>)
static void thereminTask(void *)
{
    float level = 0;
    int note = -1, volume = VOLUME_NORMAL;
    uint16_t hz = 0, shownHz = 0;
    bool on = false, was = false;
    unsigned long lastNear = 0, lastLook = 0, lastTilt = 0, lastRecancel = 0;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(CHOP_MS));
        if (!running)
        {
            was = false;
            continue;
        }
        unsigned long now = millis();
        if (!was)
        {
            level = rest; // a fresh start
            note = -1;
            hz = shownHz = 0;
            on = false;
            volume = VOLUME_NORMAL;
            was = true;
        }
        if (now - lastTilt >= TILT_EVERY_MS)
        {
            lastTilt = now;
            float x, y, z;
            if (motionRead(x, y, z))
            {
                int v = volumeFor(x, y, z, volume);
                if (v != volume)
                    Serial.printf("theremin volume %s\n", volumeName(v));
                volume = v;
                thereminVolume = volume;
            }
        }
        if (now - lastLook >= READ_EVERY_MS)
        {
            lastLook = now;
            int v = proxNow();
            if (v >= 0)
            {
                Serial.printf("prox %lu %d\n", now, v); // for tools/proxview.py
                level = 0.5f * level + 0.5f * v;
                float d = level - rest - gate;
                float t = 0;
                uint16_t want = 0;
                if (d > 0)
                {
                    lastNear = now;
                    t = constrain(log1pf(d) / log1pf(range), 0.0f, 1.0f);
                    if (smooth)
                        want = (uint16_t)(NOTES[0] * powf(2, 1.42f * t)); // G5 to C7
                    else
                    {
                        // Each note gets an equal share of the range (the lowest used to get half
                        // a share, at the very edge, and was almost impossible to hit), with a little
                        // stickiness so it doesn't warble between two.
                        float pos = t * NOTE_COUNT - 0.5f;
                        if (note < 0 || fabsf(pos - note) > 0.65f)
                            note = constrain((int)lroundf(pos), 0, NOTE_COUNT - 1);
                        want = NOTES[note];
                    }
                }
                else if (hz && now - lastNear < QUIET_AFTER_MS)
                    want = hz; // a moment's dip: keep the note
                else
                {
                    note = -1;
                    rest += 0.01f * (v - rest); // nothing there: follow the resting level as it drifts
                    // Opened with a hand in front of the sensor, the case cancelling took the hand
                    // away too: the reading then sits at 0 and a far-off hand can't be heard. Or the
                    // resting level crept up. After a quiet while, cancel again.
                    if ((rest < 4 || rest > 60) && now - lastNear > RECANCEL_AFTER_MS &&
                        now - lastRecancel > RECANCEL_AFTER_MS && cancelling)
                    {
                        proxRecancel();
                        int r = proxNow();
                        Serial.printf("theremin: resting %.0f, cancelled again: now %d\n", rest, r);
                        if (r >= 0)
                        {
                            rest = level = r;
                            gate = DEFAULT_GATE;
                            range = max(20.0f, 255 - rest - gate);
                        }
                        lastRecancel = millis();
                    }
                }
                hz = want;
                nearness = hz ? (int16_t)(t * 1000) : -1;
                playingNote = hz ? (smooth ? (int8_t)constrain((int)(t * NOTE_COUNT), 0, NOTE_COUNT - 1) : (int8_t)note)
                                 : -1;
                if (hz != shownHz)
                {
                    shownHz = hz;
                    Serial.printf("theremin %u\n", hz);
                }
            }
        }
        // The sound: held for full, chopped for soft, off for silent.
        uint16_t out = volume == VOLUME_OFF ? 0 : hz;
        if (volume == VOLUME_LOW && out && on)
            out = 0; // the off half of the chop
        static uint16_t sounding = 0;
        if (out != sounding || (volume == VOLUME_LOW && hz))
        {
            audioHoldTone(out);
            sounding = out;
        }
        on = out != 0;
    }
}
#endif

static void start()
{
    if (running || !proxStart(preset))
        return;
    cancelling = !strcasecmp(preset, "wide");
    // The resting reading, hand away: what "nothing there" looks like, and how
    // much it wobbles.
    int lo = 255, hi = 0;
    long sum = 0;
    int n = 0;
    for (unsigned long t0 = millis(); millis() - t0 < 400; delay(READ_EVERY_MS))
    {
        int v = proxNow();
        if (v < 0)
            continue;
        sum += v, n++;
        lo = min(lo, v), hi = max(hi, v);
    }
    rest = n ? (float)sum / n : 0;
    // The readings are smoothed: the noise left is about half the spread. A big
    // spread is a hand moving in front of it, not noise.
    gate = hi - lo > 40 ? DEFAULT_GATE : max(5.0f, 0.6f * (hi - lo) + 2);
    range = max(20.0f, 255 - rest - gate);
    nearness = -1;
    playingNote = -1;
    // Which way is down right now: the volume follows the tilt from here.
    motionOn(true);
    delay(30);
    float sx = 0, sy = 0, sz = 0;
    int k = 0;
    for (int i = 0; i < 5; i++, delay(10))
    {
        float x, y, z;
        if (motionRead(x, y, z))
            sx += x, sy += y, sz += z, k++;
    }
    float g = sqrtf(sx * sx + sy * sy + sz * sz);
    if (k && g > 0.1f)
        upX = sx / g, upY = sy / g, upZ = sz / g;
    thereminVolume = VOLUME_NORMAL;
    Serial.printf("theremin start: %s, %s, resting %.0f, noise %d, range %.0f\n", preset,
                  smooth ? "smooth" : "pentatonic", rest, hi - lo, range);
#if __has_include(<freertos/FreeRTOS.h>)
    if (!task)
        xTaskCreatePinnedToCore(thereminTask, "theremin", 4096, nullptr, 1, &task, 0);
    setLight(LIGHT_FULL);
    running = true;
#endif
}

static void stop()
{
    if (!running)
        return;
    running = false;
    delay(READ_EVERY_MS * 2); // let the task finish its last look
    audioHoldTone(0);
    setLight(0);
    motionOn(false);
    proxStop();
    Serial.println("theremin ended");
}

void openTheremin(ScreenId from)
{
    openedFrom = from;
    goTo(SCR_THEREMIN, true);
}

ScreenId thereminParent()
{
    return openedFrom;
}

// From screensTick(): redraws when the hand or the note changed, and stops
// when the screen is left.
void thereminTick()
{
    if (screen != SCR_THEREMIN)
    {
        stop();
        return;
    }
    if (nearness >= 0)
        lastInteraction = millis(); // playing counts as using it: no going home after two minutes
    int16_t n = nearness < 0 ? -1 : nearness / 50; // twenty steps on the meter
    if ((n != drawnNearness || playingNote != drawnNote || thereminVolume != drawnVolume) &&
        millis() - lastDraw > REDRAW_GAP_MS)
        drawScreen(false);
}

// ---- Drawing -----------------------------------------------------------------------

static const int16_t SENSOR_X = 600; // the sensor is on the right-hand side (sound waves come from there)

static void drawMeter(int16_t near1000, int8_t note)
{
    const int16_t x = 40, y = 112, w = 520, h = 40;
    fillRoundRectF(x, y, w, h, 20, BLACK);
    fillRoundRectF(x + 4, y + 4, w - 8, h - 8, 16, WHITE);
    if (note >= 0)
    {
        // Filled up to the end of the note's zone (Update 46), so it reads as "you're on E".
        int16_t fw = max(32, (int)((int32_t)(w - 8) * (note + 1) / NOTE_COUNT));
        fillRoundRectF(x + 4, y + 4, fw, h - 8, 16, BLACK);
    }
    // Where each note starts, as ticks under the bar.
    for (int i = 1; i < NOTE_COUNT; i++)
    {
        int16_t tx = x + (int32_t)w * i / NOTE_COUNT; // each note has an equal share
        fillRectF(tx - 1, y + h + 4, 3, 10, BLACK);
    }
}

static void drawWaves(int16_t near1000)
{
    // Sound waves from the sensor's side, centred off-screen (Update 46): more of
    // them the closer the hand is, three at the closest. 8 px, round ends.
    int waves = near1000 < 0 ? 0 : 1 + min(2, near1000 / 334);
    const int16_t cx = SENSOR_X + 40, cy = 290;
    for (int k = 0; k < waves; k++)
    {
        float r = 70 + 40 * k;
        const int SEG = 10;
        for (int i = 0; i < SEG; i++)
        {
            float a0 = PI - 0.55f + 1.1f * i / SEG, a1 = PI - 0.55f + 1.1f * (i + 1) / SEG;
            fillThickLine(cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), 8, BLACK);
        }
        for (float a : {PI - 0.55f, PI + 0.55f})
            display.fillCircle(cx + r * cosf(a), cy + r * sinf(a), 4, BLACK);
    }
}

static void drawXylophone(int8_t note)
{
    const int16_t left = 40, gap = 8, bottom = 568;
    const int16_t w = (520 - gap * (NOTE_COUNT - 1)) / NOTE_COUNT;
    display.setFont(&FreeSansBold18pt8b);
    for (int i = 0; i < NOTE_COUNT; i++)
    {
        int16_t x = left + i * (w + gap), h = 200 - i * 14, y = bottom - h; // low notes are the long bars
        bool on = i == note;
        fillRoundRectF(x, y, w, h, 10, BLACK);
        if (!on)
            fillRoundRectF(x + 5, y + 5, w - 10, h - 10, 6, WHITE);
        // The two pins that hold a bar.
        display.fillCircle(x + w / 2, y + 16, 5, on ? WHITE : BLACK);
        display.fillCircle(x + w / 2, bottom - 16, 5, on ? WHITE : BLACK);
        display.setTextColor(on ? WHITE : BLACK);
        printCentered(NOTE_NAMES[i], x + w / 2, bottom - 40, w);
    }
    display.setTextColor(BLACK);
}

void drawThereminPage(bool full)
{
    start();
    LayoutOff off;
    titleBar(tr(S_THEREMIN_TITLE));
    int16_t near1000 = nearness;
    int8_t note = playingNote;
    drawMeter(near1000, note);
    if (note >= 0)
        bigPrintCentered(BigNoteLetters, NOTE_NAMES[note], 280, 352, BLACK); // about 150 px, left of the waves
    else
    {
        // The hint, centred on two lines around y 270 (Update 46).
        display.setFont(&FreeSans18pt8b);
        char line[2][64] = {"", ""};
        const char *hint = tr(S_THEREMIN_HINT);
        int l = 0;
        for (const char *w = hint; *w && l < 2;)
        {
            const char *end = strchr(w, ' ');
            int len = end ? end - w : strlen(w);
            char tryLine[64];
            snprintf(tryLine, sizeof(tryLine), "%s%s%.*s", line[l], *line[l] ? " " : "", len, w);
            if (*line[l] && textWidth(tryLine) > 480 && ++l < 2) // full: the word starts the next line
                snprintf(tryLine, sizeof(tryLine), "%.*s", len, w);
            if (l < 2)
                strcpy(line[l], tryLine);
            w = end ? end + 1 : w + len;
        }
        printCentered(line[0], 300, 262, 520);
        printCentered(line[1], 300, 300, 520);
    }
    drawWaves(near1000);
    drawXylophone(note);
    // The volume, from the tilt, in the title row (Update 47): a black pill with a
    // white speaker and the name in bold, its right edge at 568.
    int8_t vol = thereminVolume;
    const char *name = volumeName(vol);
    int16_t w = 52 + bigTextWidth(BigBold12, name) + 18, x = 568 - w;
    fillRoundRectF(x, 38, w, 44, 22, BLACK);
    iconSpeaker(x + 16 + 14, 60, 28, WHITE);
    bigPrint(BigBold12, name, x + 52, 69, WHITE);
    drawnVolume = vol;
    drawnNearness = near1000 < 0 ? -1 : near1000 / 50;
    drawnNote = note;
    lastDraw = millis();
    show(full);
}

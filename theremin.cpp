// The theremin (screen SCR_THEREMIN): the proximity sensor on the side of the
// clock plays the buzzer. A hand coming closer raises the pitch, snapped to a
// pentatonic scale (any wave sounds like a tune, and the pitch chip's 128 steps
// don't show) unless "smooth" is asked for over serial. The front light is at
// full brightness while it's open.
//
// A task on core 0 reads the sensor fifty times a second and plays, so the
// sound keeps up while the e-paper redraws (about half a second at a time, on
// core 1). The screen shows the note, how far up the scale it is, and a xylophone
// with its bar pressed, redrawn a couple of times a second at most.
// Tilting the clock sets the volume (the accelerometer, see volumeFor()).
//
// The range: with the library's default sensitivity the whole scale was
// squeezed into a few centimetres. The "wide" preset turns the sensitivity up
// and cancels the reflection off the case with the sensor's offset registers,
// so a hand is seen from further away; the scale has eight notes rather than
// eleven, and the pitch follows the distance evenly (the reflection grows with
// the inverse square of the distance, so the reading is mapped by its log).

#include "app.h"
#include "pixel_panel.h"
#include "proximity.h"
#include "screens.h"
#include "setup_pages.h"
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
static int8_t drawnWaves = -1;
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

// Sound waves beside the note: more of them the closer the hand is, three at the closest.
static int8_t wavesFor(int16_t near1000)
{
    return near1000 < 0 ? 0 : 1 + min(2, near1000 / 334);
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
    if ((wavesFor(nearness) != drawnWaves || playingNote != drawnNote || thereminVolume != drawnVolume) &&
        millis() - lastDraw > REDRAW_GAP_MS)
        drawScreen(false);
}

// ---- Drawing -----------------------------------------------------------------------

void drawThereminPage(bool full)
{
    start();
    if (!pxBeginPlain())
        return;
    drawnNote = playingNote;
    drawnWaves = wavesFor(nearness);
    drawnVolume = thereminVolume;
    lastDraw = millis();
    // The volume, from the tilt, is only worth a word when it isn't full.
    pageTheremin(NOTE_NAMES, NOTE_COUNT, drawnNote, drawnWaves,
                 drawnVolume == VOLUME_NORMAL ? nullptr : volumeName(drawnVolume));
    pxShow(full);
}

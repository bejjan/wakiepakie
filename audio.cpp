// Background audio for the 4TEMPERA buzzer.
//
// The buzzer is an RC tone generator whose pitch is set by a digital
// potentiometer (MCP4018, settings 0-127), switched on and off through an I2C
// IO expander. Two things about it, measured with a microphone:
//
// - The enable line also powers the potentiometer. A setting written while
//   the buzzer is off is lost, and every switch-on starts at the middle
//   setting (~1030 Hz). So the pitch is written after each switch-on.
// - Pitch follows the oscillator: 1/f = PITCH_A + PITCH_B * setting, from
//   2979 Hz (setting 0) down to 627 Hz (127), within ~2 cents (17 at the very
//   top). The library's straight-line formula is wrong, and above ~1200 Hz it
//   gives negative settings that the driver silently ignores.
//
// There is no hardware volume control, so "volume" here is done by switching
// the tone on and off in a short cycle (CHOP_PERIOD_MS): the shorter the
// on-time, the quieter it sounds - and the buzzier.
//
// A FreeRTOS task owns the buzzer and plays Step sequences, so the rest of the
// app never blocks on sound.

#include "app.h"

static const uint8_t CHOP_PERIOD_MS = 6;
// On-time per period for volume levels 1..5 (level 5 = continuous).
static const uint8_t CHOP_ON_MS[VOLUME_MAX + 1] = {0, 1, 2, 3, 4, 6};

static portMUX_TYPE audioMux = portMUX_INITIALIZER_UNLOCKED;
static const Step *pendingSeq = nullptr;
static int pendingLen = 0;
static bool pendingLoop = false;
static volatile uint32_t pendingGen = 0;
static volatile bool playing = false;
static volatile uint8_t volume = VOLUME_MAX;

static bool enabled = false;
static uint16_t currentHz = 0;

// Measured pitch curve (see the top of this file).
static const float PITCH_A = 3.35703546e-4f, PITCH_B = 9.90962401e-6f;

uint8_t pitchSetting(uint16_t hz)
{
    float w = (1.0f / hz - PITCH_A) / PITCH_B;
    return (uint8_t)constrain(lroundf(w), 0, 127);
}

static volatile uint32_t pitchWrites = 0, pitchRetries = 0, pitchFailures = 0;

// Switch on (if off) and set the pitch. The caller holds the I2C lock.
// The setting is read back and written again if it didn't take (the chip
// has just been powered up by the enable line).
static void buzzerOnLocked(uint16_t hz)
{
    if (!enabled)
    {
        display.expander1.digitalWrite(BUZZ_EN, LOW); // active low; also powers the pitch chip
        delayMicroseconds(200);                       // let it power up before the write
    }
    uint8_t want = pitchSetting(hz);
    pitchWrites++;
    for (int attempt = 0;; attempt++)
    {
        buzzerSetWiper(want);
        if (buzzerReadWiper() == want)
            break;
        if (attempt == 3)
        {
            pitchFailures++;
            break;
        }
        pitchRetries++;
        delayMicroseconds(300);
    }
    enabled = true;
}

void audioPrintPitchStats()
{
    Serial.printf("Pitch writes: %lu, retried %lu, failed %lu\n", (unsigned long)pitchWrites,
                  (unsigned long)pitchRetries, (unsigned long)pitchFailures);
}

static void setTone(uint16_t hz)
{
    if (hz == currentHz && (hz == 0) == !enabled)
        return;
    display.i2cLock();
    if (hz == 0)
    {
        display.expander1.digitalWrite(BUZZ_EN, HIGH);
        enabled = false;
    }
    else
        buzzerOnLocked(hz);
    display.i2cUnlock();
    currentHz = hz;
}

static void setEnabled(bool on)
{
    if (on == enabled)
        return;
    display.i2cLock();
    if (on)
        buzzerOnLocked(currentHz); // every switch-on resets the pitch chip: set it again
    else
    {
        display.expander1.digitalWrite(BUZZ_EN, HIGH);
        enabled = false;
    }
    display.i2cUnlock();
}

static void audioTask(void *)
{
    const Step *seq = nullptr;
    int len = 0, idx = -1;
    bool loop = false;
    uint32_t gen = 0;
    unsigned long stepEnd = 0;

    for (;;)
    {
        if (gen != pendingGen)
        {
            portENTER_CRITICAL(&audioMux);
            seq = pendingSeq;
            len = pendingLen;
            loop = pendingLoop;
            gen = pendingGen;
            portEXIT_CRITICAL(&audioMux);
            idx = -1;
            stepEnd = 0;
        }

        if (!seq)
        {
            if (gen == pendingGen) // don't clobber a play() that just arrived
                playing = false;
            setTone(0);
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }

        unsigned long now = millis();
        if (idx < 0 || now >= stepEnd)
        {
            idx++;
            if (idx >= len)
            {
                if (loop && len > 0)
                    idx = 0;
                else
                {
                    seq = nullptr;
                    continue;
                }
            }
            setTone(seq[idx].hz);
            stepEnd = now + seq[idx].ms;
        }

        if (currentHz == 0)
        {
            vTaskDelay(1);
            continue;
        }

        uint8_t on = CHOP_ON_MS[volume];
        if (on >= CHOP_PERIOD_MS)
        {
            setEnabled(true);
            vTaskDelay(1);
        }
        else
        {
            setEnabled(true);
            vTaskDelay(on);
            setEnabled(false);
            vTaskDelay(CHOP_PERIOD_MS - on);
        }
    }
}

// Calibration: play one raw pitch setting (the digital potentiometer's wiper,
// 0-127) at full volume for ms milliseconds. Blocks.
void audioRawTone(uint8_t wiper, uint16_t ms)
{
    audioStop();
    delay(20); // let the audio task go quiet
    display.i2cLock();
    display.expander1.digitalWrite(BUZZ_EN, LOW); // the enable line also powers the pitch chip:
    delayMicroseconds(200);                       // switch on first, then set the pitch
    buzzerSetWiper(wiper);
    display.i2cUnlock();
    delay(ms);
    display.i2cLock();
    display.expander1.digitalWrite(BUZZ_EN, HIGH);
    display.i2cUnlock();
}

void audioBegin()
{
    display.buzzer.init(); // starts the library's pitch-chip driver, used via buzzerSetWiper()
    display.i2cLock();
    display.expander1.digitalWrite(BUZZ_EN, HIGH);
    display.i2cUnlock();
    // Core 0, so it keeps ticking while the display update runs on core 1.
    xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 2, nullptr, 0);
}

void audioSetVolume(uint8_t level)
{
    volume = constrain(level, VOLUME_MIN, VOLUME_MAX);
}

uint8_t audioGetVolume()
{
    return volume;
}

void audioPlay(const Step *steps, int count, bool loop)
{
    portENTER_CRITICAL(&audioMux);
    pendingSeq = steps;
    pendingLen = count;
    pendingLoop = loop;
    pendingGen++;
    portEXIT_CRITICAL(&audioMux);
    playing = steps != nullptr;
}

void audioStop()
{
    audioPlay(nullptr, 0, false);
}

bool audioBusy()
{
    return playing;
}

bool audioPlayAndWait(const Step *steps, int count)
{
    audioPlay(steps, count, false);
    while (audioBusy())
    {
        if (demoShouldStop())
        {
            audioStop();
            return false;
        }
        delay(10);
    }
    return true;
}

uint16_t noteHz(uint8_t midi)
{
    return midiToHz(midi);
}

int buildMelody(Step *out, int max, const uint8_t (*notes)[2], int count, uint16_t eighthMs, uint16_t gapMs)
{
    int n = 0;
    for (int i = 0; i < count && n + 2 <= max; i++)
    {
        uint16_t len = notes[i][1] * eighthMs;
        uint16_t hz = noteHz(notes[i][0]);
        if (hz == 0 || gapMs == 0 || len <= gapMs)
            out[n++] = {hz, len};
        else
        {
            out[n++] = {hz, (uint16_t)(len - gapMs)};
            out[n++] = {0, gapMs};
        }
    }
    return n;
}

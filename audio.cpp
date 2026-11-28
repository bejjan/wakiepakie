// Background audio for the 4TEMPERA buzzer.
//
// The buzzer is a tone generator whose pitch is set by a digital
// potentiometer (roughly 572-2933 Hz) and which is switched on and off through
// an I2C IO expander. There is no hardware volume control, so "volume" here is
// done by switching the tone on and off in a short cycle (CHOP_PERIOD_MS):
// the shorter the on-time, the quieter it sounds - and the buzzier.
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

static void setTone(uint16_t hz)
{
    if (hz == currentHz && (hz == 0) == !enabled)
        return;
    display.i2cLock();
    if (hz == 0)
        display.buzzer.beepOff();
    else
        display.buzzer.beepOn(hz); // sets pitch and switches on
    display.i2cUnlock();
    enabled = hz != 0;
    currentHz = hz;
}

static void setEnabled(bool on)
{
    if (on == enabled)
        return;
    display.i2cLock();
    display.expander1.digitalWrite(BUZZ_EN, on ? LOW : HIGH); // active low
    display.i2cUnlock();
    enabled = on;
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

void audioBegin()
{
    display.buzzer.init();
    display.buzzer.beepOff();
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
    if (midi == 0)
        return 0;
    return (uint16_t)(440.0f * powf(2.0f, (midi - 69) / 12.0f) + 0.5f);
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

// An original little wake-up tune in D major. Midi 81 = A5, 86 = D6, 98 = D7.
const uint8_t WAKE_TUNE[][2] = {
    {86, 1}, {90, 1}, {93, 1}, {90, 1}, {86, 1}, {81, 1}, {86, 2}, //
    {88, 1}, {91, 1}, {95, 1}, {91, 1}, {93, 4},                   //
    {95, 1}, {93, 1}, {91, 1}, {90, 1}, {88, 1}, {90, 1}, {91, 1}, {93, 1}, //
    {90, 1}, {88, 1}, {86, 1}, {88, 1}, {86, 2}, {0, 1},           //
    {86, 1}, {90, 1}, {93, 1}, {98, 3},                            //
};
const int WAKE_TUNE_LEN = sizeof(WAKE_TUNE) / sizeof(WAKE_TUNE[0]);

// Shake to snooze (see shake.h).
//
// A small task on core 0 samples the accelerometer fifty times a second, so a
// shake counts even while the e-paper redraws (about half a second at a time,
// on core 1). A "jolt" is the acceleration straying more than JOLT_G from the
// 1 g of gravity; a shake is SHAKE_JOLTS jolts within SHAKE_WINDOW_MS. Picking
// the clock up or bumping it gives one or two; shaking it gives plenty.

#include "app.h"
#include "moved.h"
#include "shake.h"

#if __has_include(<freertos/FreeRTOS.h>)

static const float JOLT_G = 0.8f;
static const unsigned long JOLT_GAP_MS = 100; // one swing, not every sample of it
static const int SHAKE_JOLTS = 4;
static const unsigned long SHAKE_WINDOW_MS = 1500;
static const unsigned long SAMPLE_MS = 20;

static volatile bool watching = false, shaken = false;
static TaskHandle_t task = nullptr;

static int users = 0; // the shake watch and the theremin's tilt share the accelerometer

static void accelPower(bool on)
{
    if (on)
        moveRelease(); // (moveTick() starts its watch again once nobody else uses it)
    users = max(0, users + (on ? 1 : -1));
    on = users > 0;
    display.i2cLock();
    display.lsm6ds3.settings.gyroEnabled = 0;
    display.lsm6ds3.settings.accelEnabled = on;
    display.lsm6ds3.settings.accelRange = 8;        // g: a good shake goes past 2
    display.lsm6ds3.settings.accelSampleRate = 104; // Hz
    display.lsm6ds3.settings.accelBandWidth = 100;  // Hz
    display.lsm6ds3.begin(&display.lsm6ds3.settings);
    display.i2cUnlock();
}

static void shakeTask(void *)
{
    unsigned long jolts[SHAKE_JOLTS] = {};
    int next = 0;
    unsigned long lastJolt = 0;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_MS));
        if (!watching)
        {
            memset(jolts, 0, sizeof(jolts));
            continue;
        }
        display.i2cLock();
        float x = display.lsm6ds3.readFloatAccelX(), y = display.lsm6ds3.readFloatAccelY(),
              z = display.lsm6ds3.readFloatAccelZ();
        display.i2cUnlock();
        float off = fabsf(sqrtf(x * x + y * y + z * z) - 1.0f);
        unsigned long now = millis();
        if (off < JOLT_G || now - lastJolt < JOLT_GAP_MS)
            continue;
        lastJolt = now;
        jolts[next] = now;
        next = (next + 1) % SHAKE_JOLTS;
        // The oldest of the last SHAKE_JOLTS jolts is the one about to be overwritten.
        unsigned long oldest = jolts[next];
        if (oldest && now - oldest <= SHAKE_WINDOW_MS)
        {
            shaken = true;
            memset(jolts, 0, sizeof(jolts));
        }
    }
}

void shakeWatch(bool on)
{
    if (on == watching)
        return;
    if (on)
    {
        accelPower(true);
        shaken = false;
        if (!task)
            xTaskCreatePinnedToCore(shakeTask, "shake", 3072, nullptr, 1, &task, 0);
        watching = true;
    }
    else
    {
        watching = false;
        delay(SAMPLE_MS + 5); // let a sample in flight finish before the sensor goes off
        accelPower(false);
    }
    Serial.printf("Shake: %s\n", on ? "watching" : "off");
}

bool shakeTake()
{
    bool s = shaken;
    shaken = false;
    return s;
}

void motionOn(bool on)
{
    accelPower(on);
}

bool motionInUse()
{
    return users > 0;
}

bool motionRead(float &x, float &y, float &z)
{
    if (!users)
        return false;
    display.i2cLock();
    x = display.lsm6ds3.readFloatAccelX();
    y = display.lsm6ds3.readFloatAccelY();
    z = display.lsm6ds3.readFloatAccelZ();
    display.i2cUnlock();
    return true;
}

void shakeSimulate()
{
    shaken = true;
}

#else
// The simulator: shaking is a serial command there ("Q shake").
static bool shaken = false;
void shakeWatch(bool) {}
bool shakeTake()
{
    bool s = shaken;
    shaken = false;
    return s;
}
void shakeSimulate()
{
    shaken = true;
}
void motionOn(bool) {}
bool motionInUse()
{
    return false;
}
bool motionRead(float &, float &, float &)
{
    return false;
}
#endif

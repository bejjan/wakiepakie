// Shake to snooze (see shake.h).
//
// A small task on core 0 samples the accelerometer fifty times a second, so a
// shake counts even while the e-paper redraws (about half a second at a time,
// on core 1). The same task finds the swings for "Fråga pappa" (swings.h).
// A "jolt" is the acceleration straying more than JOLT_G from the 1 g of gravity;
// a shake is SHAKE_JOLTS jolts within SHAKE_WINDOW_MS. Picking the clock up or
// bumping it gives one or two; shaking it gives plenty.

#include "app.h"
#include "moved.h"
#include "shake.h"
#include "swings.h"

#include <mutex>

static std::mutex swingLock;
static SwingHandler swingHandler = nullptr; // nullptr: nobody wants them
bool swingsPrint = false;

#if __has_include(<freertos/FreeRTOS.h>)

static const float JOLT_G = 0.8f;
static const unsigned long JOLT_GAP_MS = 100; // one swing, not every sample of it
static const int SHAKE_JOLTS = 4;
static const unsigned long SHAKE_WINDOW_MS = 1500;
static const unsigned long SAMPLE_MS = 20;

static volatile bool watching = false, shaken = false;
static TaskHandle_t task = nullptr;

static int users = 0; // the shake watch and the theremin's tilt share the accelerometer

static bool gyroWanted = false; // for the swings (it draws much more than the accelerometer)

static void accelPower(bool on)
{
    if (on)
        moveRelease(); // (moveTick() starts its watch again once nobody else uses it)
    users = max(0, users + (on ? 1 : -1));
    on = users > 0;
    display.i2cLock();
    display.lsm6ds3.settings.gyroEnabled = on && gyroWanted;
    display.lsm6ds3.settings.gyroRange = 1000;      // degrees a second
    display.lsm6ds3.settings.gyroSampleRate = 104;  // Hz
    display.lsm6ds3.settings.accelEnabled = on;
    display.lsm6ds3.settings.accelRange = 8;        // g: a good shake goes past 2
    display.lsm6ds3.settings.accelSampleRate = 104; // Hz
    display.lsm6ds3.settings.accelBandWidth = 100;  // Hz
    display.lsm6ds3.begin(&display.lsm6ds3.settings);
    display.i2cUnlock();
}

static const unsigned long SWING_SAMPLE_MS = 10;
static const unsigned long GYRO_START_MS = 150; // its first readings aren't true
static unsigned long swingsSince = 0;

static bool readBoth(float turn[3], float move[3])
{
    int16_t v[6]; // the gyro, then the accelerometer
    display.i2cLock();
    const bool ok = display.lsm6ds3.readRegisterRegion((uint8_t *)v, LSM6DS3_ACC_GYRO_OUTX_L_G, sizeof(v)) == IMU_SUCCESS;
    display.i2cUnlock();
    for (int i = 0; i < 3; i++)
        turn[i] = display.lsm6ds3.calcGyro(v[i]), move[i] = display.lsm6ds3.calcAccel(v[i + 3]);
    return ok;
}

static void printMovement(const float turn[3], const float move[3])
{
    static float low[6], high[6];
    static int looks = 0;
    for (int i = 0; i < 6; i++)
    {
        const float v = i < 3 ? turn[i] : move[i - 3];
        low[i] = looks ? min(low[i], v) : v, high[i] = looks ? max(high[i], v) : v;
    }
    if (++looks < 50)
        return;
    looks = 0;
    Serial.printf("Moving: turns %.0f..%.0f %.0f..%.0f %.0f..%.0f degrees/s, %.2f..%.2f %.2f..%.2f %.2f..%.2f g%s\n",
                  low[0], high[0], low[1], high[1], low[2], high[2], low[3], high[3], low[4], high[4], low[5],
                  high[5], audioBusy() ? ", with sound" : "");
}

// One look at the sensor. False: nobody wants the swings.
static bool lookForSwing()
{
    static SwingFinder finder;
    std::lock_guard<std::mutex> hold(swingLock);
    if (!swingHandler)
    {
        finder.started = false;
        return false;
    }
    float turn[3], move[3];
    Swing s;
    if (millis() - swingsSince < GYRO_START_MS || !readBoth(turn, move))
        return true;
    if (swingsPrint)
        printMovement(turn, move);
    if (swingFound(finder, millis(), turn, move, &s))
    {
        if (swingsPrint)
            Serial.printf("Swing by %s %c\n", s.along < 3 ? "turning about" : "moving along", 'x' + s.along % 3);
        swingHandler(s.side, s.speed);
    }
    return true;
}

static void shakeTask(void *)
{
    unsigned long jolts[SHAKE_JOLTS] = {};
    int next = 0;
    unsigned long lastJolt = 0;
    for (;;)
    {
        const bool swings = lookForSwing();
        vTaskDelay(pdMS_TO_TICKS(swings ? SWING_SAMPLE_MS : SAMPLE_MS));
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

static void startTask()
{
    if (!task)
        xTaskCreatePinnedToCore(shakeTask, "shake", 4096, nullptr, 1, &task, 0);
}

void swingsWatch(SwingHandler handler)
{
    if (handler == swingHandler)
        return;
    const bool was = swingHandler;
    std::lock_guard<std::mutex> hold(swingLock); // (a look in flight finishes first)
    swingHandler = handler;
    if (was != (handler != nullptr))
    {
        gyroWanted = handler;
        accelPower(gyroWanted);
        swingsSince = millis();
        Serial.printf("Swings: %s\n", handler ? "watching" : "off");
    }
    if (handler)
        startTask();
}

void shakeWatch(bool on)
{
    if (on == watching)
        return;
    if (on)
    {
        accelPower(true);
        shaken = false;
        startTask();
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
void swingsWatch(SwingHandler handler)
{
    swingHandler = handler;
}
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

void swingSimulate(float speed)
{
    static int side = 1;
    std::lock_guard<std::mutex> hold(swingLock);
    if (swingHandler)
        swingHandler(side = -side, speed);
}

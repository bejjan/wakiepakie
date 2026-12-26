// Light sleep on battery (see power.h).

#include "app.h"
#include "battery.h"
#include "moved.h"
#include "plug.h"
#include "power.h"
#include "proximity.h"
#include "screens.h"
#include "timers.h"

#if __has_include(<esp_sleep.h>)
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <driver/uart.h>
#include <Preferences.h>

static const uint32_t NAP_PAST_MINUTE_MS = 250; // wake just after the minute turns, not before
static const unsigned long AFTER_SERIAL_MS = 30000; // stay awake this long after serial input woke it

static SleepMode mode = SLEEP_AUTO;
static bool touchWake = false;
static unsigned long awakeUntil = 0;
static uint32_t naps = 0, touchWakes = 0;
static uint64_t sleptUs = 0, awakeUs = 0; // awakeUs: from each wake to the next nap
static int64_t wokeAt = 0;
static uint32_t longestAwakeUs = 0;
static unsigned long countingSince = 0;

// ---- Where the sleeping current goes (developer, serial "Q sleep test") ----
//
// Serial is cut when the USB cable is, so the test runs by itself on battery,
// switching between the settings below every five minutes and reading the
// gauge's average current (the last second) once a second. The totals are kept
// in flash, so they survive until "Q sleep test" is read.
//
// The gauge reports anything under 5 mA as 0 (its deadband), so the sleeping
// floor can't be read directly: the first test, with 10 s naps, only ever read
// 5 mA, and with the touch controller off it read 0. So the clock stays awake
// (about 60 mA, well clear of the deadband) and the difference between touch on
// and off is what the touch controller draws, asleep or awake.
// With the touch controller off, taps don't work during that phase.
enum TestPhase : uint8_t
{
    TEST_AWAKE,          // no naps, touch on
    TEST_AWAKE_NO_TOUCH, // no naps, touch controller powered off
    TEST_PHASES
};
static const char *const TEST_NAMES[TEST_PHASES] = {"awake, touch on", "awake, touch off"};
static const int TEST_VERSION = 2; // a new set of phases: older totals are not comparable
static unsigned long testPhaseMs = 5 * 60000UL; // "Q sleep test start fast": 20 s, to try it on USB
struct TestTotals
{
    int version;
    uint32_t samples[TEST_PHASES];
    int32_t sumMa[TEST_PHASES];
    int16_t minMa[TEST_PHASES], maxMa[TEST_PHASES]; // least and most negative
};
static TestTotals totals;
static bool testing = false, touchOff = false;
static uint8_t phase = TEST_AWAKE;
static unsigned long lastTestSample = 0;
static unsigned long phaseStartedAt = 0;

static void saveTotals()
{
    Preferences p;
    p.begin("wakiebatt", false);
    p.putBytes("sleeptest", &totals, sizeof(totals));
    p.end();
}

static void loadTotals()
{
    Preferences p;
    p.begin("wakiebatt", true);
    if (p.getBytes("sleeptest", &totals, sizeof(totals)) != sizeof(totals) || totals.version != TEST_VERSION)
        memset(&totals, 0, sizeof(totals));
    p.end();
}

void powerTouch(bool on)
{
    if (on == !touchOff)
        return;
    touchOff = !on;
    if (on)
    {
        bool started = false;
        for (int i = 0; i < 3 && !started; i++)
            started = display.touchscreen.init(true);
        if (!started)
            Serial.println("Touch: the controller didn't start again");
    }
    else
    {
        // The driver leaves its interrupt attached, and the unpowered
        // controller's line drops: that read as a touch that never let go.
        detachInterrupt(TOUCHSCREEN_INT);
        display.touchscreen.shutdown();
    }
}

// Called while idle on battery: moves to the next phase every five minutes.
static void testTick()
{
    if (!phaseStartedAt)
        phaseStartedAt = millis();
    if (millis() - phaseStartedAt < testPhaseMs)
        return;
    saveTotals();
    phase = (phase + 1) % TEST_PHASES;
    phaseStartedAt = millis();
    Serial.printf("Sleep test: %s\n", TEST_NAMES[phase]);
    powerTouch(phase != TEST_AWAKE_NO_TOUCH);
}

// Back on USB: touch on again, totals saved.
static void testPause()
{
    if (!phaseStartedAt)
        return;
    saveTotals();
    phaseStartedAt = 0;
    phase = TEST_AWAKE;
    powerTouch(true);
}

static void testSample()
{
    display.i2cLock();
    int ma = display.battery.current(AVG);
    display.i2cUnlock();
    if (ma >= 0)
        return;
    int i = phase;
    if (!totals.samples[i])
        totals.minMa[i] = totals.maxMa[i] = ma;
    totals.samples[i]++;
    totals.sumMa[i] += ma;
    totals.minMa[i] = max((int)totals.minMa[i], ma);
    totals.maxMa[i] = min((int)totals.maxMa[i], ma);
}

// On the battery the gauge's average current is negative; on USB it is
// charging (positive) or, with a full cell, about zero. But asleep on the
// battery it can read 0 as well (under the gauge's 5 mA deadband), so a 0
// keeps whatever was seen last.
static bool onBattery()
{
    static bool battery = false;
    int ma = batteryLastMa();
    if (ma < 0)
        battery = true;
    else if (ma > 0)
        battery = false;
    return battery;
}

// ("Q sleep always" acts as if on battery all the way: the night light that's on while
// charging would keep it awake.)
bool powerOnBattery()
{
    return onBattery() || mode == SLEEP_ALWAYS;
}

static bool allowed()
{
    if (mode == SLEEP_NEVER)
        return false;
    if (mode == SLEEP_ALWAYS)
        return true;
    return onBattery();
}

static uint32_t waveWakes = 0;

// Nothing has come in that must be looked at first.
static bool mayNap()
{
    if (awakeUntil && (long)(millis() - awakeUntil) < 0)
        return false;
    awakeUntil = 0;
    // A touch report waiting to be read: read it first.
    // (Not with the touch controller off: the line may then sit low.)
    if (!touchOff && (display.touchscreen.available() || digitalRead(TOUCHSCREEN_INT) == LOW))
        return false;
    // The wave watch (wave.cpp) or the movement watch (moved.cpp) went off since it last
    // looked: let it look first.
    return !proxWakePending() && !moveWakePending() && !moveJudging() && !plugChanging();
}

static void nap(uint32_t napMs)
{
    Serial.flush();
    esp_sleep_enable_timer_wakeup((uint64_t)napMs * 1000);
    bool watch = proxWatching() || moveWatching();
    if (watch)
        esp_sleep_enable_ext1_wakeup(1ULL << GPIO_NUM_34, ESP_EXT1_WAKEUP_ALL_LOW); // a hand by the side sensor, or the clock moved
    if (!touchOff)
        esp_sleep_enable_ext0_wakeup(GPIO_NUM_36, 0); // the touch controller (and the WAKE button)
    uart_set_wakeup_threshold(UART_NUM_0, 3);
    esp_sleep_enable_uart_wakeup(0);
    plugBeforeNap();

    int64_t t0 = esp_timer_get_time();
    if (wokeAt)
    {
        uint32_t a = t0 - wokeAt;
        awakeUs += a;
        longestAwakeUs = max(longestAwakeUs, a);
    }
    esp_light_sleep_start();
    wokeAt = esp_timer_get_time();
    sleptUs += wokeAt - t0;
    naps++;

    // ext0 hands the pin to the RTC domain; give it back to the GPIO matrix so
    // the touch driver's falling-edge interrupt works again while awake.
    if (watch)
        rtc_gpio_deinit(GPIO_NUM_34);
    if (!touchOff)
        rtc_gpio_deinit(GPIO_NUM_36);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    plugAfterNap();

    switch (esp_sleep_get_wakeup_cause())
    {
    case ESP_SLEEP_WAKEUP_EXT1:
        waveWakes++; // wave.cpp or moved.cpp sees what it was, and lights up
        break;
    case ESP_SLEEP_WAKEUP_EXT0:
        touchWake = true;
        touchWakes++;
        break;
    case ESP_SLEEP_WAKEUP_UART:
        // The bytes that woke it are lost; stay up so the next line gets through.
        awakeUntil = millis() + AFTER_SERIAL_MS;
        Serial.println("Woke on serial input: awake for 30 s, send the command again");
        break;
    default:
        break;
    }
}

void powerSleepIfIdle(bool idle)
{
    // On battery, or forced on USB ("Q sleep always") to try the test out.
    bool battery = onBattery() || mode == SLEEP_ALWAYS;
    if (testing && (!battery || showActive())) // (its touch-off phase would leave no way to stop the show)
        testPause();
    if (!idle || !allowed())
    {
        wokeAt = 0; // busy: not a short wake between naps
        return;
    }
    if (testing && battery)
    {
        // The test keeps the clock awake and reads the gauge once a second.
        testTick();
        if (millis() - lastTestSample >= 1000)
        {
            lastTestSample = millis();
            testSample();
        }
        wokeAt = 0;
        return;
    }
    if (!mayNap())
        return;

    // Nap until the next minute: that's when the clock face changes and the
    // alarm can start. (The sleep timer runs on a calibrated RC clock, good to
    // a fraction of a second over a minute; waking early just naps again.)
    moveBeforeNap();
    display.rtc.getRtcData();
    uint32_t napMs = (60 - min((int)display.rtc.getSecond(), 59)) * 1000UL + NAP_PAST_MINUTE_MS;
    // In this order: if a new minute has begun since the alarms were looked at, a nap would skip
    // all of it, and an alarm in it.
    if (!alarmsCheckedNow())
        return;
    // And for the end of the timer.
    uint32_t timerLeft = timerMsLeft();
    if (timerLeft < 50)
        return;
    nap(min(napMs, timerLeft));
}

void powerNap(uint32_t ms)
{
    if (mode != SLEEP_NEVER && mayNap())
        nap(ms);
}
bool powerTouchOff()
{
    return touchOff;
}

void powerStayAwake()
{
    awakeUntil = millis() + AFTER_SERIAL_MS;
}

bool powerTakeTouchWake()
{
    bool w = touchWake;
    touchWake = false;
    return w;
}

void powerSetMode(SleepMode m)
{
    mode = m;
    naps = touchWakes = 0;
    sleptUs = awakeUs = 0;
    longestAwakeUs = 0;
    wokeAt = 0;
    countingSince = millis();
}

void powerTest(bool start, bool fast)
{
    if (start)
    {
        testPhaseMs = fast ? 20000UL : 5 * 60000UL;
        memset(&totals, 0, sizeof(totals));
        totals.version = TEST_VERSION;
        saveTotals();
        testing = true;
        Serial.println("Sleep test: armed. Unplug USB; it stays awake and switches touch on and off every 5 minutes "
                       "(taps don't work while the touch controller is off). Plug back in and send \"Q sleep test\".");
        return;
    }
    if (!testing)
        loadTotals();
    Serial.printf("Sleep test%s (gauge current read once a second, kept awake):\n", testing ? " (armed)" : "");
    for (int i = 0; i < TEST_PHASES; i++)
    {
        if (totals.samples[i])
            Serial.printf("  %-38s %5lu readings, average %.1f mA (%d to %d mA)\n", TEST_NAMES[i],
                          (unsigned long)totals.samples[i], -(float)totals.sumMa[i] / totals.samples[i],
                          -totals.minMa[i], -totals.maxMa[i]);
        else
            Serial.printf("  %-38s no readings yet\n", TEST_NAMES[i]);
    }
}

void powerPrint()
{
    static const char *const NAMES[] = {"auto (on battery)", "never", "always"};
    Serial.printf("Woken by a wave or by being moved: %lu\n", (unsigned long)waveWakes);
    unsigned long span = millis() - countingSince;
    Serial.printf("Sleep: %s; %lu naps, %lu woken by touch, asleep %.0f%% of the last %lu s; "
                  "awake %.1f ms between naps (longest %.1f)\n",
                  NAMES[mode], (unsigned long)naps, (unsigned long)touchWakes, span ? sleptUs / 10.0 / span : 0.0,
                  span / 1000, naps > 1 ? awakeUs / 1000.0 / (naps - 1) : 0.0, longestAwakeUs / 1000.0);
}

#else
// The simulator never sleeps.
void powerSleepIfIdle(bool) {}
bool powerOnBattery()
{
    return false;
}
bool powerTakeTouchWake()
{
    return false;
}
void powerSetMode(SleepMode) {}
void powerTest(bool, bool) {}

static bool touchOff = false;
bool powerTouchOff()
{
    return touchOff;
}
void powerTouch(bool on)
{
    touchOff = !on;
}
void powerNap(uint32_t) {}
void powerStayAwake() {}
void powerPrint()
{
    Serial.println("Sleep: not in the simulator");
}
#endif

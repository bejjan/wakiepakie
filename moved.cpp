// Wake when moved (see moved.h).

#include "app.h"
#include "gift.h"
#include "lifted.h"
#include "light.h"
#include "moved.h"
#include "power.h"
#include "screens.h"
#include "shake.h"
#include "touch_log.h"

static const unsigned long LOOK_EVERY_MS = 100;
static const unsigned long AFTER_TOUCH_MS = 1000; // a tap jolts the clock too, and has its own light
// Any movement lights it up, except in a bag, where it would never go dark: after ten minutes of moving
// without a tap, on battery. Then it looks once a minute, until it has been still for a while.
static const unsigned long STILL_MS = 10000, MOVING_MAX_MS = 10 * 60000UL, IGNORE_MS = 60000;

static unsigned long noticed = 0, lit = 0;
static bool ignoring = false, wasIgnoring = false;
static unsigned long ignoringSince = 0, movingSince = 0, lastMovedAt = 0, noticedAt = 0;

bool moveJustNoticed(unsigned long ms)
{
    return noticedAt && millis() - noticedAt < ms;
}

static bool jolted() // false: that's all there is to it
{
    noticed++;
    unsigned long now = millis();
    if (screen == SCR_GIFT) // no light in the box
    {
        giftMoved();
        return false;
    }
    if (touchIsDown() || now - lastInteraction < AFTER_TOUCH_MS || audioBusy())
    {
        noticedAt = max(now, 1UL);
        return false;
    }
    static unsigned long notedAt = 0;
    if (!notedAt || now - notedAt >= 1000) // one a second: the log has room for so many
    {
        touchNote(NOTE_KNOCK);
        notedAt = now;
    }
    // Also when each jolt turns out to be only shaking: looking at them keeps it awake.
    if (!lastMovedAt || now - lastMovedAt > STILL_MS || (long)(lastInteraction - movingSince) > 0)
        movingSince = now;
    lastMovedAt = now;
    if (now - movingSince > MOVING_MAX_MS && powerOnBattery())
    {
        Serial.println("Moved: keeps moving, no light for a minute");
        moveRelease();
        ignoring = true;
        ignoringSince = now;
        return false;
    }
    return true;
}

static void moved()
{
    const unsigned long now = millis();
    noticedAt = max(now, 1UL);
    if (touchIsDown() || now - lastInteraction < AFTER_TOUCH_MS || audioBusy()) // (since the jolt)
        return;
    lit++;
    if (!lightIsUp())
        touchNote(NOTE_MOVED);
    slowLightFor(TOUCH_LIGHT_MS);
    nightFaceWake();
}

#if __has_include(<esp_sleep.h>)

static const uint8_t EXPANDER_INT_PIN = 34; // (shared with proximity.cpp)
static const unsigned long SETTLE_MS = 6000; // the filter starts from zero, so gravity looks like a movement
// Registers (ST AN4650, 4.3).
static const uint8_t CTRL1_XL = 0x10, CTRL3_C = 0x12, CTRL6_C = 0x15, CTRL8_XL = 0x17, WAKE_UP_SRC = 0x1B, WHO_AM_I = 0x0F,
                     STATUS_REG = 0x1E, OUTX_L_XL = 0x28,
                     TAP_CFG = 0x58, WAKE_UP_THS = 0x5B, WAKE_UP_DUR = 0x5C, MD1_CFG = 0x5E;

static bool watching = false, settled = false, sensorFound = false;
static unsigned long watchingSince = 0, lastLook = 0;
static uint8_t threshold = 2; // of 2 g / 64: 62 mg
static enum { NO_TEST, TEST_NEXT_NAP, TEST_NAPPED } napTest = NO_TEST;

static Lifted lifted = {};
static unsigned long joltedAt = 0;
static const unsigned long JUDGE_MOST_MS = 1500; // the sensor doesn't answer

// How it stands, or moves, right now, in g; false: nothing new since the last look. (The high-pass
// filter is only for the wake-up: gravity is still in here.)
static bool readGravity(float g[3])
{
    int16_t v[3];
    uint8_t status = 0;
    display.i2cLock();
    auto &s = display.lsm6ds3;
    const bool ok = s.readRegister(&status, STATUS_REG) == IMU_SUCCESS && (status & 0x01) &&
                    s.readRegisterRegion((uint8_t *)v, OUTX_L_XL, sizeof(v)) == IMU_SUCCESS;
    display.i2cUnlock();
    for (int i = 0; i < 3; i++)
        g[i] = v[i] * 0.000061f; // up to 2 g
    return ok;
}

static void judge()
{
    static unsigned long looked = 0;
    if (millis() - looked < 20)
        return;
    looked = millis();
    float g[3];
    LiftedAnswer a = LIFTED_WAIT;
    if (readGravity(g))
        a = liftedLook(lifted, g);
    else if (millis() - joltedAt > JUDGE_MOST_MS)
        lifted.judging = false;
    if (a == LIFTED_WAIT)
        return;
    Serial.printf("[%lu] Moved: %s, away %d of %d looks, %.0f mg at most\n", millis(), a == LIFTED_YES ? "yes" : "no, only shaken",
                  lifted.away, lifted.looks, lifted.most * 1000);
    if (a == LIFTED_YES)
        moved();
}

static void watch()
{
    display.i2cLock();
    auto &s = display.lsm6ds3;
    uint8_t v = 0;
    sensorFound = s.readRegister(&v, WHO_AM_I) == IMU_SUCCESS && v >= 0x69 && v <= 0x6C; // an LSM6DS3 of some kind
    s.writeRegister(MD1_CFG, 0);
    s.writeRegister(CTRL6_C, 0x10);  // low power
    s.writeRegister(CTRL1_XL, 0x10); // 13 looks a second, up to 2 g
    s.writeRegister(CTRL8_XL, 0x20); // high-pass at 13/100 Hz: a tilt counts for a second or so, resting never
    s.writeRegister(TAP_CFG, 0x11);  // wake on the high-passed signal; latched until WAKE_UP_SRC is read
    s.writeRegister(WAKE_UP_DUR, 0);
    s.writeRegister(WAKE_UP_THS, threshold);
    s.readRegister(&v, CTRL3_C);
    s.writeRegister(CTRL3_C, v | 0x20); // INT1 low when it goes off
    display.expander1.pinMode(INT1_LSM, INPUT_PULLUP);
    display.expander1.setIntPin(INT1_LSM, FALLING);
    s.writeRegister(MD1_CFG, 0x20); // wake-up on INT1
    s.readRegister(&v, WAKE_UP_SRC);
    display.expander1.digitalRead(INT1_LSM); // clears the expander's latch
    display.i2cUnlock();
    pinMode(EXPANDER_INT_PIN, INPUT);
    watching = true;
    settled = false;
    watchingSince = millis();
}

void moveRelease()
{
    if (!watching)
        return;
    watching = false;
    lifted = {};
    display.i2cLock();
    auto &s = display.lsm6ds3;
    uint8_t v = 0;
    s.writeRegister(MD1_CFG, 0);
    s.writeRegister(CTRL1_XL, 0); // off
    s.writeRegister(TAP_CFG, 0);
    s.writeRegister(CTRL8_XL, 0);
    s.writeRegister(CTRL6_C, 0);
    s.readRegister(&v, WAKE_UP_SRC);
    display.expander1.removeIntPin(INT1_LSM);
    display.expander1.digitalRead(INT1_LSM);
    display.i2cUnlock();
}

bool moveWatching()
{
    return watching;
}

bool moveSettled()
{
    return watching && settled && sensorFound;
}

bool moveWakePending()
{
    return watching && digitalRead(EXPANDER_INT_PIN) == LOW;
}

bool moveJudging()
{
    return watching && lifted.judging;
}

// "Q move nap": at threshold 0 the sensor goes off by its own noise, a few times a second.
// Turned down only as the clock falls asleep, it has to wake it by itself.
void moveBeforeNap()
{
    if (napTest != TEST_NEXT_NAP || !watching || !settled)
        return;
    napTest = TEST_NAPPED;
    display.i2cLock();
    display.lsm6ds3.writeRegister(WAKE_UP_THS, 0);
    display.i2cUnlock();
}

void moveTick()
{
    if ((!setupDone && screen != SCR_GIFT) || showActive() || thereminActive() || motionInUse())
    {
        moveRelease();
        return;
    }
    if (ignoring && millis() - ignoringSince < IGNORE_MS && (long)(lastInteraction - ignoringSince) <= 0)
        return;
    wasIgnoring = wasIgnoring || ignoring;
    ignoring = false;
    if (!watching)
    {
        watch();
        return;
    }
    if (lifted.judging)
        judge();
    bool woke = moveWakePending();
    if (!woke && millis() - lastLook < LOOK_EVERY_MS)
        return;
    lastLook = millis();
    uint8_t src = 0;
    display.i2cLock();
    display.lsm6ds3.readRegister(&src, WAKE_UP_SRC); // lets go of INT1
    if (woke)
        display.expander1.digitalRead(INT1_LSM); // and the expander of GPIO34
    display.i2cUnlock();
    if (napTest == TEST_NAPPED)
    {
        napTest = NO_TEST;
        display.i2cLock();
        display.lsm6ds3.writeRegister(WAKE_UP_THS, threshold);
        display.i2cUnlock();
        Serial.printf("Moved: test nap over, %s by the sensor\n", src & 0x08 ? "ended" : "not ended"); // (wave.cpp may have cleared GPIO34 already)
    }
    if (!settled) // (what was latched meanwhile has been read away by the look that says so)
    {
        settled = millis() - watchingSince > SETTLE_MS;
        if (settled && wasIgnoring)
            lastMovedAt = millis(); // still the same journey, if it moves now
        wasIgnoring = wasIgnoring && !settled;
    }
    else if (src & 0x08)
    {
        if (jolted() && !lifted.judging)
        {
            liftedJolt(lifted);
            joltedAt = millis();
        }
    }
    else if (float g[3]; !lifted.judging && readGravity(g))
        liftedRest(lifted, g);
}

static void printSensor()
{
    display.i2cLock();
    uint8_t who = 0, src = 0;
    display.lsm6ds3.readRegister(&who, 0x0F);
    display.lsm6ds3.readRegister(&src, WAKE_UP_SRC);
    display.i2cUnlock();
    Serial.printf("Moved: sensor %02X, %s, threshold %d (%d mg), GPIO34 %s, ", who, watching ? "watching" : "off",
                  threshold, threshold * 2000 / 64, digitalRead(EXPANDER_INT_PIN) ? "high" : "low");
}

static void testNextNap()
{
    napTest = TEST_NEXT_NAP;
}

static void setThreshold(int t)
{
    threshold = constrain(t, 0, 63);
    moveRelease(); // starts again with it
}

#else
// The simulator has no accelerometer: "Q move now".
void moveTick() {}
void moveRelease() {}
bool moveWatching()
{
    return false;
}
bool moveSettled()
{
    return true;
}
bool moveWakePending()
{
    return false;
}
bool moveJudging()
{
    return false;
}
static void printSensor()
{
    Serial.print("Moved: no sensor, ");
}
static void setThreshold(int) {}
static void testNextNap() {}
void moveBeforeNap() {}
#endif

void moveCommand(const char *arg)
{
    while (*arg == ' ')
        arg++;
    if (!strncasecmp(arg, "now", 3))
    {
        if (jolted())
            moved();
    }
    else if (!strncasecmp(arg, "nap", 3))
        testNextNap();
    else if (isdigit((unsigned char)*arg))
        setThreshold(atoi(arg));
    printSensor();
    Serial.printf("noticed %lu times, lit up %lu\n", noticed, lit);
    noticed = lit = 0;
}

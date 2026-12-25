// The APDS9960 on the side of the clock (see proximity.h).
//
// The sensor has engines that run side by side: proximity (an IR LED and a
// photodiode measuring the reflection) and ambient light. The ENABLE register
// has a bit for each; the functions here only touch their own bits, so the
// wave watch and the auto light share the sensor. The theremin and the
// developer stream take it over (proxStart) and hand it back (proxStop).

#include "app.h"
#include "proximity.h"

#if __has_include(<esp_sleep.h>)

static const uint8_t WTIME_100MS = 220; // wait between cycles: (256 - 220) x 2.78 ms
static const uint8_t PERS_FIRST = 0x10; // interrupt on the first reading past the threshold
static const uint8_t EXPANDER_INT_PIN = 34;
static const uint8_t REG_POFFSET_UR = 0x9D, REG_POFFSET_DL = 0x9E;
static const int CASE_REST = 20; // what "nothing there" reads after cancelling: clear of 0, where a faint hand would vanish

// Sensitivity presets: gain, LED boost (x100%), pulses and pulse length, and
// whether to cancel the reflection off the case (the reading with nothing
// there) with the sensor's offset registers.
struct ProxPreset
{
    const char *name;
    uint8_t gain, boost, ppulse;
    bool cancelCase;
};
static const ProxPreset PRESETS[] = {
    {"normal", PGAIN_4X, LED_BOOST_100, 0x87, false}, // the library's default: 8 pulses of 16 us
    {"wide", PGAIN_8X, LED_BOOST_200, 0x8F, true},    // as high, with the case's reflection cancelled
    {"high", PGAIN_8X, LED_BOOST_200, 0x8F, false},   // 16 pulses of 16 us
    {"max", PGAIN_8X, LED_BOOST_300, 0xDF, false},    // 32 pulses of 32 us
    {"low", PGAIN_1X, LED_BOOST_100, 0x00, false},    // 1 pulse of 4 us, a hundredth of normal: to tell a covered sensor from a broken one
};

static bool present = false, began = false;
static bool lightOn = false;  // the ambient light engine is running
static int watchAbove = -1;   // the wave watch's threshold, -1 = not watching
static bool exclusive = false; // proxStart() has it

// The wave watch's sensitivity. If something by the sensor reflects so much that the reading is at
// its top, a hand can't be told from nothing: then it's turned down, and part of that reflection is
// cancelled (proxAdapt).
static const uint8_t WATCH_PULSES[] = {0x87, 0x83, 0x43, 0x41, 0x40}; // at 4x: 128, 64, 32, 16 and 8 us of light
static const int WATCH_LEVELS = sizeof(WATCH_PULSES);
static int watchLevel = 0, watchOffset = 0;

// The library keeps its register writes private; these have no setter.
static void apdsWrite(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(APDS9960_I2C_ADDR);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

static void applyPreset(const ProxPreset &p)
{
    display.apds9960.setProximityGain(p.gain);
    display.apds9960.setLEDDrive(LED_DRIVE_100MA);
    apdsWrite(APDS9960_CONFIG2, 0x01 | (p.boost << 4));
    apdsWrite(APDS9960_PPULSE, p.ppulse);
}

static void setOffset(int offset) // -127..127, sign and magnitude
{
    uint8_t v = offset < 0 ? 0x80 | (uint8_t)min(127, -offset) : (uint8_t)min(127, offset);
    apdsWrite(REG_POFFSET_UR, v);
    apdsWrite(REG_POFFSET_DL, v);
}

bool proxBegin()
{
    if (began)
        return present;
    began = true;
    display.i2cLock();
    display.wakePeripheral(INKPLATE_APDS9960);
    present = display.apds9960.init();
    if (present)
    {
        applyPreset(PRESETS[0]);
        apdsWrite(APDS9960_WTIME, WTIME_100MS);
        apdsWrite(APDS9960_PERS, PERS_FIRST);
        display.apds9960.setAmbientLightGain(AGAIN_64X); // a dim bedroom reads ~40
    }
    display.i2cUnlock();
    pinMode(EXPANDER_INT_PIN, INPUT);
    Serial.printf("Proximity sensor: %s\n", present ? "found" : "not found");
    return present;
}

// ---- Shared use: the wave watch and the auto light ----------------------------------

void proxWatch(uint8_t above)
{
    if (exclusive || !proxBegin() || watchAbove == above)
        return;
    display.i2cLock();
    display.apds9960.setProximityIntLowThreshold(0);
    display.apds9960.setProximityIntHighThreshold(above);
    if (watchAbove < 0)
    {
        apdsWrite(APDS9960_PPULSE, WATCH_PULSES[watchLevel]);
        setOffset(watchOffset);
        display.apds9960.clearProximityInt();
        display.apds9960.setProximityIntEnable(1);
        display.apds9960.enablePower();
        display.apds9960.setMode(WAIT, 1);
        display.apds9960.setMode(PROXIMITY, 1);
        display.expander1.pinMode(INT_APDS, INPUT_PULLUP);
        display.expander1.setIntPin(INT_APDS, FALLING); // latched until the input port is read
        display.expander1.digitalRead(INT_APDS);        // reading the input port clears an old latch
    }
    display.i2cUnlock();
    watchAbove = above;
}

void proxUnwatch()
{
    if (watchAbove < 0 || exclusive)
        return;
    display.i2cLock();
    display.apds9960.setProximityIntEnable(0);
    display.apds9960.setMode(PROXIMITY, 0);
    display.apds9960.clearProximityInt();
    display.expander1.removeIntPin(INT_APDS);
    display.expander1.digitalRead(INT_APDS);
    display.i2cUnlock();
    watchAbove = -1;
}

bool proxWatching()
{
    return watchAbove >= 0;
}

int proxNow()
{
    if (!present)
        return -1;
    uint8_t v = 0;
    display.i2cLock();
    bool ok = display.apds9960.readProximity(v);
    display.i2cUnlock();
    return ok ? v : -1;
}

void proxClearWake()
{
    if (!present)
        return;
    display.i2cLock();
    display.apds9960.clearProximityInt();
    display.expander1.getInt();
    display.expander1.digitalRead(INT_APDS); // clears the expander's latch
    display.i2cUnlock();
}

bool proxWakePending()
{
    return watchAbove >= 0 && digitalRead(EXPANDER_INT_PIN) == LOW;
}

int lightRead()
{
    if (exclusive || !proxBegin())
        return -1;
    if (!lightOn)
    {
        display.i2cLock();
        display.apds9960.enablePower();
        display.apds9960.setMode(AMBIENT_LIGHT, 1);
        display.i2cUnlock();
        lightOn = true;
        delay(120); // one 103 ms integration
    }
    uint16_t c = 0;
    display.i2cLock();
    bool ok = display.apds9960.readAmbientLight(c);
    display.i2cUnlock();
    return ok ? c : -1;
}

// ---- Exclusive use: the theremin and the developer stream ---------------------------

// Cancels the reflection off the case: finds the offset that brings the
// reading with nothing there down to about `target`. The offset's direction
// isn't assumed: it's searched between the two ends.
static void cancelCase(int target)
{
    auto readingAt = [](int offset) {
        setOffset(offset);
        delay(30);
        int sum = 0;
        for (int i = 0; i < 3; i++)
        {
            uint8_t v = 0;
            display.apds9960.readProximity(v);
            sum += v;
            delay(8);
        }
        return sum / 3;
    };
    int lo = -127, hi = 127;
    int atLo = readingAt(lo), atHi = readingAt(hi);
    if (atLo < atHi) // make lo the end with the higher reading
    {
        std::swap(lo, hi);
        std::swap(atLo, atHi);
    }
    if (atHi > target) // even the most cancelling offset doesn't get it down
    {
        setOffset(hi);
        return;
    }
    for (int i = 0; i < 8 && abs(hi - lo) > 1; i++)
    {
        int mid = (lo + hi) / 2;
        if (readingAt(mid) > target)
            lo = mid;
        else
            hi = mid;
    }
    setOffset(hi);
    Serial.printf("prox: case reflection cancelled with offset %d\n", hi);
}

bool proxAdapt()
{
    if (exclusive || watchAbove < 0)
        return false;
    static const int REST = 60, MOST_OFFSET = 127; // a positive offset lowers the reading
    auto reading = [](int offset) {
        setOffset(offset);
        delay(25);
        int sum = 0;
        for (int i = 0; i < 3; i++, delay(5))
        {
            uint8_t v = 0;
            display.apds9960.readProximity(v);
            sum += v;
        }
        return sum / 3;
    };
    display.i2cLock();
    display.apds9960.setMode(WAIT, 0);
    display.apds9960.setMode(AMBIENT_LIGHT, 0); // they take turns, and this one is slow
    lightOn = false;                            // lightRead() starts it again
    delay(220);                                 // what it was in the middle of
    int v = 0;
    for (watchLevel = 0; watchLevel < WATCH_LEVELS; watchLevel++)
    {
        apdsWrite(APDS9960_PPULSE, WATCH_PULSES[watchLevel]);
        if ((v = reading(MOST_OFFSET)) <= REST)
            break;
    }
    watchLevel = min(watchLevel, WATCH_LEVELS - 1);
    int lo = 0, hi = MOST_OFFSET; // the least offset that brings it down to REST
    if (v <= REST && (v = reading(0)) <= REST)
        hi = 0;
    while (hi - lo > 1 && v > REST)
    {
        int mid = (lo + hi) / 2;
        (reading(mid) > REST ? lo : hi) = mid;
    }
    watchOffset = hi;
    v = reading(watchOffset);
    display.apds9960.setMode(WAIT, 1);
    display.i2cUnlock();
    Serial.printf("Proximity: sensitivity 1/%d, offset %d, now reads %d\n", 1 << watchLevel, watchOffset, v);
    return true;
}

bool proxAdapted()
{
    return watchLevel > 0 || watchOffset > 0;
}

bool proxStart(const char *preset)
{
    if (!proxBegin())
        return false;
    const ProxPreset *p = &PRESETS[0];
    for (const ProxPreset &q : PRESETS)
        if (preset && !strcasecmp(preset, q.name))
            p = &q;
    exclusive = true;
    display.i2cLock();
    display.apds9960.setMode(ALL, 0);
    display.apds9960.setProximityIntEnable(0);
    applyPreset(*p);
    setOffset(0);
    display.apds9960.enablePower();
    display.apds9960.setMode(PROXIMITY, 1); // no waiting between readings
    if (p->cancelCase)
        cancelCase(CASE_REST);
    display.i2cUnlock();
    lightOn = false;
    watchAbove = -1;
    Serial.printf("prox preset %s\n", p->name);
    return true;
}

void proxRecancel()
{
    if (!exclusive)
        return;
    display.i2cLock();
    cancelCase(CASE_REST);
    display.i2cUnlock();
}

void proxStop()
{
    if (!present || !exclusive)
        return;
    // Back to the settings the rest of the clock uses; the watch and the auto
    // light start again from their next call.
    display.i2cLock();
    display.apds9960.setMode(ALL, 0);
    applyPreset(PRESETS[0]);
    setOffset(0);
    display.i2cUnlock();
    exclusive = false;
}

// Reads one register.
static int apdsRead(uint8_t reg)
{
    Wire.beginTransmission(APDS9960_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission() != 0 || Wire.requestFrom((int)APDS9960_I2C_ADDR, 1) != 1)
        return -1;
    return Wire.read();
}

void proxSweep()
{
    static const uint8_t REG_CONFIG3 = 0x9F, PULSES[] = {0x00, 0x01, 0x03, 0x43, 0x47, 0x87, 0x8F}; // length (4, 8, 16 us) and count - 1
    static const uint8_t MASKS[] = {0x00, 0x2A, 0x25}; // all four photodiodes, only down and right, only up and left
    if (!proxStart("normal"))
        return;
    display.i2cLock();
    Serial.printf("sweep: id 0x%02X\n", apdsRead(APDS9960_ID));
    for (uint8_t mask : MASKS)
        for (uint8_t drive : {3, 0}) // 12.5 and 100 mA
            for (uint8_t gain : {0, 2}) // 1x and 4x
            {
                Serial.printf("sweep: mask %02X, %s mA, gain %dx:", mask, drive ? "12.5" : "100", 1 << gain);
                for (uint8_t pulses : PULSES)
                {
                    display.apds9960.setMode(PROXIMITY, 0);
                    apdsWrite(REG_CONFIG3, mask);
                    display.apds9960.setLEDDrive(drive);
                    display.apds9960.setProximityGain(gain);
                    apdsWrite(APDS9960_PPULSE, pulses);
                    display.apds9960.setMode(PROXIMITY, 1);
                    delay(25);
                    int sum = 0;
                    for (int i = 0; i < 4; i++, delay(6))
                        sum += apdsRead(APDS9960_PDATA);
                    int us = (4 << (pulses >> 6)) * ((pulses & 0x3F) + 1);
                    Serial.printf(" %dus=%d%s", us, sum / 4, apdsRead(APDS9960_STATUS) & 0x40 ? "!" : ""); // !: too much light
                }
                Serial.println();
            }
    apdsWrite(REG_CONFIG3, 0);
    display.i2cUnlock();
    proxStop();
}

void proxStream(unsigned long ms, const char *preset)
{
    if (!proxStart(preset))
        return;
    // Twenty readings a second until the time is up or anything arrives on serial.
    unsigned long until = millis() + ms;
    while ((long)(millis() - until) < 0 && !Serial.available())
    {
        Serial.printf("prox %lu %d\n", millis(), proxNow());
        delay(50);
    }
    proxStop();
    Serial.println("prox stream ended");
}

#else
// The simulator has no sensor.
bool proxBegin()
{
    return false;
}
void proxWatch(uint8_t) {}
void proxUnwatch() {}
bool proxWatching()
{
    return false;
}
int proxNow()
{
    return -1;
}
void proxClearWake() {}
bool proxWakePending()
{
    return false;
}
int lightRead()
{
    return -1;
}
bool proxStart(const char *)
{
    return false;
}
void proxStop() {}
bool proxAdapt()
{
    return false;
}
bool proxAdapted()
{
    return false;
}
void proxRecancel() {}
void proxStream(unsigned long, const char *) {}
void proxSweep() {}
#endif

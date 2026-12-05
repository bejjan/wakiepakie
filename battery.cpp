#include "battery.h"

#include "app.h"

// The 4TEMPERA's battery; the gauge uses it to compute the state of charge.
static const uint16_t BATTERY_CAPACITY_MAH = 1200;
static const unsigned long POLL_MS = 60000;
static const int CHARGING_MA = 10;  // average current above this: charging
static const int HYSTERESIS_PCT = 2; // so the segments don't flicker at a boundary

static bool present = false;
static BatteryIcon icon = BATTERY_NONE;
static unsigned long lastPoll = 0;
static bool polledOnce = false;

// Powers up the gauge and checks it answers. It can be missing at boot (no
// battery yet, or still powering up), so batteryPoll() keeps trying.
static bool findGauge()
{
    display.i2cLock();
    display.wakePeripheral(INKPLATE_FUEL_GAUGE);
    display.i2cUnlock();
    delay(30); // let it power up before the first I2C transaction
    display.i2cLock();
    bool found = display.battery.begin();
    // Only when it differs: writing the capacity makes the gauge restart its
    // estimate, and it reports 0 % for a while afterwards.
    if (found && display.battery.capacity(DESIGN) != BATTERY_CAPACITY_MAH)
        display.battery.setCapacity(BATTERY_CAPACITY_MAH);
    display.i2cUnlock();
    return found;
}

void batteryBegin()
{
    present = findGauge();
    Serial.printf("Battery gauge: %s\n", present ? "found" : "not found (will keep looking)");
    batteryPoll();
}

static BatteryIcon levelFor(int soc, BatteryIcon previous)
{
    if (soc <= 10)
        return BATTERY_LOW;
    int segments = (soc + 24) / 25; // round up: 1-25 % is one segment
    // Hysteresis: stay on the previous level until soc is clearly past the boundary.
    if (previous >= BATTERY_1 && previous <= BATTERY_4)
    {
        int prev = previous - BATTERY_1 + 1;
        if (segments == prev + 1 && soc <= prev * 25 + HYSTERESIS_PCT)
            segments = prev;
        else if (segments == prev - 1 && soc > (prev - 1) * 25 - HYSTERESIS_PCT)
            segments = prev;
    }
    return (BatteryIcon)(BATTERY_1 + constrain(segments, 1, 4) - 1);
}

bool batteryPoll()
{
    if (polledOnce && millis() - lastPoll < POLL_MS)
        return false;
    polledOnce = true;
    lastPoll = millis();
    BatteryIcon next = BATTERY_NONE;
    if (!present && (present = findGauge()))
        Serial.println("Battery gauge: found");
    if (present)
    {
        display.i2cLock();
        int soc = display.battery.soc();
        int mv = display.battery.voltage();
        int ma = display.battery.current(AVG);
        display.i2cUnlock();
        if (mv < 2500)
            next = BATTERY_NONE; // no cell connected
        else if (soc == 0 && mv > 3600)
        {
            // Not a real reading (a full-voltage battery at 0 %): the gauge is
            // still working out its estimate. Keep the icon, look again soon.
            lastPoll = millis() - POLL_MS + 5000;
            return false;
        }
        else if (ma > CHARGING_MA)
            next = BATTERY_CHARGING;
        else
            next = levelFor(soc, icon);
    }
    bool changed = next != icon;
    icon = next;
    return changed;
}

BatteryIcon batteryIcon()
{
    return icon;
}

void drawBatteryIcon(int16_t x, int16_t y, BatteryIcon state, uint16_t ink, uint16_t paper)
{
    if (state == BATTERY_NONE)
        return;
    // Body: a rounded rect with a 4 px stroke; cap on the right.
    display.fillRoundRect(x + 2, y + 2, 46, 26, 5, ink);
    display.fillRoundRect(x + 6, y + 6, 38, 18, 2, paper);
    display.fillRect(x + 48, y + 10, 5, 10, ink);
    if (state >= BATTERY_1)
    {
        for (int i = 0; i <= state - BATTERY_1; i++)
            display.fillRect(x + 7 + i * 10, y + 7, 8, 16, ink);
    }
    else if (state == BATTERY_LOW)
    {
        display.fillRect(x + 23, y + 7, 4, 10, ink); // "!"
        display.fillRect(x + 23, y + 19, 4, 4, ink);
    }
    else if (state == BATTERY_CHARGING)
    {
        // Lightning bolt, as two triangles plus the middle.
        const int16_t p[6][2] = {{28, 5}, {17, 17}, {25, 17}, {21, 26}, {33, 13}, {25, 13}};
        display.fillTriangle(x + p[0][0], y + p[0][1], x + p[1][0], y + p[1][1], x + p[2][0], y + p[2][1], ink);
        display.fillTriangle(x + p[0][0], y + p[0][1], x + p[2][0], y + p[2][1], x + p[5][0], y + p[5][1], ink);
        display.fillTriangle(x + p[3][0], y + p[3][1], x + p[4][0], y + p[4][1], x + p[5][0], y + p[5][1], ink);
        display.fillTriangle(x + p[3][0], y + p[3][1], x + p[2][0], y + p[2][1], x + p[5][0], y + p[5][1], ink);
    }
}

void batteryPrintStatus()
{
    if (!present)
    {
        Serial.println("Battery: no fuel gauge");
        return;
    }
    display.i2cLock();
    int soc = display.battery.soc(), mv = display.battery.voltage(), ma = display.battery.current(AVG);
    display.i2cUnlock();
    static const char *const NAMES[] = {"none", "charging", "low", "1/4", "2/4", "3/4", "4/4"};
    Serial.printf("Battery: %d %%, %d mV, %d mA, icon %s\n", soc, mv, ma, NAMES[icon]);
}

// (see tap_test.h)
//
// In each part the user taps ten times and waits for the next page. Nothing is drawn meanwhile: the panel
// may disturb the touch screen. The parts that need the controller started anew come last.

#include "app.h"
#include "battery.h"
#include "pixel.h"
#include "power.h"
#include "tap_test.h"
#include "touch_catch.h"
#include "touch_restart.h"

#include <Preferences.h>

struct Part
{
    const char *name;
    bool light, ask, restart; // ask: reads the controller all the time, not just when it signals
};
static const Part PARTS[] = {{"as it is", true, false, false},
                             {"light off", false, false, false},
                             {"asked all the time", true, true, false},
                             {"restarted", true, false, true},
                             {"restarted, light off", false, false, false}};
static const int COUNT = sizeof(PARTS) / sizeof(PARTS[0]), TAPS = 10;
static const unsigned long PART_MS = 15000, CABLE_WAIT_MS = 5 * 60000UL, RESULT_MS = 5 * 60000UL;
static const uint8_t LIGHT = 45;

struct TapResult
{
    uint8_t version, taps[COUNT], silent[COUNT]; // silent: found by asking, without a signal
    uint8_t battery[COUNT], restarted;
    int16_t milliamps[COUNT];
};
static const uint8_t VERSION = 1;

static bool aborted()
{
    bool stop = false;
    while (Serial.available())
    {
        const char c = Serial.read();
        stop = stop || c == 'x' || c == 'X';
    }
    return stop;
}

static void page(const char *title, const char *line1, const char *line2, bool full)
{
    display.clearDisplay();
    pxPrint(PX_TITLE, title, 300, 150, 3);
    pxPrint(PX_LABEL, line1, 300, 230, 3);
    pxPrint(PX_LABEL, line2, 300, 280, 3);
    display.drawRect(150, 330, 300, 200, BLACK);
    if (full)
        display.display();
    else
        display.partialUpdate(false, false);
}

// Waits, and goes on measuring the battery (that's how it knows about the cable). False: x was sent.
static bool waitFor(unsigned long ms, bool untilBattery)
{
    for (const unsigned long from = millis(); millis() - from < ms; delay(20))
    {
        batteryDrainTick();
        if (aborted())
            return false;
        if (untilBattery && powerOnBattery())
            return true;
    }
    return !untilBattery;
}

static void countTaps(const Part &p, uint8_t *taps, uint8_t *silent)
{
    uint16_t x[2], y[2];
    display.touchscreen.getData(x, y); // what's left from before
    bool down = false;
    unsigned long lastReport = 0, askedAt = 0;
    for (const unsigned long from = millis(); millis() - from < PART_MS; delay(2))
    {
        bool signal = display.touchscreen.available();
#if __has_include(<esp_sleep.h>)
        signal = signal || digitalRead(TOUCHSCREEN_INT) == LOW;
#endif
        if (!signal && !(p.ask && millis() - askedAt >= 30))
            continue;
        askedAt = millis();
        const int n = display.touchscreen.getData(x, y);
        if (n && x[0] == 599 && y[0] == 0) // nothing to report
            continue;
        if (down && millis() - lastReport > 1000) // its end was missed
            down = false;
        lastReport = millis();
        if (n && !down)
        {
            ++*taps;
            *silent += !signal;
        }
        down = n;
    }
}

void runTapTest()
{
    TapResult r = {};
    r.version = VERSION;
    Serial.println("Tap test: pull the cable to start (send x to abort)");
    display.frontlight.setState(true);
    display.frontlight.setBrightness(LIGHT);
    page("Tap test", "Pull the cable now.", "Then hold it as usual.", true);
    bool go = waitFor(CABLE_WAIT_MS, true) && waitFor(4000, false);
    for (int i = 0; go && i < COUNT; i++)
    {
        const Part &p = PARTS[i];
        char title[16];
        snprintf(title, sizeof(title), "%d of %d", i + 1, COUNT);
        display.frontlight.setState(p.light);
        page(title, "Tap 10 times in the box,", "then wait.", i == 0);
        if (p.restart)
            r.restarted = touchRestart();
        batteryDrainTick();
        r.battery[i] = powerOnBattery();
        r.milliamps[i] = batteryLastMa();
        countTaps(p, &r.taps[i], &r.silent[i]);
        go = !aborted();
    }
    display.frontlight.setState(true);
    if (go)
    {
        Preferences store;
        store.begin("wakietaps", false);
        store.putBytes("result", &r, sizeof(r));
        store.end();
        display.clearDisplay();
        pxPrint(PX_TITLE, "Done! Plug it in.", 300, 120, 3);
        for (int i = 0; i < COUNT; i++)
        {
            char line[48];
            snprintf(line, sizeof(line), "%d: %d of %d", i + 1, r.taps[i], TAPS);
            pxPrint(PX_LABEL, line, 300, 200 + i * 50, 3);
        }
        display.display();
        tapTestPrint();
        for (const unsigned long from = millis(); millis() - from < RESULT_MS && powerOnBattery(); delay(20))
            batteryDrainTick();
    }
    else
        Serial.println("Tap test: not finished");
    display.frontlight.setState(false);
    dropCaughtTaps();
}

void tapTestPrint()
{
    TapResult r = {};
    Preferences store;
    store.begin("wakietaps", true);
    const bool any = store.getBytes("result", &r, sizeof(r)) == sizeof(r) && r.version == VERSION;
    store.end();
    if (!any)
    {
        Serial.println("Tap test: no result");
        return;
    }
    Serial.printf("Tap test, of %d taps each%s:\n", TAPS, r.restarted ? "" : " (THE CONTROLLER DIDN'T RESTART)");
    for (int i = 0; i < COUNT; i++)
        Serial.printf("  %-22s %2d (%d without a signal), %s, %d mA\n", PARTS[i].name, r.taps[i], r.silent[i],
                      r.battery[i] ? "on battery" : "CABLE IN", r.milliamps[i]);
}

// The cable (see plug.h).
//
// The USB chip (CH340C) gets its power from the cable alone. Its line to the processor, serial input, rests
// high while it has power. With the pin pulled down it's low when it has none.

#include "app.h"
#include "plug.h"
#include "power.h"
#include "screens.h"

static const Step IN[] = {{784, 90}, {0, 35}, {659, 45}, {0, 25}, {1047, 150}};
static const Step OUT[] = {{1047, 90}, {0, 35}, {1175, 45}, {0, 25}, {698, 170}};
static const unsigned long SURE_MS = 100; // the plug scrapes, and serial input is low for a moment, too

static bool in = true;
static unsigned long differsSince = 0; // 0: it doesn't
static struct
{
    unsigned long at;
    bool in, battery;
} seen[8]; // for "Q plug": without the cable there's no serial
static int seenCount = 0;

static void play(bool cable)
{
    if (cable)
        audioPlay(IN, sizeof(IN) / sizeof(*IN), false);
    else
        audioPlay(OUT, sizeof(OUT) / sizeof(*OUT), false);
}

static void changed()
{
    seen[seenCount++ % 8] = {millis(), in, powerOnBattery()};
    Serial.printf("Cable: %s\n", in ? "in" : "out");
    if (!showActive() && !thereminActive() && !audioBusy() && screen != SCR_GIFT) // (in its box it's a secret)
        play(in);
}

#if __has_include(<esp_sleep.h>)
#include <driver/gpio.h>
#include <esp_sleep.h>

static const gpio_num_t PIN = GPIO_NUM_3; // serial input

static bool cable()
{
    return gpio_get_level(PIN);
}

void plugBegin()
{
    gpio_set_pull_mode(PIN, GPIO_PULLDOWN_ONLY);
    delay(2);
    in = cable();
}

void plugBeforeNap()
{
    if (cable())
        return; // it would wake at once
    gpio_wakeup_enable(PIN, GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
}

void plugAfterNap()
{
    gpio_wakeup_disable(PIN);
}
#else
static bool cable() // the simulator always has one
{
    return true;
}
void plugBegin() {}
void plugBeforeNap() {}
void plugAfterNap() {}
#endif

bool plugChanging()
{
    return cable() != in;
}

void plugTick()
{
    if (!plugChanging())
    {
        differsSince = 0;
        return;
    }
    if (!differsSince)
        differsSince = max(millis(), 1UL);
    if (millis() - differsSince < SURE_MS)
        return;
    differsSince = 0;
    in = !in;
    changed();
}

void plugCommand(const char *arg)
{
    while (*arg == ' ')
        arg++;
    if (!strncasecmp(arg, "in", 2) || !strncasecmp(arg, "out", 3)) // to hear it
        play(tolower(*arg) == 'i');
    Serial.printf("Cable: %s now, changed %d times\n", in ? "in" : "out", seenCount);
    for (int i = max(0, seenCount - 8); i < seenCount; i++)
        Serial.printf("  %lu s ago: %s (the gauge still said %s)\n", (millis() - seen[i % 8].at) / 1000, seen[i % 8].in ? "in" : "out",
                      seen[i % 8].battery ? "battery" : "cable");
}

// (see touch_log.h)

#include "app.h"
#include "touch_log.h"

#include <mutex>

struct Noted
{
    uint32_t at;
    int16_t x, y;
    uint8_t what, screen;
};

static const int NOTES = 128;
static Noted *notes = nullptr;
static uint32_t noted = 0;
static std::mutex lock;

void touchNote(TouchNote what, int x, int y)
{
    std::lock_guard<std::mutex> hold(lock);
    if (!notes && !(notes = (Noted *)calloc(NOTES, sizeof(Noted))))
        return;
    notes[noted++ % NOTES] = {(uint32_t)millis(), (int16_t)x, (int16_t)y, (uint8_t)what, (uint8_t)screen};
}

void touchLogPrint()
{
    static const char *const NAMES[NOTE_COUNT] = {"down", "up", "down, on no button", "down, too soon after a page change",
                                                  "nothing to report", "signal missed, line low", "ended a nap",
                                                  "KNOCK without a finger", "CABLE OUT", "CABLE IN",
                                                  "touch controller restarted"};
    std::lock_guard<std::mutex> hold(lock);
    const uint32_t from = noted > (uint32_t)NOTES ? noted - NOTES : 0;
    Serial.printf("Touches: %lu notes, now [%lu]\n", (unsigned long)(noted - from), millis());
    for (uint32_t i = from; i < noted; i++)
    {
        const Noted &n = notes[i % NOTES];
        Serial.printf("  [%lu] screen %d: %s", (unsigned long)n.at, n.screen, NAMES[n.what]);
        if (n.x >= 0)
            Serial.printf(" at %d,%d", n.x, n.y);
        Serial.println();
    }
    noted = 0;
}

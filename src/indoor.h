// The air inside: the board's BME688. Temperature, humidity and pressure are read when a screen
// that shows them opens. The gas sensor needs its heater on for seconds, so only the recording
// uses it (airlog.cpp). How good the air is needs a baseline learned over time: not yet.
#pragma once

#include <stdint.h>

struct IndoorAir
{
    float temperature; // C, as the sensor says: the board warms it (offset not measured yet)
    float humidity;    // %
    float pressure;    // hPa
};
// The latest reading, taken again if it's older than maxAgeMs (about 0.1 s). False: no sensor.
bool indoorRead(IndoorAir *out, unsigned long maxAgeMs);
void indoorPrint(); // serial "Q air"

// Gas readings one after the other, in the background: about 2.2 s each. The heater has to find
// its level first, so one on its own is no good.
struct GasReading
{
    IndoorAir air; // from just before the heater; only the first one's temperature isn't affected by it
    float ohm;     // lower with more in the air, but it also shifts with humidity and age
    bool stable;   // the heater got hot enough
};
enum GasState : uint8_t
{
    GAS_WAIT,
    GAS_READY, // one more reading, and the next has begun
    GAS_FAILED, // no answer, or indoorRead() came in between: it's over
};
bool gasBegin();
GasState gasPoll(GasReading *out);
void gasEnd();

// The air inside: the board's BME688. Temperature, humidity and pressure are read when a screen
// that shows them opens. How good the air is needs the gas sensor and a baseline learned over
// time: not yet.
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

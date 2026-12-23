// Battery indicator for the clock's top bar (design Update 6), read from the
// 4TEMPERA's BQ27441 fuel gauge.
#pragma once

#include <stdint.h>

enum BatteryIcon : uint8_t
{
    BATTERY_NONE,     // no battery: no icon
    BATTERY_PLUGGED,  // on USB, charging or full: no icon
    BATTERY_LOW,      // <= 10 %: an empty body with "!"
    BATTERY_1,        // 1-25 %: one segment
    BATTERY_2,
    BATTERY_3,
    BATTERY_4, // 76-100 %
};

void batteryBegin();
// Reads the gauge once a minute, and when USB is plugged in or out; true when the icon changed.
bool batteryPoll();
BatteryIcon batteryIcon();
// Draws the 56x30 icon with its top-left at (x, y); nothing for
// BATTERY_NONE and BATTERY_PLUGGED.
void drawBatteryIcon(int16_t x, int16_t y, BatteryIcon icon, uint16_t ink, uint16_t paper);
// For the serial status: percent, millivolts, average milliamps (+ = charging).
void batteryPrintStatus();
// Measuring the drain on battery (developer, serial "Q batt"): from loop().
void batteryDrainTick();
void batteryDrainPrint(bool clear);
// The gauge's average current at the last drain sample (every 2 s): negative
// on battery, 0 before the first reading or without a cell.
int batteryLastMa();

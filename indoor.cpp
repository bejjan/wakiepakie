#include "indoor.h"

#include "app.h"

static IndoorAir air;
static bool have = false;
static unsigned long readAt = 0;

#ifdef WAKIE_SIM
static bool read()
{
    air = {21.4f, 38, 1013};
    return true;
}
#else
static bool good(const IndoorAir &a) // what the sensor can measure
{
    return a.pressure > 300 && a.pressure < 1100;
}

static bool read()
{
    static const uint8_t CTRL_GAS_1 = 0x71;
    auto &sensor = display.bme688;
    bme68xData d = {};
    display.i2cLock();
    display.wakePeripheral(INKPLATE_BME688);
    sensor.writeReg(CTRL_GAS_1, 0); // no gas reading, so no heater
    sensor.setOpMode(BME68X_FORCED_MODE);
    delay(sensor.getMeasDur(BME68X_FORCED_MODE) / 1000 + 1);
    if (sensor.fetchData())
        sensor.getData(d);
    display.sleepPeripheral(INKPLATE_BME688);
    display.i2cUnlock();
    IndoorAir a = {d.temperature, d.humidity, d.pressure / 100.0f};
    if (!good(a))
        return false;
    air = a;
    return true;
}

#endif

bool indoorRead(IndoorAir *out, unsigned long maxAgeMs)
{
    if (!have || !maxAgeMs || millis() - readAt > maxAgeMs)
    {
        have = read();
        readAt = millis();
    }
    *out = air;
    return have;
}

void indoorPrint()
{
    IndoorAir a;
    if (indoorRead(&a, 0))
        Serial.printf("Air: %.1f C, %.0f %%, %.0f hPa\n", a.temperature, a.humidity, a.pressure);
    else
        Serial.println("Air: no answer from the sensor");
}

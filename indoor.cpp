#include "indoor.h"

#include "app.h"

static IndoorAir air;
static bool have = false;
static unsigned long readAt = 0;

static const uint16_t HEATER_C = 320, HEATER_MS = 2000; // the library's own 150 ms never got it hot
static bool heating = false;
static unsigned long readyAt = 0;

#ifdef WAKIE_SIM
static bool read()
{
    air = {21.4f, 38, 1013};
    return true;
}
bool gasBegin()
{
    readyAt = millis() + 200;
    return heating = true;
}
static bool gasFetch(GasReading *out)
{
    static float ohm = 40000;
    *out = {{21.4f, 38, 1013}, ohm += 1000, true};
    readyAt = millis() + 200;
    return true;
}
void gasEnd()
{
    heating = false;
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

static void gasStart()
{
    auto &sensor = display.bme688;
    sensor.setOpMode(BME68X_FORCED_MODE);
    readyAt = millis() + sensor.getMeasDur(BME68X_FORCED_MODE) / 1000 + HEATER_MS + 20;
}

bool gasBegin()
{
    display.i2cLock();
    display.wakePeripheral(INKPLATE_BME688);
    display.bme688.setHeaterProf(HEATER_C, HEATER_MS);
    bool ok = display.bme688.checkStatus() == 0;
    if (ok)
        gasStart();
    display.i2cUnlock();
    return heating = ok;
}

static bool gasFetch(GasReading *out)
{
    auto &sensor = display.bme688;
    bme68xData d = {};
    display.i2cLock();
    if (sensor.fetchData())
        sensor.getData(d);
    gasStart();
    display.i2cUnlock();
    const uint8_t STABLE = BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK;
    *out = {{d.temperature, d.humidity, d.pressure / 100.0f}, d.gas_resistance, (d.status & STABLE) == STABLE};
    return good(out->air);
}

void gasEnd()
{
    if (!heating)
        return;
    heating = false;
    display.i2cLock();
    display.bme688.setOpMode(BME68X_SLEEP_MODE);
    display.i2cUnlock();
}
#endif

GasState gasPoll(GasReading *out)
{
    if (!heating)
        return GAS_FAILED;
    if ((long)(millis() - readyAt) < 0)
        return GAS_WAIT;
    if (gasFetch(out))
        return GAS_READY;
    gasEnd();
    return GAS_FAILED;
}

bool indoorRead(IndoorAir *out, unsigned long maxAgeMs)
{
    if (!have || !maxAgeMs || millis() - readAt > maxAgeMs)
    {
        gasEnd(); // the sensor starts over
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

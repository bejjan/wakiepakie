// Host stand-in for the Soldered Inkplate 4TEMPERA library (InkplateLibrary
// 11.2.2): the drawing is the library's own Adafruit_GFX, into a 600x600
// buffer that the simulator window shows; the peripherals are fakes with the
// same member names (rtc, battery, touchscreen, frontlight, buzzer, ...).
#pragma once

#include "Arduino.h"
#include "Adafruit_GFX.h" // from the installed InkplateLibrary (see sim/Makefile)

#define E_INK_WIDTH 600
#define E_INK_HEIGHT 600
#define BLACK 1
#define WHITE 0
#define INKPLATE_1BIT 0
#define INKPLATE_3BIT 1

#define INKPLATE_FUEL_GAUGE 0x1
#define INKPLATE_ACCELEROMETER 0x2
#define INKPLATE_BME688 0x4
#define INKPLATE_APDS9960 0x8
#define INKPLATE_BUZZER 0x10
#define INKPLATE_PERIPHERAL_ALL 0x1F
#define BUZZ_EN 12

// SparkFun BQ27441 parameter enums, as the library has them.
enum current_measure
{
    AVG,
    STBY,
    MAX_CURRENT, // "MAX" in the library; renamed so it can't clash with a MAX() macro
};
enum capacity_measure
{
    REMAIN,
    FULL,
    AVAIL,
    AVAIL_FULL,
    REMAIN_F,
    REMAIN_UF,
    FULL_F,
    FULL_UF,
    DESIGN,
};
enum soc_measure
{
    FILTERED,
    UNFILTERED,
};

// RTC: the Mac's local clock plus an offset (serial 'T', the clock pages).
class SimRtc
{
  public:
    void setTime(uint8_t hour, uint8_t minute, uint8_t sec, bool isPM = false);
    void setDate(uint8_t weekday, uint8_t day, uint8_t month, uint16_t yr);
    void setEpoch(uint32_t epoch);
    uint32_t getEpoch();
    void getRtcData();
    bool isSet() { return true; }
    void reset();
    uint8_t getSecond() { return sec_; }
    uint8_t getMinute() { return min_; }
    uint8_t getHour() { return hour_; }
    uint8_t getDay() { return day_; }
    uint8_t getWeekday() { return wday_; }
    uint8_t getMonth() { return month_; }
    uint16_t getYear() { return year_; }
    bool isPM() { return hour_ >= 12; }
    // Alarms and timers are accepted and ignored.
    void setAlarm(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {}
    void setAlarmEpoch(uint32_t, uint8_t) {}
    void enableAlarm() {}
    bool checkAlarmFlag() { return false; }
    void clearAlarmFlag() {}
    bool checkTimerFlag() { return false; }
    void clearTimerFlag() {}
    void disableTimer() {}
    void setInternalCapacitor(bool) {}
    void setClockOffset(bool, int) {}

  private:
    uint8_t sec_ = 0, min_ = 0, hour_ = 0, day_ = 1, wday_ = 0, month_ = 1;
    uint16_t year_ = 2026;
};

// Fuel gauge: a battery at 80 %, not charging (override with WAKIE_SIM_BATTERY=<percent>,
// or "charging" / "none").
class SimBattery
{
  public:
    bool begin();
    bool setCapacity(uint16_t mah)
    {
        capacity_ = mah;
        return true;
    }
    uint16_t capacity(capacity_measure type = REMAIN);
    uint16_t soc(soc_measure type = FILTERED);
    uint16_t voltage();
    int16_t current(current_measure type = AVG);
    int16_t power() { return 0; }
    uint8_t soh() { return 100; }
    int16_t temperature() { return 2500; }

  private:
    uint16_t capacity_ = 0;
};

class SimTouch
{
  public:
    bool init(uint8_t pwrState) { return true; }
    bool available();
    uint8_t getData(uint16_t *xPos, uint16_t *yPos, uint8_t *z = nullptr);
    bool inArea(int16_t x1, int16_t y1, int16_t w, int16_t h);
    void shutdown() {}
};

// The motion sensor, from the Mac's (sim/src/motion.cpp): what the sketch uses of SparkFun's LSM6DS3.
enum status_t
{
    IMU_SUCCESS,
    IMU_HW_ERROR
};
const uint8_t LSM6DS3_ACC_GYRO_OUTX_L_G = 0x22;
const uint8_t INT1_LSM = 0; // on the expander
#ifndef FALLING
#define FALLING 2
#endif

class SimImu
{
  public:
    struct SensorSettings
    {
        uint8_t gyroEnabled = 1, accelEnabled = 1;
        uint16_t gyroRange = 2000, gyroSampleRate = 416, accelRange = 16, accelSampleRate = 416, accelBandWidth = 100;
    } settings;
    status_t begin(SensorSettings *s);
    status_t readRegister(uint8_t *out, uint8_t reg);
    status_t writeRegister(uint8_t reg, uint8_t value);
    status_t readRegisterRegion(uint8_t *out, uint8_t reg, uint8_t size);
    float calcGyro(int16_t v) { return v * 4.375f * (settings.gyroRange / 125) / 1000; }
    float calcAccel(int16_t v) { return v * 0.061f * (settings.accelRange >> 1) / 1000; }
    float readFloatAccelX() { return accel(0); }
    float readFloatAccelY() { return accel(1); }
    float readFloatAccelZ() { return accel(2); }

  private:
    float accel(int axis);
    uint8_t regs_[128] = {};
    int range_ = 16; // g
};

class SimFrontlight
{
  public:
    void begin() {}
    void setState(bool on);
    void setBrightness(uint8_t v); // 0-63
};

class SimDigipot
{
  public:
    void setWiperValue(uint8_t v);
    uint8_t getWiperValue();
};

class SimBuzzer
{
  public:
    void init() {}
    void beep(uint32_t length, int freq);
    void beep(uint32_t length);
    void beepOn(int freq);
    void beepOn();
    void beepOff();
    SimDigipot digipot;
};

class SimExpander
{
  public:
    void pinMode(uint8_t pin, uint8_t mode) {}
    void digitalWrite(uint8_t pin, uint8_t state);
    uint8_t digitalRead(uint8_t pin) { return 0; }
    void setIntPin(uint8_t pin, uint8_t mode) {}
    void removeIntPin(uint8_t pin) {}
};

class Inkplate : public Adafruit_GFX
{
  public:
    Inkplate(uint8_t mode = INKPLATE_1BIT);
    void begin();
    void drawPixel(int16_t x, int16_t y, uint16_t color) override;

    // Sends the frame buffer to the (simulated) panel.
    void display(bool leaveOn = false);
    uint32_t partialUpdate(bool forced = false, bool leaveOn = false);
    // (Not in the library.) A full refresh as a circle: what ripple.cpp does on the clock.
    void circle(int x, int y, bool shrinks, int grow, int flash);
    void clearDisplay();
    void selectDisplayMode(uint8_t mode);
    uint8_t getDisplayMode() { return mode_; }
    void setFullUpdateThreshold(uint16_t n) {}
    void einkOn() {}
    void einkOff();
    void preloadScreen() {}
    void setPanelDeepSleep(bool) {}

    // Shapes (the library's Shapes class).
    void drawElipse(int rx, int ry, int xc, int yc, int c);
    void fillElipse(int rx, int ry, int xc, int yc, int c);
    void drawThickLine(int x1, int y1, int x2, int y2, int color, float thickness);

    void i2cLock();
    void i2cUnlock();
    void spiLock() {}
    void spiUnlock() {}
    void displayLock() {}
    void displayUnlock() {}
    void wakePeripheral(uint8_t peripheral) {}
    void sleepPeripheral(uint8_t peripheral) {}
    double readBattery() { return 3.9; }
    int8_t readTemperature() { return 21; }

    SimRtc rtc;
    SimBattery battery;
    SimTouch touchscreen;
    SimFrontlight frontlight;
    SimBuzzer buzzer;
    SimExpander expander1, expander2;
    SimImu lsm6ds3;

    // The frame buffer, one byte per pixel: 0 black .. 7 white (3-bit levels;
    // 1-bit mode uses only 0 and 7). The firmware's framedump reads it.
    uint8_t *frameBuffer() { return buf_; }

  private:
    uint8_t mode_;
    uint8_t buf_[E_INK_WIDTH * E_INK_HEIGHT];
};

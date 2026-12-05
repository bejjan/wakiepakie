// Host stand-in for the ESP32 Arduino core: just what the sketch uses.
// Time, Serial (stdin/stdout), String, the ESP object and a few FreeRTOS calls.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#include "Print.h"
#include "WString.h"
#include "pgmspace.h"

using std::max;
using std::min;

typedef uint8_t byte;
typedef bool boolean;
typedef uint16_t word;

#define HIGH 1
#define LOW 0
#define INPUT 0x01
#define OUTPUT 0x03
#define INPUT_PULLUP 0x05

#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif
#define HALF_PI 1.5707963267948966192313216916398
#define TWO_PI 6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105

#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x) ((x) * (x))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))

#define IRAM_ATTR
#define RTC_DATA_ATTR

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
void yield();

long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);
long map(long x, long inMin, long inMax, long outMin, long outMax);

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);

// ---- Serial: stdin in, stdout out ---------------------------------------------

class HardwareSerial : public Print
{
  public:
    void begin(unsigned long baud, ...) {}
    void end() {}
    int available();
    int read();
    int peek();
    void flush() override;
    void setTimeout(unsigned long) {}
    size_t write(uint8_t c) override;
    size_t write(const uint8_t *buf, size_t size) override;
    using Print::write;
    operator bool() const { return true; }
};

extern HardwareSerial Serial;

// ---- ESP ----------------------------------------------------------------------

class EspClass
{
  public:
    const char *getChipModel() { return "host simulator"; }
    uint8_t getChipRevision() { return 0; }
    uint8_t getChipCores() { return 2; }
    uint32_t getCpuFreqMHz() { return 240; }
    uint32_t getFlashChipSize() { return 16u * 1024 * 1024; }
    uint32_t getSketchSize() { return 1500u * 1024; }
    uint32_t getFreeSketchSpace() { return 1900u * 1024; }
    uint32_t getHeapSize() { return 320u * 1024; }
    uint32_t getFreeHeap() { return 200u * 1024; }
    uint32_t getMinFreeHeap() { return 180u * 1024; }
    uint32_t getPsramSize() { return 8u * 1024 * 1024; }
    uint32_t getFreePsram() { return 7u * 1024 * 1024; }
    uint64_t getEfuseMac() { return 0x0000DEADBEEF0000ull; }
    // Starts the simulator over (re-executes it), like a reboot.
    [[noreturn]] void restart();
};

extern EspClass ESP;

// ---- FreeRTOS -------------------------------------------------------------------

typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef int BaseType_t;
typedef void (*TaskFunction_t)(void *);
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms)) // 1 kHz tick, as on the ESP32
#define portTICK_PERIOD_MS 1
#define pdTRUE 1
#define pdFALSE 0
#define pdPASS 1

struct portMUX_TYPE
{
    std::recursive_mutex m;
};
#define portMUX_INITIALIZER_UNLOCKED {}
#define portENTER_CRITICAL(mux) (mux)->m.lock()
#define portEXIT_CRITICAL(mux) (mux)->m.unlock()
#define portENTER_CRITICAL_ISR(mux) (mux)->m.lock()
#define portEXIT_CRITICAL_ISR(mux) (mux)->m.unlock()

void vTaskDelay(TickType_t ticks);
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t stack, void *arg,
                                   unsigned priority, TaskHandle_t *handle, int core);
BaseType_t xTaskCreate(TaskFunction_t fn, const char *name, uint32_t stack, void *arg, unsigned priority,
                       TaskHandle_t *handle);
TickType_t xTaskGetTickCount();

// The sketch's entry points.
void setup();
void loop();

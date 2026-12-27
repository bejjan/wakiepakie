// The clock's motion sensor (an LSM6DS3), with the Mac's own behind it: MacBooks with Apple silicon have an
// accelerometer and a gyro. What counts as a shake, a swing or a lift is the sketch's own code.
//
// macOS has no API for them on a Mac. They are HID devices (usage page 0xFF00, usage 3 and 9) that send
// 22 bytes at a time, once their driver has been told to: three 32-bit numbers from byte 6, in 1/65536 g
// or degrees a second. An update of macOS may change that; then the clock just stands still, as it
// does on a Mac without them.

#include "Inkplate.h"
#include "sim.h"

#include <IOKit/IOKitLib.h>
#include <IOKit/hid/IOHIDLib.h>

#include <chrono>
#include <cmath>
#include <csignal>
#include <cstring>
#include <mutex>
#include <thread>
#include <unistd.h>

namespace sim
{
std::atomic<bool> useMotion{false};

static const int ACCEL = 3, GYRO = 9; // HID usages
static const int EVERY_US = 10000;

static const int SHAKE_MS = 2600; // shakeIt(): enough swings to turn the alarm off

static std::mutex lock;
static float turning[3] = {0, 0, 0}, moving[3] = {0, 0, 1}; // degrees a second; g, up is 1
static bool fresh = true;                                   // since the sketch asked last, at that pace
static std::chrono::steady_clock::time_point pretendUntil;  // shakeIt()
static std::atomic<bool> switchedOn{false};
static volatile sig_atomic_t interrupted = 0;

// The chip's wake-up: a high-pass filter, so that gravity doesn't count.
static float slow[3] = {0, 0, 1};
static bool woke = false;
static int threshold = 2; // of 2 g / 64

static void sample(int usage, const float v[3]) // (locked)
{
    if (usage == GYRO)
    {
        memcpy(turning, v, sizeof(turning));
        return;
    }
    memcpy(moving, v, sizeof(moving));
    static int looks = 0;
    if (++looks % 8) // the chip looks 13 times a second while it waits for that
        return;
    fresh = true;
    for (int i = 0; i < 3; i++)
    {
        slow[i] += (moving[i] - slow[i]) * 0.45f;
        if (fabsf(moving[i] - slow[i]) > (threshold + 1) * 2 / 64.0f)
            woke = true;
    }
}

static void report(void *usage, IOReturn, void *, IOHIDReportType, uint32_t, uint8_t *bytes, CFIndex size)
{
    if (size < 18 || !useMotion)
        return;
    int32_t raw[3];
    memcpy(raw, bytes + 6, sizeof(raw));
    const int which = (int)(intptr_t)usage;
    float v[3];
    for (int i = 0; i < 3; i++)
        v[i] = raw[i] / 65536.0f * (which == ACCEL ? -1 : 1); // the Mac's says -1 g for up
    std::lock_guard<std::mutex> hold(lock);
    if (std::chrono::steady_clock::now() > pretendUntil)
        sample(which, v);
}

static int numberIn(io_service_t s, CFStringRef key)
{
    int n = -1;
    if (CFTypeRef v = IORegistryEntryCreateCFProperty(s, key, kCFAllocatorDefault, 0))
    {
        if (CFGetTypeID(v) == CFNumberGetTypeID())
            CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &n);
        CFRelease(v);
    }
    return n;
}

template <typename F> static void eachSensor(const char *service, F f)
{
    io_iterator_t all;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching(service), &all) != KERN_SUCCESS)
        return;
    while (io_service_t s = IOIteratorNext(all))
    {
        const int usage = numberIn(s, CFSTR("PrimaryUsage"));
        if (numberIn(s, CFSTR("PrimaryUsagePage")) == 0xFF00 && (usage == ACCEL || usage == GYRO))
            f(s, usage);
        IOObjectRelease(s);
    }
    IOObjectRelease(all);
}

static void switchSensors(bool on)
{
    switchedOn = on;
    eachSensor("AppleSPUHIDDriver", [on](io_service_t s, int) {
        const auto set = [s](CFStringRef key, int value) {
            CFNumberRef n = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &value);
            IORegistryEntrySetCFProperty(s, key, n);
            CFRelease(n);
        };
        set(CFSTR("SensorPropertyReportingState"), on);
        set(CFSTR("SensorPropertyPowerState"), on);
        set(CFSTR("ReportInterval"), on ? EVERY_US : 0);
    });
}

void motionStart()
{
    std::thread([] {
        static uint8_t bytes[2][64];
        int found = 0;
        eachSensor("AppleSPUHIDDevice", [&found](io_service_t s, int usage) {
            IOHIDDeviceRef d = found < 2 ? IOHIDDeviceCreate(kCFAllocatorDefault, s) : nullptr;
            if (!d || IOHIDDeviceOpen(d, kIOHIDOptionsTypeNone) != kIOReturnSuccess)
                return;
            IOHIDDeviceRegisterInputReportCallback(d, bytes[found++], sizeof(bytes[0]), report, (void *)(intptr_t)usage);
            IOHIDDeviceScheduleWithRunLoop(d, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
        });
        fprintf(stderr, "[sim] %s\n", found == 2 ? "shake the Mac to shake the clock" : "no motion sensor in this Mac: Shake (Cmd-K)");
        if (found < 2)
            return;
        for (int s : {SIGINT, SIGTERM, SIGHUP}) // Ctrl-C, or its Terminal tab closed: the sensor would stay on
            signal(s, [](int which) { interrupted = which; });
        for (;;) // turned on and off from the menu
        {
            if (interrupted)
            {
                motionStop();
                _exit(128 + interrupted);
            }
            if (useMotion != switchedOn)
                switchSensors(useMotion);
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.25, false);
        }
    }).detach();
}

bool motionWoke()
{
    std::lock_guard<std::mutex> hold(lock);
    return woke;
}

void motionStop()
{
    if (switchedOn)
        switchSensors(false);
}

void shakeIt()
{
    std::thread([] {
        using namespace std::chrono;
        const auto from = steady_clock::now();
        {
            std::lock_guard<std::mutex> hold(lock);
            pretendUntil = from + milliseconds(SHAKE_MS + 100);
        }
        float before[3];
        memcpy(before, moving, sizeof(before));
        for (int i = 0; i <= SHAKE_MS / 10; i++) // three times to and fro a second
        {
            const float at = i < SHAKE_MS / 10 ? sinf(i / 100.0f * 3 * 2 * (float)M_PI) : 0;
            const float turn[3] = {0, 0, 400 * at}, move[3] = {before[0] + 2.2f * at, before[1], before[2]};
            {
                std::lock_guard<std::mutex> hold(lock);
                sample(GYRO, turn), sample(ACCEL, move);
            }
            std::this_thread::sleep_until(from + milliseconds(10 * i));
        }
    }).detach();
}
} // namespace sim

// ---- The chip, as far as the sketch uses it ------------------------------------------------------

static const uint8_t WHO_AM_I_REG = 0x0F, CTRL1_XL_REG = 0x10, WAKE_UP_SRC_REG = 0x1B, STATUS = 0x1E, OUT_GYRO = 0x22, OUT_ACCEL = 0x28,
                     WAKE_UP_THS_REG = 0x5B;

status_t SimImu::begin(SensorSettings *s)
{
    range_ = s->accelRange;
    return IMU_SUCCESS;
}

status_t SimImu::readRegister(uint8_t *out, uint8_t reg)
{
    std::lock_guard<std::mutex> hold(sim::lock);
    switch (reg)
    {
    case WHO_AM_I_REG: *out = 0x69; break;
    case WAKE_UP_SRC_REG: *out = sim::woke ? 0x08 : 0, sim::woke = false; break;
    case STATUS: *out = sim::fresh ? 0x03 : 0; break;
    default: *out = regs_[reg & 0x7F]; break;
    }
    return IMU_SUCCESS;
}

status_t SimImu::writeRegister(uint8_t reg, uint8_t value)
{
    std::lock_guard<std::mutex> hold(sim::lock);
    regs_[reg & 0x7F] = value;
    if (reg == CTRL1_XL_REG)
    {
        static const uint8_t RANGE[] = {2, 16, 4, 8};
        range_ = RANGE[value >> 2 & 3];
    }
    if (reg == WAKE_UP_THS_REG)
        sim::threshold = value & 0x3F;
    return IMU_SUCCESS;
}

// The gyro's three numbers, and then the accelerometer's.
status_t SimImu::readRegisterRegion(uint8_t *out, uint8_t reg, uint8_t size)
{
    if ((reg != OUT_GYRO && reg != OUT_ACCEL) || reg + size > OUT_ACCEL + 6)
        return IMU_HW_ERROR;
    int16_t v[6];
    {
        std::lock_guard<std::mutex> hold(sim::lock);
        const auto raw = [](float x) { return (int16_t)lrintf(fmaxf(-32768, fminf(32767, x))); };
        for (int i = 0; i < 3; i++)
            v[i] = raw(sim::turning[i] / calcGyro(1)), v[i + 3] = raw(sim::moving[i] / (0.000061f * (range_ >> 1)));
        sim::fresh = false;
    }
    memcpy(out, (uint8_t *)v + (reg - OUT_GYRO), size);
    return IMU_SUCCESS;
}

float SimImu::accel(int axis)
{
    std::lock_guard<std::mutex> hold(sim::lock);
    return fmaxf(-range_, fminf(range_, sim::moving[axis]));
}

// The fake Inkplate: frame buffer, panel, RTC, fuel gauge, touch, frontlight, buzzer.

#include "Inkplate.h"
#include "sim.h"

#include <ctime>
#include <deque>
#include <mutex>

// ---- Panel ------------------------------------------------------------------------

namespace sim
{
std::atomic<bool> frontlightOn{false};
std::atomic<int> frontlightLevel{0};
std::atomic<bool> buzzerOn{false};
std::atomic<float> buzzerHz{1000.0f};
} // namespace sim

static std::recursive_mutex i2cMutex;

Inkplate::Inkplate(uint8_t mode) : Adafruit_GFX(E_INK_WIDTH, E_INK_HEIGHT), mode_(mode)
{
    memset(buf_, 7, sizeof(buf_));
}

void Inkplate::begin()
{
    clearDisplay();
}

void Inkplate::drawPixel(int16_t x, int16_t y, uint16_t color)
{
    if (x < 0 || y < 0 || x >= E_INK_WIDTH || y >= E_INK_HEIGHT)
        return;
    // 1-bit: BLACK (1) is ink, as in the library; 3-bit: 0 black .. 7 white.
    buf_[y * E_INK_WIDTH + x] = mode_ == INKPLATE_1BIT ? (color ? 0 : 7) : (uint8_t)(color & 7);
}

void Inkplate::display(bool leaveOn)
{
    sim::panelFull(buf_, leaveOn);
}

uint32_t Inkplate::partialUpdate(bool, bool leaveOn)
{
    sim::panelQuick(buf_, leaveOn);
    return 0;
}

void Inkplate::circle(int x, int y, bool shrinks, int grow, int flash)
{
    sim::panelCircle(buf_, x, y, shrinks, grow, flash);
}

void Inkplate::einkOff()
{
    sim::panelOff();
}

void Inkplate::clearDisplay()
{
    memset(buf_, 7, sizeof(buf_));
}

void Inkplate::selectDisplayMode(uint8_t mode)
{
    sim::workEnds(); // the page is ready
    mode_ = mode;
    clearDisplay();
}

void Inkplate::i2cLock()
{
    i2cMutex.lock();
}

void Inkplate::i2cUnlock()
{
    i2cMutex.unlock();
}

// Midpoint ellipse, as the library's Shapes::drawElipse (same argument order).
void Inkplate::drawElipse(int rx, int ry, int xc, int yc, int c)
{
    long x = 0, y = ry;
    long rx2 = (long)rx * rx, ry2 = (long)ry * ry;
    long dx = 0, dy = 2 * rx2 * y;
    double d1 = ry2 - rx2 * ry + 0.25 * rx2;
    auto plot4 = [&](long px, long py) {
        drawPixel(xc + px, yc + py, c);
        drawPixel(xc - px, yc + py, c);
        drawPixel(xc + px, yc - py, c);
        drawPixel(xc - px, yc - py, c);
    };
    while (dx < dy)
    {
        plot4(x, y);
        x++;
        dx += 2 * ry2;
        if (d1 < 0)
            d1 += dx + ry2;
        else
        {
            y--;
            dy -= 2 * rx2;
            d1 += dx - dy + ry2;
        }
    }
    double d2 = ry2 * (x + 0.5) * (x + 0.5) + rx2 * (double)(y - 1) * (y - 1) - (double)rx2 * ry2;
    while (y >= 0)
    {
        plot4(x, y);
        y--;
        dy -= 2 * rx2;
        if (d2 > 0)
            d2 += rx2 - dy;
        else
        {
            x++;
            dx += 2 * ry2;
            d2 += dx - dy + rx2;
        }
    }
}

void Inkplate::fillElipse(int rx, int ry, int xc, int yc, int c)
{
    for (int dy = -ry; dy <= ry; dy++)
    {
        double f = ry ? 1.0 - (double)dy * dy / ((double)ry * ry) : 1.0;
        int half = (int)lround(rx * sqrt(f < 0 ? 0 : f));
        drawFastHLine(xc - half, yc + dy, 2 * half + 1, c);
    }
}

void Inkplate::drawThickLine(int x1, int y1, int x2, int y2, int color, float thickness)
{
    float r = thickness / 2;
    float len = hypotf(x2 - x1, y2 - y1);
    int steps = (int)len + 1;
    for (int i = 0; i <= steps; i++)
    {
        float t = (float)i / steps;
        fillCircle((int16_t)lroundf(x1 + (x2 - x1) * t), (int16_t)lroundf(y1 + (y2 - y1) * t), (int16_t)r, color);
    }
}

// ---- RTC: local time with an offset -----------------------------------------------------

// Seconds added to the Mac's clock. Kept across ESP.restart() (the real RTC
// keeps running through a reboot), through the environment of the re-exec.
static long rtcOffset = getenv("WAKIE_SIM_RTC_OFFSET") ? atol(getenv("WAKIE_SIM_RTC_OFFSET")) : 0;

long simRtcOffset()
{
    return rtcOffset;
}

static time_t rtcNow()
{
    return time(nullptr) + rtcOffset;
}

static void rtcSetLocal(struct tm t)
{
    t.tm_isdst = -1;
    time_t want = mktime(&t);
    if (want != (time_t)-1)
        rtcOffset = (long)(want - time(nullptr));
}

void SimRtc::getRtcData()
{
    time_t now = rtcNow();
    struct tm t;
    localtime_r(&now, &t);
    sec_ = t.tm_sec, min_ = t.tm_min, hour_ = t.tm_hour;
    day_ = t.tm_mday, wday_ = t.tm_wday, month_ = t.tm_mon + 1, year_ = t.tm_year + 1900;
}

void SimRtc::setTime(uint8_t hour, uint8_t minute, uint8_t sec, bool)
{
    time_t now = rtcNow();
    struct tm t;
    localtime_r(&now, &t);
    t.tm_hour = hour, t.tm_min = minute, t.tm_sec = sec;
    rtcSetLocal(t);
}

void SimRtc::setDate(uint8_t, uint8_t day, uint8_t month, uint16_t yr)
{
    time_t now = rtcNow();
    struct tm t;
    localtime_r(&now, &t);
    t.tm_mday = day, t.tm_mon = month - 1, t.tm_year = yr - 1900;
    rtcSetLocal(t);
}

// The library's epoch is plain seconds since 1970 (no time zone).
void SimRtc::setEpoch(uint32_t epoch)
{
    rtcOffset = (long)((time_t)epoch - time(nullptr));
}

uint32_t SimRtc::getEpoch()
{
    return (uint32_t)rtcNow();
}

void SimRtc::reset()
{
    rtcOffset = 0;
}

// ---- Fuel gauge ------------------------------------------------------------------------

static int batteryPercent()
{
    const char *env = getenv("WAKIE_SIM_BATTERY");
    if (!env || !*env)
        return 80;
    if (strcmp(env, "none") == 0)
        return -1;
    if (strcmp(env, "charging") == 0)
        return -2;
    return constrain(atoi(env), 0, 100);
}

bool SimBattery::begin()
{
    return batteryPercent() != -1;
}

uint16_t SimBattery::capacity(capacity_measure type)
{
    if (type == DESIGN)
        return capacity_;
    int p = batteryPercent();
    return (uint16_t)(capacity_ * (p < 0 ? 60 : p) / 100);
}

uint16_t SimBattery::soc(soc_measure)
{
    int p = batteryPercent();
    return p == -2 ? 60 : p < 0 ? 0 : p;
}

uint16_t SimBattery::voltage()
{
    int p = batteryPercent();
    if (p == -1)
        return 0; // no cell
    if (p == -2)
        return 4100;
    return (uint16_t)(3500 + p * 7); // 3.5 V empty .. 4.2 V full, roughly
}

int16_t SimBattery::current(current_measure)
{
    return batteryPercent() == -2 ? 250 : -40;
}

// ---- Touch: a queue of mouse events, then the held position ------------------------------

namespace
{
struct TouchEventSim
{
    bool down, moved;
    int x, y;
};
std::mutex touchMutex;
std::deque<TouchEventSim> touchQueue;
bool touchHeld = false; // as far as the sketch has read
int touchX = 0, touchY = 0;
} // namespace

void sim::touchDown(int x, int y)
{
    std::lock_guard<std::mutex> lock(touchMutex);
    const bool moved = touchQueue.empty() ? touchHeld : touchQueue.back().down;
    // The clock's touch chip only knows where the finger is now: while the sketch is busy with the screen,
    // the places in between are lost.
    if (!touchQueue.empty() && touchQueue.back().down && touchQueue.back().moved)
        touchQueue.pop_back();
    touchQueue.push_back({true, moved, constrain(x, 0, W - 1), constrain(y, 0, H - 1)});
}

void sim::touchMove(int x, int y)
{
    touchDown(x, y);
}

void sim::touchUp()
{
    std::lock_guard<std::mutex> lock(touchMutex);
    touchQueue.push_back({false, false, 0, 0});
}

// Like the controller's interrupt line: active while a finger is down, and
// once more for the release.
bool SimTouch::available()
{
    std::lock_guard<std::mutex> lock(touchMutex);
    return !touchQueue.empty() || touchHeld;
}

uint8_t SimTouch::getData(uint16_t *xPos, uint16_t *yPos, uint8_t *z)
{
    std::lock_guard<std::mutex> lock(touchMutex);
    if (!touchQueue.empty())
    {
        TouchEventSim e = touchQueue.front();
        touchQueue.pop_front();
        touchHeld = e.down;
        if (e.down)
            touchX = e.x, touchY = e.y;
    }
    if (!touchHeld)
        return 0;
    xPos[0] = (uint16_t)touchX;
    yPos[0] = (uint16_t)touchY;
    if (z)
        z[0] = 50;
    return 1;
}

bool SimTouch::inArea(int16_t x1, int16_t y1, int16_t w, int16_t h)
{
    uint16_t x, y;
    if (!available() || getData(&x, &y) == 0)
        return false;
    return x >= x1 && x < x1 + w && y >= y1 && y < y1 + h;
}

// ---- Frontlight, buzzer --------------------------------------------------------------------

void SimFrontlight::setState(bool on)
{
    sim::frontlightOn = on;
}

void SimFrontlight::setBrightness(uint8_t v)
{
    sim::frontlightLevel = v > 63 ? 63 : v;
}

// The buzzer's pitch chip (MCP4018): setting -> frequency, from the curve
// measured in audio.cpp (1/f = A + B * setting).
static uint8_t wiper = 64;
static float wiperHz(uint8_t w)
{
    return 1.0f / (3.35703546e-4f + 9.90962401e-6f * w);
}

void SimDigipot::setWiperValue(uint8_t v)
{
    wiper = v & 0x7F;
    sim::buzzerHz = wiperHz(wiper);
}

uint8_t SimDigipot::getWiperValue()
{
    return wiper;
}

void SimBuzzer::beepOn(int freq)
{
    sim::buzzerHz = (float)freq;
    sim::buzzerOn = true;
}

void SimBuzzer::beepOn()
{
    sim::buzzerOn = true;
}

void SimBuzzer::beepOff()
{
    sim::buzzerOn = false;
}

void SimBuzzer::beep(uint32_t length, int freq)
{
    beepOn(freq);
    delay(length);
    beepOff();
}

void SimBuzzer::beep(uint32_t length)
{
    beepOn();
    delay(length);
    beepOff();
}

// The buzzer's enable line is on the IO expander (active low). On the real
// board it also powers the pitch chip, which then starts at the middle setting.
void SimExpander::digitalWrite(uint8_t pin, uint8_t state)
{
    if (pin != BUZZ_EN)
        return;
    bool on = state == LOW;
    if (on && !sim::buzzerOn)
    {
        wiper = 64;
        sim::buzzerHz = wiperHz(wiper);
    }
    sim::buzzerOn = on;
}

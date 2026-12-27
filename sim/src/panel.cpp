// The e-paper itself: what an update looks like while it's going on, how long it takes, and what it
// leaves behind.
//
// Every pixel has an ink level, and an update drives it towards black or white in short passes, as
// on the clock. A full refresh turns the whole panel black and white a few times and ends exactly on
// the picture. A quick update gives the pixels that change nine passes, which isn't quite enough: a
// few percent of what was there stays as a faint shadow until the next full refresh. The caller waits
// meanwhile, as the sketch does on the clock.
//
// The times are fitted to what the clocks print ("Pixel screen 59: quick update, 4429 cells, 21 + 239 ms",
// and "Q ripple").

#include "sim.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <thread>
#include <time.h>

namespace sim
{
std::atomic<bool> realPanel{false};

static const int N = W * H;
static const int GRAYS = 8, QUICK = 9; // passes
static const float DRIVEN = 0.29f;     // how much of the way a pixel goes in a pass: 0.71 ^ 9 is left after a quick update

static const double POWER_ON = 25, POWER_OFF = 40; // ms
static const double CLEAR_PASS = 10.9, GRAY_PASS = 18.2, CIRCLE_PASS = 15.3, QUICK_PASS = 15.5;
static const double PREPARE_QUICK = 35, PREPARE_FULL = 90, PREPARE_CIRCLE = 50; // the picture, for the panel
static const double PER_CELL = 0.0065; // what changed; a cell is 9 pixels
static const double SLOWER = 60;       // the ESP32 than a Mac, at drawing a page
static const double DRAWING_MOST = 400;

static std::mutex panelMutex;
static uint8_t panel[N];  // the picture it was sent last, 0-7
static uint8_t inkNow[N]; // what it looks like, 0-255
static uint32_t panelVersion = 1, inkVersion = 1;

static float ink[N]; // 0 black .. 1 white; only the sketch's thread uses it
static bool powered = false;

using Clock = std::chrono::steady_clock;
static Clock::time_point due; // when the pass that's going on is over

static void waitFor(double ms)
{
    due += std::chrono::microseconds((long)(ms * 1000));
    std::this_thread::sleep_until(due);
}

static void seen()
{
    std::lock_guard<std::mutex> lock(panelMutex);
    for (int i = 0; i < N; i++)
        inkNow[i] = (uint8_t)(ink[i] * 255 + 0.5f);
    inkVersion++;
}

static double busyMs() // how much this thread has computed
{
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static thread_local double workFrom = 0, worked = -1;
void workStarts() { workFrom = busyMs(), worked = -1; }
void workEnds()
{
    if (worked < 0)
        worked = busyMs() - workFrom;
}

// Before an update: the time the clock would have needed to draw the page.
static void begin(bool real, double prepare)
{
    due = Clock::now();
    if (!real)
        return;
    workEnds();
    waitFor(std::min(worked * SLOWER, DRAWING_MOST) + prepare);
    if (!powered)
        waitFor(POWER_ON);
    powered = true;
}

static void end(const uint8_t *frame, bool leaveOn)
{
    {
        std::lock_guard<std::mutex> lock(panelMutex);
        memcpy(panel, frame, N);
        panelVersion++;
    }
    seen();
    if (!leaveOn)
        panelOff();
    workStarts();
}

static void exactly(const uint8_t *frame)
{
    for (int i = 0; i < N; i++)
        ink[i] = frame[i] / 7.0f;
}

void panelOff()
{
    if (powered && realPanel)
        std::this_thread::sleep_for(std::chrono::microseconds((long)(POWER_OFF * 1000)));
    powered = false;
}

// A pass of a full refresh for one pixel. flash: how long black and white last each; rounds of them.
static inline void fullPass(float &v, uint8_t to, int pass, int flash, int rounds)
{
    const int FIRST_WHITE = 5, clearing = FIRST_WHITE + 2 * rounds * flash;
    if (pass < 0 || pass >= clearing + GRAYS)
        return; // it isn't its turn
    if (pass >= clearing)
        v += (to / 7.0f - v) / (clearing + GRAYS - pass);
    else
        v += ((pass >= FIRST_WHITE && (pass - FIRST_WHITE) / flash % 2 == 0 ? 0.0f : 1.0f) - v) * DRIVEN;
}

void panelFull(const uint8_t *frame, bool leaveOn)
{
    const bool real = realPanel;
    begin(real, PREPARE_FULL);
    if (real)
    {
        const int CLEARING = 5 + 4 * 15;
        for (int pass = 0; pass < CLEARING + GRAYS; pass++)
        {
            for (int i = 0; i < N; i++)
                fullPass(ink[i], frame[i], pass, 15, 2);
            seen();
            waitFor(pass < CLEARING ? CLEAR_PASS : GRAY_PASS);
        }
    }
    exactly(frame);
    end(frame, leaveOn);
}

// As rippleRefresh() in ripple.cpp: each place starts later the further out it is, or the other way round.
void panelCircle(const uint8_t *frame, int x, int y, bool shrinks, int grow, int flash)
{
    const bool real = realPanel;
    begin(real, PREPARE_CIRCLE);
    if (real)
    {
        static uint8_t late[N];
        const float furthest = hypotf(std::max(x, W - x), std::max(y, H - y));
        for (int i = 0; i < N; i++)
        {
            const int away = std::min((int)(hypotf(i % W - x, i / W - y) / furthest * (grow + 1)), grow);
            late[i] = shrinks ? grow - away : away;
        }
        for (int pass = 0; pass < 5 + 2 * flash + GRAYS + grow; pass++)
        {
            for (int i = 0; i < N; i++)
                fullPass(ink[i], frame[i], pass - late[i], flash, 1);
            seen();
            waitFor(CIRCLE_PASS);
        }
    }
    exactly(frame);
    end(frame, false);
}

void panelQuick(const uint8_t *frame, bool leaveOn)
{
    const bool real = realPanel;
    begin(real, PREPARE_QUICK);
    if (real)
    {
        static int changed[N];
        int count = 0;
        for (int i = 0; i < N; i++)
            if (frame[i] != panel[i])
                changed[count++] = i;
        waitFor(count / 9 * PER_CELL);
        for (int pass = 0; pass < QUICK; pass++)
        {
            for (int k = 0; k < count; k++)
                ink[changed[k]] += (frame[changed[k]] / 7.0f - ink[changed[k]]) * DRIVEN;
            seen();
            waitFor(QUICK_PASS);
        }
    }
    else
        exactly(frame);
    end(frame, leaveOn);
}

bool panelTake(uint8_t *out, uint32_t *version)
{
    std::lock_guard<std::mutex> lock(panelMutex);
    if (*version == panelVersion)
        return false;
    memcpy(out, panel, N);
    *version = panelVersion;
    return true;
}

bool inkTake(uint8_t *out, uint32_t *version)
{
    std::lock_guard<std::mutex> lock(panelMutex);
    if (*version == inkVersion)
        return false;
    memcpy(out, inkNow, N);
    *version = inkVersion;
    return true;
}
} // namespace sim

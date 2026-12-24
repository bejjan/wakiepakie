#include "timers.h"

#include "alarms.h"
#include "games.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "touch_catch.h"

// ---- The stopwatch ---------------------------------------------------------------------------

static const uint32_t WATCH_MAX = (99 * 60 + 59) * 1000UL; // all the digits there are
static const int LAPS_MAX = 99;

static bool watchRunning = false;
static uint32_t watchBefore = 0;           // ms counted before the latest start
static unsigned long watchStarted = 0;     // millis() then
static uint32_t lapFrom = 0;               // when the lap that's on began, on the watch
static int laps = 0;                       // done
static uint32_t lapTimes[4];               // of the latest four, the newest first
static uint32_t droppedLap = 0;            // the one the list lost to the lap added by stopping
static bool lapByStop = false;             // the newest lap ended with "Stopp": it goes on with "Starta"

static uint32_t watchMs()
{
    uint32_t ms = watchBefore + (watchRunning ? millis() - watchStarted : 0);
    return ms < WATCH_MAX ? ms : WATCH_MAX;
}

static void addLap(uint32_t now)
{
    droppedLap = lapTimes[3];
    for (int i = 3; i > 0; i--)
        lapTimes[i] = lapTimes[i - 1];
    lapTimes[0] = now - lapFrom;
    laps++;
}

static void stopWatch()
{
    watchBefore = watchMs();
    watchRunning = false;
    if (laps < LAPS_MAX)
        addLap(watchBefore), lapByStop = true;
}

static void startWatch()
{
    if (watchBefore >= WATCH_MAX)
        return;
    if (lapByStop) // that lap wasn't over
    {
        for (int i = 0; i < 3; i++)
            lapTimes[i] = lapTimes[i + 1];
        lapTimes[3] = droppedLap;
        laps--;
        lapByStop = false;
    }
    watchStarted = millis();
    watchRunning = true;
}

static void watchLeft() // "Varv" while it runs, "Nolla" when it has stopped
{
    if (watchRunning)
    {
        uint32_t now = watchMs();
        if (laps < LAPS_MAX - 1)
            addLap(now), lapFrom = now;
    }
    else
        watchBefore = lapFrom = 0, laps = 0, lapByStop = false;
}

void drawStopwatchPage(bool full)
{
    if (!pxBeginPlain())
        return;
    if (watchRunning)
        pxCounting();
    LapRow rows[4];
    int n = laps < 4 ? laps : 4;
    for (int i = 0; i < n; i++)
    {
        // Whole tenths, cut off like the seconds.
        uint32_t t = lapTimes[i] / 100;
        rows[i].number = laps - i;
        snprintf(rows[i].time, sizeof(rows[i].time), tr(S_STOPWATCH_LAP_TIME), (int)(t / 600), (int)(t / 10 % 60),
                 (int)(t % 10));
    }
    int s = watchMs() / 1000;
    pageStopwatch(s / 60, s % 60, watchRunning, !watchRunning && !watchBefore, rows, n);
    pxShow(full);
}

// ---- The timer ---------------------------------------------------------------------------------

enum TimerState : uint8_t
{
    TIMER_SET,
    TIMER_RUNNING,
    TIMER_PAUSED,
};
static const unsigned long RING_MS = 60000; // then it's quiet, and the screen goes home by itself

static TimerState timer = TIMER_SET;
static uint16_t timerSeconds = 5 * 60; // what it's set to
static uint32_t msLeft = 0;            // when paused, or at the latest start
static unsigned long timerFrom = 0, ringingSince = 0;

static const Step TIME_UP[] = {{2093, 90}, {0, 60}, {2093, 90}, {0, 60}, {2637, 200}, {0, 900}};

static uint32_t leftNow()
{
    if (timer != TIMER_RUNNING)
        return msLeft;
    uint32_t gone = millis() - timerFrom;
    return gone < msLeft ? msLeft - gone : 0;
}

uint32_t timerMsLeft()
{
    return timer == TIMER_RUNNING ? leftNow() : UINT32_MAX;
}

static void startTimer()
{
    msLeft = timerSeconds * 1000UL;
    timerFrom = millis();
    timer = TIMER_RUNNING;
}

static void timerGo()
{
    if (timer == TIMER_SET)
    {
        if (timerSeconds) // nothing happens at 00:00
            startTimer();
    }
    else if (timer == TIMER_RUNNING)
        msLeft = leftNow(), timer = TIMER_PAUSED;
    else
        timerFrom = millis(), timer = TIMER_RUNNING;
}

static int shownLeft() // whole seconds, rounded up: 0:01 until the very end
{
    return (leftNow() + 999) / 1000;
}

void drawTimerPage(bool full)
{
    if (!pxBeginPlain())
        return;
    if (timer == TIMER_SET)
        pageTimerSet(timerSeconds / 60, timerSeconds % 60);
    else
    {
        if (timer == TIMER_RUNNING)
            pxCounting();
        int s = shownLeft();
        pageTimerRun(s / 60, s % 60, timer == TIMER_PAUSED, (float)s / timerSeconds);
    }
    pxShow(full);
}

void drawTimerUpPage(bool full)
{
    if (!pxBeginPlain())
        return;
    pageTimerUp(character);
    pxShow(full);
}

static void timeIsUp()
{
    Serial.println("Timer: time's up");
    timer = TIMER_SET;
    ringingSince = millis();
    if (thereminActive())
        screen = homeScreen(), thereminTick(); // it turns off the light and the sound as it ends
    if (gameScreen(screen))
        gameLeft(); // no sounds from there over this one
    touchLightFor(RING_MS);
    audioPlay(TIME_UP, sizeof(TIME_UP) / sizeof(*TIME_UP), true);
    goTo(SCR_TIMER_UP, true);
}

static void hush()
{
    if (ringingSince)
        audioStop();
    ringingSince = 0;
}

// ---- Both ----------------------------------------------------------------------------------------

void timersTarget(uint8_t id)
{
    if (id == T_BACK)
        leaveTabs();
    else if (id >= T_TAB_0 && id <= T_TAB_2)
        openTab(id - T_TAB_0);
    else if (id == T_WATCH_LEFT || id == T_WATCH_GO)
    {
        if (id == T_WATCH_LEFT)
            watchLeft();
        else if (watchRunning)
            stopWatch();
        else
            startWatch();
        drawScreen(false);
    }
    else if (id == T_TIMER_AGAIN)
    {
        hush();
        startTimer();
        goTo(SCR_TIMER);
    }
    else if (id == T_TIMER_DONE)
    {
        hush();
        goTo(homeScreen());
    }
    else
    {
        int m = timerSeconds / 60, sec = timerSeconds % 60; // each goes round by itself
        if (id == T_HOUR_UP || id == T_HOUR_DOWN)
            m = stepTime(m, id == T_HOUR_UP, timeStep, 100);
        else if (id == T_MIN_UP || id == T_MIN_DOWN)
            sec = stepTime(sec, id == T_MIN_UP, timeStep, 60);
        else if (id >= T_TIMER_CHOICE_0 && id <= T_TIMER_CHOICE_2)
            m = TIMER_CHOICE[id - T_TIMER_CHOICE_0], sec = 0;
        else if (id == T_TIMER_CANCEL)
            timer = TIMER_SET;
        else if (id == T_TIMER_GO)
            timerGo();
        if (timer == TIMER_SET)
            timerSeconds = m * 60 + sec;
        drawScreen(false);
    }
}

bool timersShowing()
{
    return (screen == SCR_STOPWATCH && watchRunning) || (screen == SCR_TIMER && timer == TIMER_RUNNING);
}

void timersTick()
{
    static int shown = -1;
    if (ringingSince && (screen != SCR_TIMER_UP || millis() - ringingSince > RING_MS))
        hush();
    if (watchRunning && watchMs() >= WATCH_MAX)
    {
        stopWatch();
        if (screen == SCR_STOPWATCH)
            drawScreen(false);
    }
    if (timer == TIMER_RUNNING && !leftNow() && setupDone)
    {
        timeIsUp();
        return;
    }
    if (!timersShowing())
    {
        shown = -1;
        return;
    }
    int s = screen == SCR_TIMER ? shownLeft() : (int)(watchMs() / 1000);
    if (s == shown)
        return;
    bool first = shown < 0; // it has just been drawn
    shown = s;
    if (first)
        return;
    // A tap while the panel is busy (a third of the time) is kept, not lost.
    TouchCatch keep;
    drawScreen(false);
}

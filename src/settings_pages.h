// The settings' and the system's layouts in pure black and white (design Update 59), on the pixel
// canvas (pixel.h). Like pixel_pages.h: they only draw what they're given.
#pragma once

#include "pixel.h"

// ---- Rows: M2, M3, T1, T12, D1, the tests -------------------------------------------------------------
struct PageRow
{
    PxIcon icon;
    const char *label;
    const char *value; // on a pill, shortened if it's too long; nullptr: none
    uint8_t id;
    bool opens;           // an arrow: another page. Otherwise a tap changes the value here
    bool isSwitch, on;    // a switch instead of a value
    const char *help;     // two lines of small print below; the row is taller then, 43
};
void pageRows(const char *title, const PageRow *rows, int count, int height, bool close = false); // close: an X, not an arrow

// ---- Cards: G2a, G2c, G2e, T2 -------------------------------------------------------------------
struct PageCard
{
    PxSprite head, headOnBlack;
    const char *name, *small; // small: nullptr for none
    uint8_t id;
};
struct PxSteps // first-time setup's progress; count 0: none
{
    int at, count;
};
// Two or three. button: nullptr for none. In first-time setup (steps) a card opens the next step.
void pageCards(const char *title, const PageCard *cards, int count, int chosen, const char *button = nullptr,
               PxIcon icon = IC_SPEAKER, uint8_t buttonId = 0, PxSteps steps = {0, 0});

struct TuneRow
{
    char name[40];
    uint8_t bars[6]; // cells high
    int barCount;
    bool chosen, own; // own: one of her songs
};
void pageTunes(const TuneRow *rows, int count, const char *page); // G2b; page: "1/2", or nullptr

// ---- Night: T3, T3b, T3c ---------------------------------------------------------------------------
struct NightPage
{
    int start, end;  // minutes of the day
    int dusk, dawn;  // minutes long
    const char *duskText, *dawnText;
};
void pageNight(const NightPage &p);
void pageNightTime(const char *title, int minuteOfDay, const char *note); // note: up to three lines

// ---- Wi-Fi: T4, T5b, T5c, T6 ----------------------------------------------------------------------
void pageWifiOff(const char *state);
const int NET_ROWS = 5;
void pageWifiList(const char *const *names, int count, bool looking, PxSteps steps);

struct PageKey
{
    const char *text; // nullptr: icon
    PxIcon icon;
    uint8_t id;
    bool repeats;
};
struct KeyboardPage
{
    const char *heading, *typed;
    PageKey rows[2][11];
    PageKey shift, erase, letters[8];
    int letterCount;
    PageKey layer, space, dot, connect;
    PxSteps steps;
    const char *title; // nullptr: the Wi-Fi's
    bool full;         // no more letters fit: their keys are off, and it says so
};
void pageKeyboard(const KeyboardPage &p);
// bars: 0 - 4, or -1 while there's no connection.
void pageWifiOn(const char *state, const char *network, int bars, const char *synced);

// ---- T7 - T11 ----------------------------------------------------------------------------------------
struct UpdatePage
{
    const char *heading, *text; // text: "" for none; broken into two lines if it's long
    int percent;                // -1: no progress bar
    bool atNight;
    const char *button; // nullptr: note instead, if there is one
    uint8_t buttonId;
    const char *note;
};
void pageUpdate(const UpdatePage &p);

struct CityRow
{
    const char *name;
    int icon;             // the weather there; -1: not known
    char temperature[8];
};
void pageCities(const CityRow *rows, int count, int chosen);

struct ClockPage
{
    bool hasWifi, automatic;
    int hour, minute;
    const char *date, *synced; // when it's automatic
    char value[5][8];          // day, month, year, hour, minute: when it isn't
};
void pageClock(const ClockPage &p);
void clockColumns(int y, int h, int arrows, const char value[5][8]); // date and time in one box, with arrows
void pageReset(float held, bool gift); // 0 - 1; gift: before it's wrapped as a present
void pageLight(bool automatic, bool wave);

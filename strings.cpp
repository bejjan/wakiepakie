#include "strings.h"

uint8_t language = LANG_SV;

static const char *const TABLE[S_COUNT][LANG_COUNT] = {
#define WAKIE_STR_ROW(key, sv, en) {sv, en},
    WAKIE_STRINGS(WAKIE_STR_ROW)
#undef WAKIE_STR_ROW
};

static const char *const WEEKDAYS[LANG_COUNT][7] = {
    {"söndag", "måndag", "tisdag", "onsdag", "torsdag", "fredag", "lördag"},
    {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
};

static const char *const MONTHS[LANG_COUNT][12] = {
    {"januari", "februari", "mars", "april", "maj", "juni", "juli", "augusti", "september", "oktober", "november",
     "december"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November",
     "December"},
};

static uint8_t lang()
{
    return language < LANG_COUNT ? language : LANG_SV;
}

const char *tr(Str s)
{
    return s < S_COUNT ? TABLE[s][lang()] : "?";
}

const char *weekdayName(int weekday)
{
    return WEEKDAYS[lang()][((weekday % 7) + 7) % 7];
}

const char *monthName(int month)
{
    return month >= 1 && month <= 12 ? MONTHS[lang()][month - 1] : "";
}

const char *languageName(uint8_t l)
{
    return l == LANG_EN ? "English" : "Svenska";
}

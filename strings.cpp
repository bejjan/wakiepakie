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

static const char *const WEEKDAYS_SHORT[LANG_COUNT][7] = {
    {"Sön", "Mån", "Tis", "Ons", "Tors", "Fre", "Lör"},
    {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
};

static const char *const MONTHS[LANG_COUNT][12] = {
    {"januari", "februari", "mars", "april", "maj", "juni", "juli", "augusti", "september", "oktober", "november",
     "december"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November",
     "December"},
};

static const char *const MONTHS_SHORT[LANG_COUNT][12] = {
    {"jan", "feb", "mar", "apr", "maj", "jun", "jul", "aug", "sep", "okt", "nov", "dec"},
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
};

static const char *const HOUR_WORDS[LANG_COUNT][12] = {
    {"ett", "två", "tre", "fyra", "fem", "sex", "sju", "åtta", "nio", "tio", "elva", "tolv"},
    {"one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"},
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

const char *weekdayShortName(int weekday)
{
    return WEEKDAYS_SHORT[lang()][((weekday % 7) + 7) % 7];
}

const char *monthName(int month)
{
    return month >= 1 && month <= 12 ? MONTHS[lang()][month - 1] : "";
}

const char *languageName(uint8_t l)
{
    return l == LANG_EN ? "English" : "Svenska";
}

const char *monthShortName(int month)
{
    return month >= 1 && month <= 12 ? MONTHS_SHORT[lang()][month - 1] : "";
}

const char *hourWord(int hour)
{
    int h = hour % 12;
    return HOUR_WORDS[lang()][(h == 0 ? 12 : h) - 1];
}

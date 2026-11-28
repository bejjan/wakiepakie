// User-facing strings in Swedish (default) and English.
//
// Where a string is in the design's sv/en table (Figma, section 5), the key
// is that table's key with dots as underscores (settings.title ->
// SETTINGS_TITLE) and the wording matches it. The rest are PoC-only.
// Swedish weekdays and months are lowercase; use capitalizeFirst() at the
// start of a line.
//
// Strings are plain UTF-8; printCentered() converts them for the Latin-1
// fonts. Some are printf formats - keep the % specifiers the same in every
// language. To add a language: add it to Lang, add a column to every X(...)
// line, and add its weekday/month names in strings.cpp.
#pragma once

#include <stdint.h>

enum Lang : uint8_t
{
    LANG_SV,
    LANG_EN,
    LANG_COUNT,
};

#define WAKIE_STRINGS(X)                                                                                           \
    /* Clock screen */                                                                                             \
    X(ALARM_TITLE, "Väckningstid", "Wake-up time")                                                                 \
    X(COMMON_ON, "PÅ", "ON")                                                                                       \
    X(COMMON_OFF, "AV", "OFF")                                                                                     \
    X(COMMON_DONE, "Klar", "Done")                                                                                 \
    X(HOUR_DOWN, "T-", "H-")                                                                                       \
    X(HOUR_UP, "T+", "H+")                                                                                         \
    X(MIN_DOWN, "M-", "M-")                                                                                        \
    X(MIN_UP, "M+", "M+")                                                                                          \
    /* Language */                                                                                                 \
    X(LANGUAGE_BUTTON, "SV", "EN")                                                                                 \
    X(LANGUAGE_TITLE, "Språk / Language", "Språk / Language")                                                      \
    /* Ringing */                                                                                                  \
    X(SHOW_SHOUT, "GOD MORRRGON!!!", "GOOD MORNIIIING!!")                                                          \
    X(TAP_TO_STOP_ALARM, "Tryck för att stänga av", "Tap anywhere to stop")                                        \
    /* Settings */                                                                                                 \
    X(BACK, "Tillbaka", "Back")                                                                                    \
    X(SETTINGS_TITLE, "Inställningar", "Settings")                                                                 \
    X(SETTINGS_VOLUME, "Volym", "Volume")                                                                          \
    X(ALARM_TUNE, "Väckningsmelodi", "Alarm tune")                                                                 \
    X(SETTINGS_CLOCK, "Klocka", "Clock")                                                                           \
    X(CLOCK_DIGITAL, "Digital", "Digital")                                                                         \
    X(CLOCK_ANALOG, "Analog", "Analog")                                                                            \
    X(SETTINGS_LANGUAGE, "Språk", "Language")                                                                      \
    X(SETTINGS_SCREEN_DEMO, "Skärmdemo", "Screen demo")                                                            \
    X(SETTINGS_SOUND_DEMO, "Ljuddemo", "Sound demo")                                                               \
    /* Screen demo */                                                                                              \
    X(DEMO_1BIT_TITLE, "1-bit: delvis uppdatering + rastrerat grått", "1-bit: partial updates + dithered greys")   \
    X(DEMO_1BIT_FPS, "%.1f fps  (%lu ms/bild)", "%.1f fps  (%lu ms/frame)")                                        \
    X(DEMO_3BIT_TITLE, "3-bit: 8 äkta gråtoner, bara hel uppdatering", "3-bit: 8 real greys, full refresh only")   \
    X(DEMO_3BIT_FPS, "%lu ms/bild  (%.1f fps)", "%lu ms/frame  (%.1f fps)")                                        \
    /* Sound demo */                                                                                               \
    X(SOUND_DEMO_HEADER, "Ljuddemo  %d/%d", "Sound demo  %d/%d")                                                   \
    X(VOLUME_OF, "Volym %d/%d", "Volume %d/%d")                                                                    \
    X(TAP_TO_STOP, "Tryck för att stoppa", "Tap to stop")                                                          \
    X(SND_RANGE, "Omfång", "Range")                                                                                \
    X(SND_RANGE_1, "Två oktaver, D5 till D7", "Two octaves, D5 to D7")                                             \
    X(SND_SLIDE, "Glidning", "Slide")                                                                              \
    X(SND_SLIDE_1, "Lägsta till högsta", "Lowest to highest")                                                      \
    X(SND_SIREN, "Siren", "Siren")                                                                                 \
    X(SND_SIREN_1, "Snabba glidningar", "Quick slides")                                                            \
    X(SND_SIREN_2, "upp och ner", "up and down")                                                                   \
    X(SND_SHORT_LONG, "Korta & långa", "Short & long")                                                             \
    X(SND_SHORT_LONG_1, "Staccato, sedan", "Staccato, then")                                                       \
    X(SND_SHORT_LONG_2, "legato", "legato")                                                                        \
    X(SND_TRILL, "Drill & vibrato", "Trill & wobble")                                                              \
    X(SND_TRILL_1, "Två snabba toner,", "Two fast notes, then")                                                    \
    X(SND_TRILL_2, "sedan en darrig", "a wobbly one")                                                              \
    X(SND_BIRDS, "Fåglar", "Birds")                                                                                \
    X(SND_BIRDS_1, "Kvitter kvitter", "Chirp chirp")                                                               \
    X(SND_LEVEL, "Nivå %d av %d", "Level %d of %d")                                                                \
    X(SND_ALWAYS_ON, "(alltid på)", "(always on)")                                                                 \
    X(SND_PULSED, "(slås av och på)", "(switched on and off)")                                                     \
    X(SND_TUNE, "En melodi", "A tune")                                                                             \
    /* Touch test */                                                                                               \
    X(TOUCH_TEST_TAP_CROSS, "Tryck mitt på krysset", "Tap the centre of the cross")                                \
    X(TOUCH_TEST_BEFORE, "Före: medel %d px, störst %d px", "Before: average %d px, largest %d px")              \
    X(TOUCH_TEST_AFTER, "Efter: medel %d px, störst %d px", "After: average %d px, largest %d px")                \
    X(TOUCH_TEST_SAVED, "Korrigeringen är sparad", "Correction saved")                                             \
    X(TOUCH_TEST_NOT_SAVED, "Inte sparad: för få bra tryck", "Not saved: too few good taps")

enum Str : uint16_t
{
#define WAKIE_STR_ENUM(key, sv, en) S_##key,
    WAKIE_STRINGS(WAKIE_STR_ENUM)
#undef WAKIE_STR_ENUM
        S_COUNT,
};

extern uint8_t language; // a Lang

const char *tr(Str s);
const char *weekdayName(int weekday); // 0 = Sunday
const char *monthName(int month);     // 1 = January
const char *languageName(uint8_t lang); // always in its own language

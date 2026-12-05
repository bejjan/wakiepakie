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

#define WAKIE_STRINGS(X)                                                                                                    \
    /* Clock (E1) */                                                                                               \
    X(CLOCK_ALARM_BUTTON, "Väckning %s", "Wake-up %s")                                                             \
    X(CLOCK_BUBBLE, "zzz… vi ses kl. %d!", "zzz… see you at %d!")                                                  \
    X(CLOCK_BUBBLE_BREAKFAST, "ät frukost nu!", "eat your breakfast!")                                             \
    X(COMMON_ON, "PÅ", "ON")                                                                                       \
    X(COMMON_OFF, "AV", "OFF")                                                                                     \
    /* Set alarm (E2) */                                                                                           \
    X(ALARM_TITLE, "VÄCKNING!", "WAKE-UP!")                                                                        \
    X(ALARM_QUESTION, "När ska jag väcka dig?", "When should I wake you?")                                         \
    X(ALARM_OFF_HINT, "Ingen väckning. Sov på!", "No alarm. Sleep in!")                                            \
    X(ALARM_DONE_BUTTON, "KLAR!", "DONE!")                                                                         \
    X(ALARM_CONFIRM_SHOUT, "%s? JAG KOMMER!", "%s? I'LL BE THERE!")                                                \
    /* Night (E3, E4) */                                                                                           \
    X(NIGHT_TOO_EARLY, "För tidigt!\nTillbaka i säng!", "Too early!\nBack to bed!")                                \
    X(NIGHT_DOTS_LEFT, "%d prickar kvar till solen", "%d more dots until the sun")                                 \
    X(NIGHT_DOTS_LEFT_ONE, "1 prick kvar till solen", "1 more dot until the sun")                                  \
    /* Wake-up show (I1-I6) */                                                                                     \
    X(SHOW_PSST, "psst…\nklockan är %s!", "psst…\nit's %s o'clock!")                                               \
    X(SHOW_SHOUT, "GOD MORRRGON!!!", "GOOD MORNIIIING!!")                                                          \
    X(SHOW_SHOUT_ALT, "UPP OCH HOPPA, SÖMNTUTA!", "RISE AND SHINE, SLEEPYHEAD!")                                                         \
    X(SHOW_WAKE, "VAAAKNA!!!", "WAAAKE UUUP!!")                                                                    \
    X(SHOW_UP, "UPP! UPP! UPP!", "UP! UP! UP!")                                                                    \
    X(SHOW_BOING, "BOING!", "BOING!")                                                                              \
    X(SHOW_HIGHFIVE, "GE MIG FEM!", "HIGH FIVE ME!")                                                               \
    X(SHOW_SNOOZE_BUTTON, "5 till", "5 more")                                                                      \
    X(SHOW_SNOOZING, "OK… fem minuter till…", "OK… five more minutes…")                                            \
    X(SHOW_DONE, "DU ÄR UPPE!", "YOU'RE UP!")                                                                      \
    X(SHOW_STREAK, "%d morgnar i rad!", "%d mornings in a row!")                                                   \
    X(SHOW_STREAK_ONE, "1 morgon i rad!", "1 morning in a row!")                                                   \
    /* Settings (G2) */                                                                                            \
    X(SETTINGS_MENU_TITLE, "INSTÄLLNINGAR!", "SETTINGS!")                                                          \
    X(SETTINGS_VOLUME, "Volym", "Volume")                                                                          \
    X(SETTINGS_VOLUME_VALUE, "%d av 5", "%d of 5")                                                                 \
    X(SETTINGS_TUNE, "Melodi", "Tune")                                                                             \
    X(SETTINGS_WILD, "Hur vild?", "How wild?")                                                                     \
    X(SETTINGS_WILD_CALM, "Lugn", "Calm")                                                                          \
    X(SETTINGS_WILD_SILLY, "Busig", "Silly")                                                                       \
    X(SETTINGS_WILD_WILD, "VILD!", "WILD!")                                                                        \
    X(SETTINGS_CLOCK, "Klocka", "Clock")                                                                           \
    X(CLOCK_DIGITAL, "Digital", "Digital")                                                                         \
    X(CLOCK_ANALOG, "Analog", "Analog")                                                                            \
    X(SETTINGS_LANGUAGE, "Språk", "Language")                                                                      \
    X(SETTINGS_SUNRISE, "Gryningsljus", "Sunrise light")                                                           \
    X(SETTINGS_SCREEN_DEMO, "Skärmdemo", "Screen demo")                                                            \
    X(SETTINGS_SOUND_DEMO, "Ljuddemo", "Sound demo")                                                               \
    /* Settings pages (G2a-G2e) */                                                                                 \
    X(VOLUME_TITLE, "HUR HÖGT?", "HOW LOUD?")                                                                      \
    X(VOLUME_QUESTION, "Hur högt ska jag skrika?", "How loud should I shout?")                                     \
    X(VOLUME_LOW, "viska", "whisper")                                                                              \
    X(VOLUME_HIGH, "SKRIK!", "SHOUT!")                                                                             \
    X(VOLUME_TEST, "Testa!", "Test!")                                                                              \
    X(TUNE_TITLE, "VILKEN LÅT?", "WHICH TUNE?")                                                                    \
    X(TUNE_PLAY, "Spela!", "Play!")                                                                                \
    X(WILD_TITLE, "HUR VILD?", "HOW WILD?")                                                                        \
    X(WILD_QUESTION, "Hur galen ska morgonen bli?", "How crazy should the morning get?")                           \
    X(WILD_CALM_SUB, "inga blixtar", "no flashes")                                                                 \
    X(WILD_SILLY_SUB, "lite tokigt", "a bit silly")                                                                \
    X(WILD_WILD_SUB, "ALLT!", "ALL OF IT!")                                                                       \
    X(CLOCK_TITLE, "VILKEN KLOCKA?", "WHICH CLOCK?")                                                               \
    X(LANGUAGE_TITLE_BIG, "SPRÅK!", "LANGUAGE!")                                                                   \
    X(LANGUAGE_TITLE_SMALL, "/ LANGUAGE", "/ SPRÅK")                                                               \
    /* Tests */                                                                                                    \
    X(TESTS_TITLE, "TESTER", "TESTS")                                                                              \
    X(TESTS_TOUCH, "Pektest", "Touch test")                                                                        \
    X(TESTS_EDGE, "Kanttest", "Edge test")                                                                         \
    /* Settings split: hers vs TEKNIK */                                                                           \
    X(SETTINGS_ALARM_TIME, "Väckningstid", "Wake-up time")                                                         \
    X(SETTINGS_ALARM_ONOFF, "Väckning", "Alarm")                                                                   \
    X(SETTINGS_TECH, "TEKNIK", "TECH")                                                                             \
    X(TECH_TITLE, "TEKNIK", "TECH")                                                                                \
    X(TECH_WIFI, "Wi-Fi", "Wi-Fi")                                                                                 \
    X(TECH_NIGHT, "Nattläge", "Night mode")                                                                        \
    X(TECH_NIGHT_VALUE, "från %s", "from %s")                                                                      \
    X(TECH_CLOCK, "Klockan", "Clock time")                                                                         \
    X(TECH_CLOCK_VALUE, "via Wi-Fi", "via Wi-Fi")                                                                  \
    X(TECH_CLOCK_MANUAL, "manuell", "manual")                                                                      \
    X(TECH_UPDATE, "Uppdatering", "Update")                                                                        \
    X(TECH_TEST, "Test", "Test")                                                                                   \
    X(TECH_TEST_VALUE, "skärm · ljud", "screen · sound")                                                           \
    X(NIGHT_TITLE, "NATTLÄGE", "NIGHT MODE")                                                                       \
    X(NIGHT_QUESTION, "Skärmen blir mörk och tyst från:", "The screen goes dark and quiet from:")                  \
    X(NIGHT_MORNING_HINT, "Morgon = när\nväckningen ringer", "Morning = when\nthe alarm rings")                    \
    /* Wi-Fi (T4-T6) and the setup portal */                                                                       \
    X(WIFI_TITLE, "WI-FI", "WI-FI")                                                                                \
    X(WIFI_NOT_CONNECTED, "Inte ansluten", "Not connected")                                                        \
    X(WIFI_CONNECTED, "Ansluten", "Connected")                                                                     \
    X(WIFI_CONNECTING, "Ansluter…", "Connecting…")                                                                 \
    X(WIFI_FAILED, "Kunde inte ansluta", "Couldn't connect")                                                       \
    X(WIFI_WHY, "Anslut till Wi-Fi så ställer klockan tiden själv och kan uppdateras i framtiden.", "Connect to Wi-Fi and the clock sets its own time and can be updated in the future.")\
    X(WIFI_CONNECT_PHONE, "Anslut med telefonen", "Connect with your phone")                                       \
    X(WIFI_OFFLINE_OK, "Inget Wi-Fi? Klockan fungerar ändå.", "No Wi-Fi? The clock still works.")                  \
    X(WIFI_STEP1, "Skanna koden med telefonen", "Scan the code with your phone")                                   \
    X(WIFI_STEP2, "Välj ditt Wi-Fi och skriv lösenordet", "Pick your Wi-Fi and type the password")                 \
    X(WIFI_STEP3, "Klart! Klockan ansluter själv", "Done! The clock connects by itself")                           \
    X(WIFI_NO_CAMERA, "Ingen kamera? Anslut till nätet \"%s\" och gå till %s", "No camera? Join the network \"%s\" and go to %s")\
    X(WIFI_WAITING, "Väntar på telefonen…", "Waiting for the phone…")                                              \
    X(WIFI_CANCEL, "Avbryt", "Cancel")                                                                             \
    X(WIFI_TIME_AUTO, "Tiden ställs automatiskt.", "The time is set automatically.")                               \
    X(WIFI_LAST_SYNC, "Senast: %s", "Last: %s")                                                                    \
    X(WIFI_TODAY, "i dag", "today")                                                                                \
    X(WIFI_YESTERDAY, "i går", "yesterday")                                                                        \
    X(WIFI_NEVER, "aldrig", "never")                                                                               \
    X(WIFI_CHANGE, "Byt nätverk", "Change network")                                                                \
    X(WIFI_FORGET, "Glöm", "Forget")                                                                               \
    X(PORTAL_OTHER, "Annat nätverk (namn):", "Other network (name):")                                              \
    X(PORTAL_PASSWORD, "Lösenord:", "Password:")                                                                   \
    X(PORTAL_SAVE, "Spara", "Save")                                                                                \
    X(PORTAL_RESCAN, "Sök igen", "Scan again")                                                                     \
    X(PORTAL_SAVED, "Klart! Klockan ansluter nu. Du kan stänga sidan.", "Done! The clock is connecting now. You can close this page.")\
    /* Update (T7): OTA is designed, not built yet */                                                              \
    X(UPDATE_TITLE, "UPPDATERING", "UPDATE")                                                                       \
    X(UPDATE_CURRENT, "Du har %s", "You have %s")                                                                  \
    X(UPDATE_AVAILABLE, "Ny version finns!", "New version available!")                                             \
    X(UPDATE_UP_TO_DATE, "Du har senaste versionen", "You're up to date")                                          \
    X(UPDATE_VERSIONS, "Du har %s · ny: %s", "You have %s · new: %s")                                              \
    X(UPDATE_CHECKING, "Söker…", "Checking…")                                                                      \
    X(UPDATE_INSTALLING, "Installerar… %d %%", "Installing… %d %%")                                                \
    X(UPDATE_DONT_UNPLUG, "Dra inte ur sladden", "Don't unplug")                                                   \
    X(UPDATE_RESTARTING, "Klart! Startar om…", "Done! Restarting…")                                                \
    X(UPDATE_FAILED, "Det gick inte", "That didn't work")                                                          \
    X(UPDATE_AUTO_NIGHT, "Uppdatera automatiskt på natten", "Update automatically at night")                       \
    X(UPDATE_CHECK, "Sök efter uppdatering", "Check for update")                                                   \
    X(UPDATE_INSTALL, "Installera %s", "Install %s")                                                               \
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
const char *monthShortName(int month); // 1 = jan / Jan
const char *hourWord(int hour);       // 1-12 as a word: "sju" / "seven"
const char *languageName(uint8_t lang); // always in its own language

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
    X(CLOCK_FACE_NORMAL, "Normal", "Normal")                                                                       \
    X(CLOCK_FACE_LED, "LED", "LED")                                                                                \
    X(CLOCK_FACE_FUN, "Rolig", "Fun")                                                                              \
    X(CLOCK_FACE_ANALOG, "Analog", "Analog")                                                                       \
    X(CLOCK_FACE_VIFTA, "Vifta", "Wave")                                                                           \
    X(CLOCK_FACE_KOMPIS, "Kompis", "Buddy")                                                                        \
    X(KOMPIS_TICKLE, "Det kittlas!", "That tickles!")                                                              \
    X(COMMON_ON, "PÅ", "ON")                                                                                       \
    X(COMMON_OFF, "AV", "OFF")                                                                                     \
    X(COMMON_OFF_TILE, "Av", "Off")                                                                                \
    /* Set alarm (E2) */                                                                                           \
    X(ALARM_TITLE, "VÄCKNING!", "WAKE-UP!")                                                                        \
    X(ALARM_DONE_BUTTON, "KLAR!", "DONE!")                                                                         \
    X(ALARM_CONFIRM_SHOUT, "%s? JAG KOMMER!", "%s? I'LL BE THERE!")                                                \
    /* Night (E3, E4) */                                                                                           \
    X(NIGHT_TOO_EARLY, "För tidigt!\nTillbaka i säng!", "Too early!\nBack to bed!")                                \
    X(NIGHT_TIME_LEFT, "Väckning om\n%s", "Wake-up in\n%s")                                                        \
    X(TIME_LEFT_HM, "%d tim %d min", "%d h %d min")                                                                \
    X(TIME_LEFT_H, "%d tim", "%d h")                                                                               \
    X(TIME_LEFT_M, "%d min", "%d min")                                                                             \
    /* Wake-up show (I1-I6) */                                                                                     \
    X(SHOW_PSST, "psst… klockan är %s!", "psst… it's %s o'clock!")                                                 \
    X(SHOW_SHOUT, "GOD MORRRGON!!!", "GOOD MORNIIIING!!")                                                          \
    X(SHOW_SHOUT_ALT, "UPP OCH HOPPA, SÖMNTUTA!", "RISE AND SHINE, SLEEPYHEAD!")                                                         \
    X(SHOW_WAKE, "VAAAKNA!!!", "WAAAKE UUUP!!")                                                                    \
    X(SHOW_UP, "UPP! UPP! UPP!", "UP! UP! UP!")                                                                    \
    X(SHOW_BOING, "BOING!", "BOING!")                                                                              \
    X(SHOW_HIGHFIVE, "GE MIG 3 HIGH FIVES!", "GIVE ME 3 HIGH FIVES!")                                              \
    X(SHOW_TWO_MORE, "TVÅ TILL!", "TWO MORE!")                                                                     \
    X(SHOW_ONE_MORE, "EN TILL!", "ONE MORE!")                                                                      \
    X(SHOW_SNOOZE_BUTTON, "Snooza", "Snooze")                                                                      \
    X(SHOW_SNOOZE_MORE, "fem minuter till", "five more minutes")                                                   \
    /* The theremin (a toy, from the developer tools) */                                                         \
    X(THEREMIN_TITLE, "THEREMIN", "THEREMIN")                                                                      \
    X(THEREMIN_HINT, "Vifta med handen vid sensorn på sidan av klockan",                                           \
      "Wave your hand by the sensor on the side of the clock")                                                     \
    X(DEV_THEREMIN, "Theremin", "Theremin")                                                                        \
    X(SHOW_SNOOZING, "OK… fem minuter till…", "OK… five more minutes…")                                            \
    X(SHOW_DONE, "DU ÄR UPPE!", "YOU'RE UP!")                                                                      \
    /* Settings (G2) */                                                                                            \
    X(SETTINGS_MENU_TITLE, "INSTÄLLNINGAR!", "SETTINGS!")                                                          \
    X(SETTINGS_VOLUME, "Volym", "Volume")                                                                          \
    X(SETTINGS_TUNE, "Melodi", "Tune")                                                                             \
    X(SETTINGS_WILD, "Hur vild?", "How wild?")                                                                     \
    X(SETTINGS_WILD_CALM, "Lugn", "Calm")                                                                          \
    X(SETTINGS_WILD_SILLY, "Busig", "Silly")                                                                       \
    X(SETTINGS_WILD_WILD, "VILD!", "WILD!")                                                                        \
    X(SETTINGS_CLOCK, "Utseende", "Appearance")                                                                    \
    X(SETTINGS_LANGUAGE, "Språk", "Language")                                                                      \
    X(SETTINGS_SUNRISE, "Gryningsljus", "Sunrise light")                                                           \
    X(SETTINGS_SHAKE, "Skaka = zzz", "Shake = zzz")                                                                   \
    X(SETTINGS_SCREEN_DEMO, "Skärmdemo", "Screen demo")                                                            \
    X(SETTINGS_SOUND_DEMO, "Ljuddemo", "Sound demo")                                                               \
    /* Settings pages (G2a-G2e) */                                                                                 \
    X(VOLUME_TITLE, "HUR HÖGT?", "HOW LOUD?")                                                                      \
    X(VOLUME_QUESTION, "Hur högt ska jag skrika?", "How loud should I shout?")                                     \
    X(VOLUME_OFF, "Av", "Off")                                                                                     \
    X(VOLUME_LOW, "Låg", "Low")                                                                                    \
    X(VOLUME_NORMAL, "Normal", "Normal")                                                                           \
    X(VOLUME_OFF_SUB, "tyst", "silent")                                                                            \
    X(VOLUME_LOW_SUB, "viska", "whisper")                                                                          \
    X(VOLUME_NORMAL_SUB, "SKRIK!", "SHOUT!")                                                                       \
    X(VOLUME_TEST, "Testa!", "Test!")                                                                              \
    X(TUNE_TITLE, "VILKEN LÅT?", "WHICH TUNE?")                                                                    \
    X(TUNE_PLAY, "Spela!", "Play!")                                                                                \
    X(WILD_TITLE, "HUR VILD?", "HOW WILD?")                                                                        \
    X(WILD_QUESTION, "Hur galen ska väckningen bli?", "How crazy should the wake-up get?")                         \
    X(WILD_CALM_SUB, "inget roligt", "nothing fun")                                                                \
    X(WILD_SILLY_SUB, "lite tokigt", "a bit silly")                                                                \
    X(WILD_WILD_SUB, "ALLT!", "ALL OF IT!")                                                                       \
    X(CLOCK_TITLE, "VILKEN KLOCKA?", "WHICH CLOCK?")                                                               \
    X(LANGUAGE_TITLE_BIG, "SPRÅK!", "LANGUAGE!")                                                                   \
    X(LANGUAGE_TITLE_SMALL, "/ LANGUAGE", "/ SPRÅK")                                                               \
    /* Tests */                                                                                                    \
    X(TESTS_TITLE, "TESTER", "TESTS")                                                                              \
    X(TESTS_TOUCH, "Pektest", "Touch test")                                                                        \
    X(TESTS_EDGE, "Kanttest", "Edge test")                                                                         \
    /* Settings split: hers vs SYSTEM */                                                                           \
    X(SETTINGS_ALARM_TIME, "Väckningstid", "Wake-up time")                                                         \
    X(SETTINGS_TECH, "System", "System")                                                                           \
    X(SETTINGS_CHARACTER, "Vem väcker?", "Who wakes you?")                                                         \
    X(CHARACTER_TITLE, "VEM VÄCKER?", "WHO WAKES?")                                                                \
    X(CHARACTER_QUESTION, "Vem ska väcka dig på morgonen?", "Who should wake you up?")                             \
    X(CHARACTER_DAD, "Johan", "Johan")                                                                             \
    X(CHARACTER_MOA, "Moa", "Moa")                                                                                 \
    X(TECH_TITLE, "SYSTEM", "SYSTEM")                                                                              \
    X(TECH_WIFI, "Wi-Fi", "Wi-Fi")                                                                                 \
    X(TECH_NIGHT, "Nattläge", "Night mode")                                                                        \
    X(TECH_NIGHT_VALUE, "%s–%s", "%s–%s")                                                                          \
    X(NIGHT_START, "Natten börjar", "Night starts")                                                                \
    X(NIGHT_END, "Natten slutar", "Night ends")                                                                    \
    X(NIGHT_DUSK, "Skymning", "Dusk")                                                                              \
    X(NIGHT_DAWN, "Gryning", "Dawn")                                                                               \
    X(NIGHT_DUSK_VALUE, "%s före", "%s before")                                                                    \
    X(NIGHT_DAWN_VALUE, "%s efter", "%s after")                                                                    \
    X(NIGHT_DURATION_OFF, "Av", "Off")                                                                             \
    X(NIGHT_DURATION_30, "30 min", "30 min")                                                                       \
    X(NIGHT_DURATION_60, "1 tim", "1 hr")                                                                          \
    X(NIGHT_DURATION_120, "2 tim", "2 hrs")                                                                        \
    X(NIGHT_START_INFO, "Skymningen börjar\n%s innan.", "Dusk starts\n%s before.")                                 \
    X(NIGHT_END_INFO, "Sen kommer gryningen\n%s.", "Then dawn comes\nfor %s.")                                     \
    X(NIGHT_NO_DUSK, "Ingen skymning\nföre natten.", "No dusk\nbefore the night.")                                 \
    X(NIGHT_NO_DAWN, "Ingen gryning\nefter natten.", "No dawn\nafter the night.")                                  \
    X(TECH_CLOCK, "Klockan", "Clock time")                                                                         \
    X(TECH_CLOCK_MANUAL, "manuell", "manual")                                                                      \
    X(TECH_UPDATE, "Uppdatering", "Update")                                                                        \
    X(NIGHT_TITLE, "NATTLÄGE", "NIGHT MODE")                                                                       \
    X(TECH_LOCATION, "Plats", "Location")                                                                          \
    X(TECH_RESET, "Återställ", "Reset")                                                                            \
    X(TECH_ADVANCED, "Avancerat", "Advanced")                                                                      \
    X(TECH_LIGHT, "Ljus", "Light")                                                                                 \
    X(LIGHT_TITLE, "LJUS", "LIGHT")                                                                                \
    X(LIGHT_AUTO, "Auto-ljus", "Auto light")                                                                       \
    X(LIGHT_WAVE, "Vinka = ljus", "Wave for light")                                                                \
    X(LIGHT_WAVE_HELP, "Vinka vid sensorn på sidan av klockan så tänds lampan.",                                    \
      "Wave by the sensor on the side of the clock and the light comes on.")                                       \
    X(LIGHT_SUNRISE_HELP, "Lampan tänds sakta när väckarklockan ringer.",                                          \
      "The light slowly comes on when the alarm goes off.")                                                        \
    X(LIGHT_AUTO_HELP, "När klockan laddas följer lampan rummet: ett svagt sken i mörkret, av i dagsljus.",       \
      "While it's charging, the light follows the room: a soft glow in the dark, off in daylight.")               \
    X(ADVANCED_TITLE, "AVANCERAT", "ADVANCED")                                                                     \
    X(DEV_MODE, "Utvecklarläge", "Developer mode")                                                                 \
    X(DEV_TOOLS, "Utvecklarverktyg", "Developer tools")                                                            \
    X(DEV_TITLE, "UTVECKLARE", "DEVELOPER")                                                                        \
    X(DEV_RUN_SETUP, "Kör guiden", "Run setup")                                                                    \
    X(DEV_PHASE, "Tid på dygnet", "Time of day")                                                                   \
    X(DEV_PHASE_AUTO, "auto", "auto")                                                                              \
    X(DEV_PHASE_DAY, "dag", "day")                                                                                 \
    X(DEV_PHASE_DUSK, "skymning", "dusk")                                                                          \
    X(DEV_PHASE_NIGHT, "natt", "night")                                                                            \
    X(DEV_PHASE_DAWN, "gryning", "dawn")                                                                           \
    X(DEV_START_ALARM, "Starta väckningen", "Start the alarm")                                                     \
    X(DEV_TESTS, "Tester", "Tests")                                                                                \
    X(DEV_WEATHER, "Väder", "Weather")                                                                             \
    X(DEV_WEATHER_NONE, "inget", "none")                                                                           \
    X(DEV_WEATHER_SUN, "sol", "sun")                                                                               \
    X(DEV_WEATHER_CLOUDS, "moln", "clouds")                                                                        \
    X(DEV_WEATHER_RAIN, "regn", "rain")                                                                            \
    X(DEV_WEATHER_SNOW, "snö", "snow")                                                                             \
    X(DEV_WEATHER_PARTLY, "halvklart", "partly")                                                                   \
    X(DEV_WEATHER_FOG, "dimma", "fog")                                                                             \
    X(DEV_WEATHER_THUNDER, "åska", "thunder")                                                                      \
    X(DEV_WEATHER_WIND, "blåsigt", "wind")                                                                         \
    X(TECH_CLOCK_VALUE_AUTO, "automatiskt", "automatic")                                                           \
    /* Location (T8), clock (T9), reset (T10) */                                                                   \
    X(LOCATION_TITLE, "PLATS", "LOCATION")                                                                         \
    X(LOCATION_TIMEZONE, "Tidszon: Sverige (CET/CEST, sommartid automatiskt)", "Time zone: Sweden (CET/CEST, automatic summer time)")\
    X(LOCATION_TIMEZONE_SHORT, "Tidszon: Sverige", "Time zone: Sweden")                                            \
    X(CLOCKSET_TITLE, "KLOCKAN", "CLOCK")                                                                          \
    X(CLOCKSET_AUTO_WIFI, "Automatiskt via Wi-Fi", "Automatic via Wi-Fi")                                          \
    X(CLOCKSET_NO_WIFI, "Inget Wi-Fi", "No Wi-Fi")                                                                 \
    X(CLOCKSET_SYNCED, "Ställd via Wi-Fi %s", "Set via Wi-Fi %s")                                                  \
    X(CLOCKSET_NOT_SYNCED, "Väntar på Wi-Fi…", "Waiting for Wi-Fi…")                                               \
    X(CLOCKSET_COL_DAY, "Dag", "Day")                                                                              \
    X(CLOCKSET_COL_MONTH, "Mån", "Mon")                                                                            \
    X(CLOCKSET_COL_YEAR, "År", "Year")                                                                             \
    X(CLOCKSET_COL_HOUR, "Tim", "Hr")                                                                              \
    X(CLOCKSET_COL_MINUTE, "Min", "Min")                                                                           \
    X(RESET_TITLE, "ÅTERSTÄLL", "RESET")                                                                           \
    X(RESET_WARNING_TITLE, "Allt raderas!", "Everything will be erased!")                                          \
    X(RESET_WARNING, "Väckning, inställningar, Wi-Fi och dina stjärnor försvinner. Klockan startar om som ny och visar första-gången-guiden.", "Alarm, settings, Wi-Fi and your stars will be erased. The clock restarts as new and shows the first-time setup.")\
    X(RESET_HOLD, "Håll inne i 3 sekunder", "Hold for 3 seconds")                                                  \
    X(RESET_CANCEL, "Avbryt", "Cancel")                                                                            \
    /* First-time setup (O1-O6) */                                                                                 \
    X(SETUP_WIFI_QUESTION, "Ska vi använda Wi-Fi?", "Shall we use Wi-Fi?")                                         \
    X(SETUP_WIFI_WHY, "Då ställer jag klockan och hittar\nvar du bor, helt själv!", "Then I set the clock and find\nwhere you live, all by myself!")\
    X(SETUP_WIFI_YES, "JA!", "YES!")                                                                               \
    X(SETUP_WIFI_YES_SUB, "välj nätverk", "pick your network")                                                     \
    X(SETUP_WIFI_NO, "NEJ TACK", "NO THANKS")                                                                      \
    X(SETUP_WIFI_NO_SUB, "utan Wi-Fi", "without Wi-Fi")                                                            \
    X(SETUP_WHERE, "VAR BOR DU?", "YOUR TOWN?")                                                            \
    X(SETUP_WIFI_SKIPPED_HINT, "Med Wi-Fi hoppas\nden här över.", "Skipped when\nWi-Fi is set up.")                \
    X(SETUP_NEXT, "NÄSTA", "NEXT")                                                                                 \
    X(SETUP_DONE, "NU KÖR VI!", "LET'S GO!")                                                                       \
    /* Wi-Fi (T4-T6) and the setup portal */                                                                       \
    X(WIFI_TITLE, "WI-FI", "WI-FI")                                                                                \
    X(WIFI_NOT_CONNECTED, "Inte ansluten", "Not connected")                                                        \
    X(WIFI_CONNECTED, "Ansluten", "Connected")                                                                     \
    X(WIFI_CONNECTING, "Ansluter…", "Connecting…")                                                                 \
    X(WIFI_FAILED, "Kunde inte ansluta", "Couldn't connect")                                                       \
    X(WIFI_WHY, "Anslut till Wi-Fi så ställer klockan tiden själv och kan uppdateras i framtiden.", "Connect to Wi-Fi and the clock sets its own time and can be updated in the future.")\
    X(WIFI_CONNECT_PICK, "Välj nätverk", "Pick a network")                                                         \
    X(WIFI_OFFLINE_OK, "Inget Wi-Fi? Klockan fungerar ändå.", "No Wi-Fi? The clock still works.")                  \
    X(WIFI_PICK_QUESTION, "Vilket är ditt Wi-Fi?", "Which is your Wi-Fi?")                                         \
    X(WIFI_RESCAN_BUTTON, "Sök igen", "Search again")                                                              \
    X(WIFI_NO_NETWORKS, "Hittar inga nätverk.", "No networks found.")                                              \
    X(WIFI_LOOKING, "Letar efter nätverk…", "Looking for networks…")                                               \
    X(WIFI_LOOKING_BUTTON, "Letar…", "Looking…")                                                                   \
    X(WIFI_PASSWORD_FOR, "Lösenord till %s", "Password for %s")                                                    \
    X(WIFI_CONNECT_BUTTON, "Anslut", "Connect")                                                                    \
    X(WIFI_WRONG_PASSWORD, "Kom inte in. Fel lösenord?", "Couldn't connect. Wrong password?")                      \
    X(KEY_SPACE, "mellanslag", "space")                                                                            \
    X(WIFI_TIME_AUTO, "Tiden ställs automatiskt.", "The time is set automatically.")                               \
    X(WIFI_LAST_SYNC, "Senast: %s", "Last: %s")                                                                    \
    X(WIFI_TODAY, "i dag", "today")                                                                                \
    X(WIFI_YESTERDAY, "i går", "yesterday")                                                                        \
    X(WIFI_NEVER, "aldrig", "never")                                                                               \
    X(WIFI_CHANGE, "Byt nätverk", "Change network")                                                                \
    X(WIFI_FORGET, "Glöm", "Forget")                                                                               \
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
    X(TAP_TO_STOP, "Tryck för att stoppa", "Tap to stop")                                                          \
    X(SND_RANGE, "Omfång", "Range")                                                                                \
    X(SND_RANGE_1, "Två oktaver, E5 till E7", "Two octaves, E5 to E7")                                             \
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

// User-facing strings in Swedish (default) and English.
//
// Where a string is in the design's sv/en table (Figma, section 5), the key
// is that table's key with dots as underscores (settings.title ->
// SETTINGS_TITLE) and the wording matches it. The rest are PoC-only.
// Swedish weekdays and months are lowercase; use capitalizeFirst() at the
// start of a line.
//
// Strings are plain UTF-8, in letters the pixel fonts have
// (art/pixel_v3/fonts). Some are printf formats - keep the % specifiers the same in every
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
    X(COMMON_ON, "PÅ", "ON")                                                                                       \
    X(COMMON_OFF, "AV", "OFF")                                                                                     \
    X(COMMON_OFF_TILE, "Av", "Off")                                                                                \
    /* Set alarm (E2) */                                                                                           \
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
    X(SHOW_SHAKEN_1, "OJ!", "WHOA!")                                                                               \
    X(SHOW_SHAKEN_2, "OJ OJ!", "WHOOOA!")                                                                          \
    X(SHOW_SHAKEN_3, "OJ OJ OJ!", "WHOOOOOA!")                                                                     \
    X(SHOW_SNOOZE_BUTTON, "Snooza", "Snooze")                                                                      \
    X(SHOW_SNOOZE_MORE, "fem minuter till", "five more minutes")                                                   \
    /* The theremin (a toy, from the developer tools) */                                                         \
    X(THEREMIN_HINT_1, "Vifta med handen vid", "Wave your hand by the")                                            \
    X(THEREMIN_HINT_2, "sensorn på sidan", "sensor on the side")                                                   \
    X(DEV_THEREMIN, "Theremin", "Theremin")                                                                        \
    X(SHOW_SNOOZING, "OK… fem minuter till…", "OK… five more minutes…")                                            \
    X(SHOW_DONE, "DU ÄR UPPE!", "YOU'RE UP!")                                                                      \
    /* Settings (M2) */                                                                                            \
    X(SETTINGS_MENU_TITLE, "Inställningar", "Settings")                                                          \
    X(SETTINGS_VOLUME, "Volym", "Volume")                                                                          \
    X(SETTINGS_TUNE, "Melodi", "Tune")                                                                             \
    X(SETTINGS_WILD, "Hur vild?", "How wild?")                                                                     \
    X(SETTINGS_WILD_CALM, "Lugn", "Calm")                                                                          \
    X(SETTINGS_WILD_SILLY, "Busig", "Silly")                                                                       \
    X(SETTINGS_WILD_WILD, "VILD!", "WILD!")                                                                        \
    X(SETTINGS_LANGUAGE, "Språk", "Language")                                                                      \
    X(SETTINGS_SUNRISE, "Gryningsljus", "Sunrise light")                                                           \
    X(SETTINGS_ALARM, "Alarmet", "Alarm")                                                                          \
    X(SETTINGS_SHAKE, "Skaka klockan", "Shake it")                                                                 \
    X(SETTINGS_SHAKE_HELP, "När den ringer, för att\nstänga av larmet",                                           \
      "When it rings, to turn\noff the alarm")                                                                     \
    /* Settings pages (G2a-G2e) */                                                                                 \
    X(VOLUME_TITLE, "Hur högt?", "How loud?")                                                                  \
    X(VOLUME_OFF, "Av", "Off")                                                                                     \
    X(VOLUME_LOW, "Låg", "Low")                                                                                    \
    X(VOLUME_NORMAL, "Normal", "Normal")                                                                           \
    X(VOLUME_OFF_SUB, "tyst", "silent")                                                                            \
    X(VOLUME_LOW_SUB, "viska", "whisper")                                                                          \
    X(VOLUME_NORMAL_SUB, "SKRIK!", "SHOUT!")                                                                       \
    X(VOLUME_TEST, "Testa!", "Test!")                                                                              \
    X(TUNE_TITLE, "Vilken låt?", "Tune")                                                                \
    X(TUNE_PLAY, "Spela!", "Play!")                                                                                \
    /* "Gör musik": her own songs (K1-K4) */                                                                       \
    X(MUSIC_TITLE, "Gör musik", "Make music")                                                                      \
    X(MUSIC_TITLE_SHORT, "Gör musik", "Music") /* beside the page button */                                        \
    X(MUSIC_NEW, "Ny låt", "New song")                                                                             \
    X(MUSIC_EMPTY, "Inga låtar än", "No songs yet")                                                                \
    X(MUSIC_FULL, "Fullt! Ta bort en låt", "Full! Delete a song")                                                  \
    X(MUSIC_SONG_NAME, "Min låt %d", "Song %d")                                                                    \
    X(MUSIC_NOTE_NAMES, "FEDCHAGFEDCHAGF", "FEDCBAGFEDCBAGF") /* from the top; B is H in Swedish */                \
    X(MUSIC_SLOW, "LUGN", "SLOW")                                                                                  \
    X(MUSIC_MEDIUM, "LAGOM", "MEDIUM")                                                                             \
    X(MUSIC_FAST, "SNABB", "FAST")                                                                                 \
    X(MUSIC_SETTINGS, "Justera", "Adjust")                                                                         \
    X(MUSIC_TEMPO, "Tempo", "Tempo")                                                                               \
    X(MUSIC_LENGTH, "Längd", "Length")                                                                             \
    X(MUSIC_BARS, "TAKTER", "BARS")                                                                                \
    X(MUSIC_SWING, "Swing", "Swing")                                                                               \
    X(MUSIC_SWING_OFF, "AV", "OFF")                                                                                \
    X(MUSIC_SWING_SOME, "LITE", "A LITTLE")                                                                        \
    X(MUSIC_SWING_LOTS, "MYCKET", "A LOT")                                                                         \
    X(MUSIC_BEAT, "Takt", "Beat")                                                                                  \
    X(MUSIC_BEAT_NORMAL, "VANLIG", "NORMAL")                                                                       \
    X(MUSIC_BEAT_WALTZ, "VALS", "WALTZ")                                                                           \
    X(MUSIC_OCTAVES, "Oktaver", "Octaves")                                                                         \
    X(MUSIC_OCTAVES_ONE, "EN", "ONE")                                                                              \
    X(MUSIC_OCTAVES_TWO, "TVÅ", "TWO")                                                                             \
    X(MUSIC_CHANGE, "Ändra", "Change")                                                                             \
    X(MUSIC_RENAME, "Byt namn", "Rename")                                                                          \
    X(MUSIC_NAME_FULL, "Nu är det fullt! Tryck på klar", "That's full! Press done")                                  \
    X(MUSIC_NAME_HEADING, "Vad heter låten?", "What's it called?")                                                 \
    X(MUSIC_WAKE_ME, "Väck mig med den", "Wake me with it")                                                        \
    X(MUSIC_WAKES, "Den väcker dig!", "It wakes you!")                                                             \
    X(MUSIC_TOO_FEW, "Lägg minst 4 toner", "Add at least 4 notes")                                                 \
    X(MUSIC_DELETE_TITLE, "Ta bort låten?", "Delete song?")                                                        \
    X(MUSIC_DELETE_1, "försvinner", "will be gone")                                                                \
    X(MUSIC_DELETE_2, "för alltid", "forever")                                                                     \
    X(MUSIC_KEEP, "Nej, spara den", "No, keep it")                                                                 \
    X(MUSIC_DELETE, "Ja, ta bort", "Yes, delete")                                                                  \
    /* The app page (M1) and its games (L1-L5) */                                                                   \
    X(TITLE_START, "START", "START")                                                                                \
    X(TITLE_GO_ON, "FORTSÄTT", "CARRY ON")                                                                          \
    X(APPS_MATHS, "Matte", "Maths")                                                                                 \
    X(APPS_ASK, "Fråga", "Ask")                                                                                     \
    X(APPS_WEATHER, "Väder", "Weather")                                                                             \
    X(APPS_MUSIC, "Musik", "Music")                                                                                 \
    X(APPS_RITA, "Rita", "Draw")                                                                                    \
    X(APPS_MEMORY, "Memory", "Memory")                                                                              \
    X(APPS_SOLITAIRE, "Patiens", "Solitaire")                                                                       \
    X(APPS_BLOCKS, "Klossar", "Blocks")                                                                             \
    X(APPS_QUIZ, "Pappa frågar", "Dad asks")                                                                        \
    X(APPS_GAMES, "Spel", "Games")                                                                                  \
    X(APPS_SETTINGS, "Ändra", "Settings")                                                                           \
    /* Rita (B1-B5) */                                                                                              \
    X(RITA_FREE, "Fritt", "Free")                                                                                   \
    X(RITA_MIRROR, "Spegel", "Mirror")                                                                              \
    X(RITA_TREE, "Julgran", "Tree")                                                                                 \
    X(RITA_DRESS, "Klä på", "Dress")                                                                                \
    X(RITA_LIGHT, "Tänd granen!", "Light it up!")                                                                   \
    X(RITA_HANG, "Tryck där\nden ska\nhänga", "Tap where\nit should\nhang")                                         \
    X(RITA_DRAG, "Dra med\nfingret", "Drag your\nfinger")                                                           \
    X(RITA_ERASE, "Sudda allt", "Erase all")                                                                        \
    X(RITA_TWO, "Ett streck blir två", "One line makes two")                                                        \
    X(RITA_FOUR, "Ett streck blir fyra", "One line makes four")                                                     \
    X(RITA_TEN, "Ett streck blir tio", "One line makes ten")                                                        \
    X(RITA_SIXTEEN, "Ett streck blir sexton", "One line makes sixteen")                                             \
    X(RITA_CABLE, "Sätt i sladden!", "Plug it in!")                                                                 \
    X(RITA_CABLE_WHY, "Då följer pennan bättre.", "The pen works better.")                                          \
    X(ASK_IDLE, "Ställ en\nfråga och\nskaka mig!", "Ask me a\nquestion\nand shake!")                                \
    X(ASK_AGAIN_1, "Skaka", "Shake")                                                                                \
    X(ASK_AGAIN_2, "igen!", "again!")                                                                               \
    X(ANSWER_YES_1, "Ja!", "Yes!")                                                                                  \
    X(ANSWER_YES_2, "Absolut!", "Absolutely!")                                                                      \
    X(ANSWER_YES_3, "Jajja-\nmänsan!", "You bet!")                                                                  \
    X(ANSWER_YES_4, "100\nprocent!", "100\npercent!")                                                               \
    X(ANSWER_YES_5, "Jag\nlovar!", "I\npromise!")                                                                   \
    X(ANSWER_YES_6, "Själv-\nklart!", "Of\ncourse!")                                                                \
    X(ANSWER_YES_7, "Japp!", "Yep!")                                                                                \
    X(ANSWER_YES_8, "Japp,\njapp,\njapp!", "Yep,\nyep,\nyep!")                                                      \
    X(ANSWER_YES_9, "Såklart!", "Sure!")                                                                            \
    X(ANSWER_YES_10, "Ja, ja\noch JA!", "Yes, yes\nand YES!")                                                       \
    X(ANSWER_YES_11, "Bergis!", "For\nsure!")                                                                       \
    X(ANSWER_YES_12, "Utan\ntvekan!", "No doubt\nabout it!")                                                        \
    X(ANSWER_YES_13, "Det kan\ndu ge dig\npå!", "You can\nbet on\nit!")                                             \
    X(ANSWER_YES_14, "Jodå!", "Oh yes!")                                                                            \
    X(ANSWER_YES_15, "Kulan\nsäger\nJA!", "The ball\nsays\nYES!")                                                   \
    X(ANSWER_YES_16, "Stjärnorna\nsäger ja!", "The stars\nsay yes!")                                                \
    X(ANSWER_YES_17, "Ja, för\nbövelen!", "Yes, by\nthunder!")                                                      \
    X(ANSWER_YES_18, "Prutt-\nsäkert!", "As sure\nas farts\nsmell!")                                                \
    X(ANSWER_YES_19, "Ja, sa\nkatten!", "Yes, said\nthe cat!")                                                      \
    X(ANSWER_YES_20, "Bomb-\nsäkert!", "Rock\nsolid\nyes!")                                                         \
    X(ANSWER_YES_21, "Säkert som\nfredags-\nmys!", "Sure as\nFriday\ntreats!")                                      \
    X(ANSWER_YES_22, "Tusen\ngånger\nja!", "A thousand\ntimes\nyes!")                                               \
    X(ANSWER_YES_23, "Oj, ja!", "Oh wow,\nyes!")                                                                    \
    X(ANSWER_YES_24, "Mm-hm!", "Mm-hm!")                                                                            \
    X(ANSWER_YES_25, "Ja, det\nsvär jag\npå!", "Yes, I\nswear!")                                                    \
    X(ANSWER_YES_26, "Jajjavovve!", "Yes siree!")                                                                   \
    X(ANSWER_YES_27, "Klart som\nkorvspad!", "Clear as\nday, yes!")                                                 \
    X(ANSWER_YES_28, "Hurra,\nja!", "Hooray,\nyes!")                                                                \
    X(ANSWER_YES_29, "Yes box!", "Okey\ndokey!")                                                                    \
    X(ANSWER_YES_30, "Gissa\nom!", "You\nguessed\nit: yes!")                                                        \
    X(ANSWER_NO_1, "Nej!", "No!")                                                                                   \
    X(ANSWER_NO_2, "Aldrig\ni livet!", "Not in a\nmillion\nyears!")                                                 \
    X(ANSWER_NO_3, "Nix pix!", "No way!")                                                                           \
    X(ANSWER_NO_4, "Absolut\ninte.", "Absolutely\nnot.")                                                            \
    X(ANSWER_NO_5, "VA?!\nNej!", "WHAT?!\nNo!")                                                                     \
    X(ANSWER_NO_6, "Nä!", "Nah!")                                                                                   \
    X(ANSWER_NO_7, "Nope!", "Nope!")                                                                                \
    X(ANSWER_NO_8, "Nej, nej\noch NEJ!", "No, no\nand NO!")                                                         \
    X(ANSWER_NO_9, "Inte en\nchans!", "Not a\nchance!")                                                             \
    X(ANSWER_NO_10, "Kulan\nsäger\nnej!", "The ball\nsays\nno!")                                                    \
    X(ANSWER_NO_11, "Stjärnorna\nsäger nej.", "The stars\nsay no.")                                                 \
    X(ANSWER_NO_12, "Nej,\ntyvärr.", "Sorry,\nno.")                                                                 \
    X(ANSWER_NO_13, "Nääääj!", "Nooooo!")                                                                           \
    X(ANSWER_NO_14, "Glöm\ndet!", "Forget\nit!")                                                                    \
    X(ANSWER_NO_15, "När grisar\nkan flyga!", "When\npigs\nfly!")                                                   \
    X(ANSWER_NO_16, "Nej, sa\nhunden!", "No, said\nthe dog!")                                                       \
    X(ANSWER_NO_17, "Blä,\nnej!", "Yuck,\nno!")                                                                     \
    X(ANSWER_NO_18, "Ajabaja,\nnej!", "Uh-uh,\nno!")                                                                \
    X(ANSWER_NO_19, "Icke, sa\nNicke!", "No go,\nJoe!")                                                             \
    X(ANSWER_NO_20, "Nej, det\nluktar\nprutt!", "No, that\nsmells\nof fart!")                                       \
    X(ANSWER_MAYBE_1, "Kanske!", "Maybe!")                                                                          \
    X(ANSWER_MAYBE_2, "Hmm...\nkanske!", "Hmm...\nmaybe!")                                                          \
    X(ANSWER_MAYBE_3, "Lite\ngrann!", "A little\nbit!")                                                             \
    X(ANSWER_MAYBE_4, "Både ja\noch nej!", "Both yes\nand no!")                                                     \
    X(ANSWER_MAYBE_5, "Nja...", "Well...")                                                                          \
    X(ANSWER_MAYBE_6, "Troligen!", "Probably!")                                                                     \
    X(ANSWER_MAYBE_7, "Troligen\ninte.", "Probably\nnot.")                                                          \
    X(ANSWER_MAYBE_8, "Jag tror\ndet!", "I think\nso!")                                                             \
    X(ANSWER_MAYBE_9, "Jag tror\ninte\ndet.", "I don't\nthink\nso.")                                                \
    X(ANSWER_MAYBE_10, "Bara på\ntisdagar!", "Only on\nTuesdays!")                                                  \
    X(ANSWER_MAYBE_11, "Ja...\neller\nnej!", "Yes...\nor no!")                                                      \
    X(GAMES_GO_ON, "Vidare!", "Go on!")                                                                             \
    X(GAMES_BACK, "Tillbaka", "Back")                                                                               \
    X(MEMORY_PAIR, "Ett par!", "A pair!")                                                                           \
    X(MEMORY_WON, "ALLA PAR!", "ALL PAIRS!")                                                                        \
    X(MEMORY_TRIES, "på %d försök", "in %d tries")                                                                  \
    X(MEMORY_RIVAL_DAD, "Pappa", "Dad")                                                                             \
    X(MEMORY_RIVAL_MOA, "Mamma", "Mom")                                                                             \
    X(MEMORY_DAD_IS, "glömsk", "forgetful")                                                                         \
    X(MEMORY_MOA_IS, "minns bra", "sharp")                                                                          \
    X(MEMORY_ALONE, "Själv", "Solo")                                                                                \
    X(MEMORY_BEST, "rekord %d försök", "best %d tries")                                                             \
    X(MEMORY_NO_BEST, "6 par", "6 pairs")                                                                           \
    X(MEMORY_YOU_WON, "DU VANN!", "YOU WON!")                                                                       \
    X(MEMORY_DRAW, "LIKA!", "A DRAW!")                                                                              \
    X(MEMORY_DAD_WON, "PAPPA VANN?!", "DAD WON?!")                                                                  \
    X(MEMORY_MOA_WON, "MAMMA VANN!", "MOM WON!")                                                                    \
    X(MEMORY_DAD_LINE_1, "Jag bara", "I just")                                                                      \
    X(MEMORY_DAD_LINE_2, "gissade!", "guessed!")                                                                    \
    X(MEMORY_MOA_LINE_1, "Bra", "Good")                                                                             \
    X(MEMORY_MOA_LINE_2, "kämpat!", "game!")                                                                        \
    X(MEMORY_DAD_HER_TURN_1, "Din tur!", "Your turn!")                                                              \
    X(MEMORY_DAD_HER_PAIR_1, "Va?! Hur då?", "What?! How?")                                                         \
    X(MEMORY_DAD_HER_PAIR_2, "Nybörjartur!", "Lucky you!")                                                          \
    X(MEMORY_DAD_HER_PAIR_3, "Hallå! Mitt par!", "Hey! My pair!")                                                   \
    X(MEMORY_DAD_HER_MISS_1, "Så nära!", "So close!")                                                               \
    X(MEMORY_DAD_HER_MISS_2, "Oj, oj, oj!", "Oh dear!")                                                             \
    X(MEMORY_DAD_MY_TURN_1, "Min tur!", "My turn!")                                                                 \
    X(MEMORY_DAD_MY_TURN_2, "Se och lär!", "Watch this!")                                                           \
    X(MEMORY_DAD_THINK_1, "Hmm... jag vet!", "Hmm... I know!")                                                      \
    X(MEMORY_DAD_THINK_2, "Den är här!", "It is here!")                                                             \
    X(MEMORY_DAD_PAIR_1, "HA! Geni!", "HA! Genius!")                                                                \
    X(MEMORY_DAD_PAIR_2, "Lätt som en plätt!", "Easy peasy!")                                                       \
    X(MEMORY_DAD_MISS_1, "Vem flyttade det?", "Who moved it?")                                                      \
    X(MEMORY_DAD_MISS_2, "Den låg ju här!", "It was here!")                                                         \
    X(MEMORY_DAD_MISS_3, "Jag blinkade!", "I blinked!")                                                             \
    X(MEMORY_MOA_HER_TURN_1, "Din tur!", "Your turn!")                                                              \
    X(MEMORY_MOA_HER_PAIR_1, "Wow, snyggt!", "Wow, nice!")                                                          \
    X(MEMORY_MOA_HER_PAIR_2, "Oj, vad bra!", "So good!")                                                            \
    X(MEMORY_MOA_HER_MISS_1, "Nästan!", "Almost!")                                                                  \
    X(MEMORY_MOA_HER_MISS_2, "Nära!", "Close!")                                                                     \
    X(MEMORY_MOA_MY_TURN_1, "Min tur!", "My turn!")                                                                 \
    X(MEMORY_MOA_MY_TURN_2, "Nu jag!", "Now me!")                                                                   \
    X(MEMORY_MOA_THINK_1, "Hmm...", "Hmm...")                                                                       \
    X(MEMORY_MOA_THINK_2, "Jag tror...", "I think...")                                                              \
    X(MEMORY_MOA_PAIR_1, "Ett par till mig!", "A pair for me!")                                                     \
    X(MEMORY_MOA_PAIR_2, "Jippi!", "Yippee!")                                                                       \
    X(MEMORY_MOA_MISS_1, "Äsch!", "Oh no!")                                                                         \
    X(MEMORY_MOA_MISS_2, "Attans!", "Darn!")                                                                        \
    X(CARDS_JACK, "Kn", "J")                                                                                        \
    X(CARDS_QUEEN, "D", "Q")                                                                                        \
    X(CARDS_KING, "K", "K")                                                                                         \
    X(CARDS_UNDO, "Ångra", "Undo")                                                                                  \
    X(CARDS_TIP, "Tips", "Hint")                                                                                    \
    X(CARDS_NEW_TITLE, "Ny patiens?", "New game?")                                                                  \
    X(CARDS_LOST, "Den här försvinner då.", "This one will be lost.")                                               \
    X(CARDS_STUCK, "Inga drag kvar.", "No moves left.")                                                             \
    X(CARDS_NO, "Nej", "No")                                                                                        \
    X(CARDS_NEW, "Ny giv", "New game")                                                                              \
    X(CARDS_WON, "DU VANN!", "YOU WIN!")                                                                            \
    X(CARDS_ALL, "alla 52 korten", "all 52 cards")                                                                  \
    X(MATHS_PICK, "Välj spel", "Pick a game")                                                                       \
    X(MATHS_PRACTICE, "Öva", "Train")                                                                               \
    X(MATHS_PRACTICE_IS, "10 tal i lugn takt", "10 calm questions")                                                 \
    X(MATHS_BLITZ, "Blixt", "Blitz")                                                                                \
    X(MATHS_BLITZ_IS, "Slå pappas rekord", "Beat dad's record")                                                     \
    X(MATHS_DUEL, "Duell", "Duel")                                                                                  \
    X(MATHS_DUEL_IS, "Först till 10 rätt", "First to 10 right")                                                     \
    X(MATHS_HOW_MANY, "Hur många?", "How many?")                                                                    \
    X(MATHS_ALMOST, "Nästan!", "Almost!")                                                                           \
    X(MATHS_RIGHT_OF, "%d AV 10!", "%d OF 10!")                                                                     \
    X(MATHS_READY, "KLARA", "READY")                                                                                \
    X(MATHS_STEADY, "FÄRDIGA", "STEADY")                                                                            \
    X(MATHS_GO, "GÅ!", "GO!")                                                                                       \
    X(MATHS_FIRST_HOME, "Först i mål!", "First home!")                                                              \
    X(MATHS_TIME, "%d,%d s", "%d.%d s")                                                                             \
    X(MATHS_STEPS_LEFT, "%d kvar", "%d left")                                                                       \
    X(MATHS_UM, "öh...", "um...")                                                                                   \
    X(MATHS_NEW_RECORD, "NYTT REKORD!", "NEW RECORD!")                                                              \
    X(MATHS_PAST_RECORD, "REKORD!", "RECORD!")                                                                      \
    X(MATHS_YOU_WIN, "DU VANN!", "YOU WIN!")                                                                        \
    X(MATHS_SO_CLOSE, "SÅ NÄRA!", "SO CLOSE!")                                                                      \
    X(MATHS_WELL_PLAYED, "BRA KÄMPAT!", "WELL PLAYED!")                                                             \
    X(MATHS_NEW_LEVEL, "NIVÅ %d!", "LEVEL %d!")                                                                     \
    X(MATHS_ALL_TEN, "ALLA TIO!", "ALL TEN!")                                                                       \
    X(MATHS_ALL, "ALLA 30!", "ALL 30!")                                                                             \
    X(MATHS_CROWNED, "Kronan är din!", "You're crowned!")                                                           \
    X(QUIZ_WHO, "Vem spelar?", "Who's playing?")                                                                    \
    X(QUIZ_ALONE_BEST, "ditt rekord: %d", "your best: %d")                                                          \
    X(QUIZ_ALONE_FIRST, "samla stjärnor", "collect the stars")                                                      \
    X(QUIZ_MOM, "Mot Mamma", "Beat Mom")                                                                            \
    X(QUIZ_MOM_IS, "chansar ibland", "guesses a bit")                                                               \
    X(QUIZ_TWO, "Två spelare", "Two players")                                                                       \
    X(QUIZ_TWO_IS, "ni turas om", "take turns")                                                                     \
    X(QUIZ_LEVEL_1, "Lätt", "Easy")                                                                                 \
    X(QUIZ_LEVEL_2, "Mellan", "Medium")                                                                             \
    X(QUIZ_LEVEL_3, "Svårt", "Hard")                                                                                \
    X(QUIZ_ANIMALS, "DJUR", "ANIMALS")                                                                              \
    X(QUIZ_WORLD, "VÄRLDEN", "WORLD")                                                                               \
    X(QUIZ_MUSIC, "MUSIK", "MUSIC")                                                                                 \
    X(QUIZ_SPACE, "RYMDEN", "SPACE")                                                                                \
    X(QUIZ_BODY, "KROPPEN", "BODY")                                                                                 \
    X(QUIZ_FOOD, "MATEN", "FOOD")                                                                                   \
    X(QUIZ_STORIES, "SAGOR", "STORIES")                                                                             \
    X(QUIZ_HISTORY, "HISTORIA", "HISTORY")                                                                          \
    X(QUIZ_MOVIES, "FILM", "MOVIES")                                                                                \
    X(QUIZ_SCIENCE, "LABBET", "SCIENCE")                                                                            \
    X(QUIZ_PICK, "Välj en fråga!", "Pick a question!")                                                              \
    X(QUIZ_PICK_HER, "Din tur att välja!", "Your turn to pick!")                                                    \
    X(QUIZ_PICK_MOM, "Mamma väljer!", "Mom picks!")                                                                 \
    X(QUIZ_PICK_STAR, "Stjärnan väljer!", "The star picks!")                                                        \
    X(QUIZ_PICK_CAT, "Katten väljer!", "The cat picks!")                                                            \
    X(QUIZ_RIGHT_1, "Rätt!", "Right!")                                                                              \
    X(QUIZ_RIGHT_2, "Helt rätt!", "Spot on!")                                                                       \
    X(QUIZ_RIGHT_3, "Vilket geni!", "Genius!")                                                                      \
    X(QUIZ_MOM_RIGHT_1, "Rätt, Mamma!", "Right, Mom!")                                                              \
    X(QUIZ_MOM_RIGHT_2, "Mamma kan!", "Mom knows!")                                                                 \
    X(QUIZ_CHANCE_HER, "Fel! Nu får du\nchansen!", "Wrong! Now it is\nyour chance!")                                \
    X(QUIZ_CHANCE_MOM, "Nästan! Nu får\nMamma chansen.", "Almost! Now Mom\ngets a chance.")                         \
    X(QUIZ_CHANCE_STAR, "Nästan! Stjärnan\nfår chansen.", "Almost! Now the\nstar gets a try.")                      \
    X(QUIZ_CHANCE_CAT, "Nästan! Nu får\nkatten chansen.", "Almost! Now the\ncat gets a try.")                       \
    X(QUIZ_MOM_SAYS_1, "Vad säger\nMamma?", "What does\nMom say?")                                                  \
    X(QUIZ_MOM_SAYS_2, "Mamma tänker\nså det knakar.", "Mom is thinking\nreally hard.")                             \
    X(QUIZ_NOBODY, "Klurigt!", "Tricky!")                                                                           \
    X(QUIZ_ALONE_WRONG, "Nästan!", "Almost!")                                                                       \
    X(QUIZ_STAR_WON, "STJÄRNAN VANN!", "THE STAR WON!")                                                             \
    X(QUIZ_CAT_WON, "KATTEN VANN!", "THE CAT WON!")                                                                 \
    X(QUIZ_DONE, "BRA SVARAT!", "WELL DONE!")                                                                       \
    X(QUIZ_STARS, "%d av %d stjärnor", "%d of %d stars")                                                            \
    X(MATHS_A_CUP, "EN POKAL!", "A CUP!")                                                                           \
    X(MATHS_LIST, "TOPPLISTA", "HIGH SCORES")                                                                       \
    X(MATHS_NEW_IS, "Nytt: %s", "New: %s")                                                                          \
    X(MATHS_LEVEL_1, "Räkna", "Counting")                                                                           \
    X(MATHS_LEVEL_2, "Plus till 10", "Plus to 10")                                                                  \
    X(MATHS_LEVEL_3, "Minus till 10", "Minus to 10")                                                                \
    X(MATHS_LEVEL_4, "Plus till 20", "Plus to 20")                                                                  \
    X(MATHS_LEVEL_5, "Minus till 20", "Minus to 20")                                                                \
    X(MATHS_LEVEL_6, "Tiokompisar", "Make ten")                                                                     \
    X(MATHS_LEVEL_7, "Upp till 100", "Up to 100")                                                                   \
    X(MATHS_LEVEL_8, "Gånger", "Times")                                                                             \
    X(MATHS_LEVEL_9, "Delat", "Sharing")                                                                            \
    X(MATHS_LEVEL_10, "Allt möjligt", "Mixed")                                                                      \
    X(BLOCKS_LEVEL, "Nivå %d", "Level %d")                                                                          \
    X(BLOCKS_MOVES, "%d drag!", "%d moves!")                                                                        \
    X(BLOCKS_MOVES_OF, "%d drag, minst är %d", "%d moves, best is %d")                                              \
    X(BLOCKS_WORLD_1, "Ängen", "Meadow")                                                                            \
    X(BLOCKS_WORLD_2, "Skogen", "Forest")                                                                           \
    X(BLOCKS_WORLD_3, "Stranden", "Beach")                                                                          \
    X(BLOCKS_WORLD_4, "Fjällen", "Mountains")                                                                       \
    X(BLOCKS_WORLD_5, "Staden", "City")                                                                             \
    X(BLOCKS_WORLD_6, "Öknen", "Desert")                                                                            \
    X(BLOCKS_WORLD_7, "Slottet", "Castle")                                                                          \
    X(BLOCKS_WORLD_8, "Rymden", "Space")                                                                            \
    X(BLOCKS_EXIT, "UT", "OUT")                                                                                     \
    X(BLOCKS_HELP, "Hjälp mig ut!", "Help me out!")                                                                 \
    X(BLOCKS_OKAY, "Okej!", "Okay!")                                                                                \
    X(BLOCKS_WON, "UTE!", "OUT!")                                                                                   \
    X(WILD_CALM_SUB, "inget roligt", "nothing fun")                                                                \
    X(WILD_SILLY_SUB, "lite tokigt", "a bit silly")                                                                \
    X(WILD_WILD_SUB, "ALLT!", "ALL OF IT!")                                                                       \
    /* Tests */                                                                                                    \
    X(TESTS_TOUCH, "Pektest", "Touch test")                                                                        \
    X(TESTS_EDGE, "Kanttest", "Edge test")                                                                         \
    /* Settings split: hers vs SYSTEM */                                                                           \
    X(SETTINGS_TECH, "System", "System")                                                                           \
    X(SETTINGS_CHARACTER, "Vem väcker?", "Who wakes?")                                                         \
    X(CHARACTER_DAD, "Pappa", "Dad")                                                                               \
    X(CHARACTER_MOA, "Mamma", "Mom")                                                                               \
    X(TECH_WIFI, "Wi-Fi", "Wi-Fi")                                                                                 \
    X(TECH_NIGHT, "Nattläge", "Night mode")                                                                        \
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
    X(NIGHT_NOTE_DUSK_HOUR, "Skymningen\nbörjar en\ntimme innan", "Dusk starts\nan hour\nbefore")              \
    X(NIGHT_NOTE_DUSK, "Skymningen\nbörjar\n%s innan", "Dusk starts\n%s\nbefore")                              \
    X(NIGHT_NOTE_DAWN_HOUR, "Sen kommer\ngryningen\nen timme", "Then dawn\ncomes for\nan hour")                \
    X(NIGHT_NOTE_DAWN, "Sen kommer\ngryningen\n%s", "Then dawn\ncomes for\n%s")                                \
    X(NIGHT_NOTE_NO_DUSK, "Ingen\nskymning\nföre natten", "No dusk\nbefore\nthe night")                        \
    X(NIGHT_NOTE_NO_DAWN, "Ingen\ngryning\nefter natten", "No dawn\nafter\nthe night")                         \
    X(TECH_CLOCK, "Klockan", "Clock time")                                                                         \
    X(TECH_CLOCK_MANUAL, "manuell", "manual")                                                                      \
    X(TECH_UPDATE, "Uppdatering", "Update")                                                                        \
    X(TECH_LOCATION, "Plats", "Location")                                                                          \
    X(TECH_RESET, "Återställ", "Reset")                                                                            \
    X(TECH_ADVANCED, "Avancerat", "Advanced")                                                                      \
    X(TECH_LIGHT, "Ljus", "Light")                                                                                 \
    X(LIGHT_AUTO, "Auto-ljus", "Auto light")                                                                       \
    X(LIGHT_WAVE, "Vinka för ljus", "Wave for light")                                                                \
    X(LIGHT_WAVE_HELP, "Vinka vid sensorn på sidan\nså tänds lampan", "Wave by the side sensor\nto turn on the light") \
    X(LIGHT_SUNRISE_HELP, "Lampan tänds sakta när\nklockan ringer", "The light comes on slowly\nwhen the alarm rings") \
    X(LIGHT_AUTO_HELP, "Vid laddning: svagt sken\ni mörker, av i dagsljus", "Charging: soft glow in\nthe dark, off in daylight") \
    X(DEV_MODE, "Utvecklarläge", "Developer mode")                                                                 \
    X(DEV_TITLE, "Utvecklare", "Developer")                                                                    \
    X(DEV_RUN_SETUP, "Kör guiden", "Run setup")                                                                    \
    X(DEV_PHASE, "Dygnstid", "Time of day")                                                                    \
    X(DEV_PHASE_AUTO, "auto", "auto")                                                                              \
    X(DEV_PHASE_DAY, "dag", "day")                                                                                 \
    X(DEV_PHASE_DUSK, "skymning", "dusk")                                                                          \
    X(DEV_PHASE_NIGHT, "natt", "night")                                                                            \
    X(DEV_PHASE_DAWN, "gryning", "dawn")                                                                           \
    X(DEV_START_ALARM, "Starta alarmet", "Start the alarm")                                                    \
    X(DEV_TESTS, "Tester", "Tests")                                                                                \
    X(DEV_WEATHER, "Väder", "Weather")                                                                             \
    X(DEV_WEATHER_REAL, "riktigt", "real")                                                                     \
    X(DEV_WEATHER_NONE, "inget", "none")                                                                           \
    X(DEV_WEATHER_SUN, "sol", "sun")                                                                               \
    X(DEV_WEATHER_CLOUDS, "moln", "clouds")                                                                        \
    X(DEV_WEATHER_RAIN, "regn", "rain")                                                                            \
    X(DEV_WEATHER_SNOW, "snö", "snow")                                                                             \
    X(DEV_WEATHER_PARTLY, "halvklart", "partly")                                                                   \
    X(DEV_WEATHER_FOG, "dimma", "fog")                                                                             \
    X(DEV_WEATHER_THUNDER, "åska", "thunder")                                                                      \
    X(DEV_WEATHER_WIND, "blåsigt", "wind")                                                                         \
    X(WEATHER_DAYS_TITLE, "Vädret ute", "Outside")                                                                 \
    X(WEATHER_TODAY, "I dag", "Today")                                                                             \
    X(WEATHER_OUTSIDE, "Ute", "Out")                                                                               \
    X(WEATHER_INSIDE, "Inne", "In")                                                                                \
    X(WEATHER_SUNNY, "Soligt", "Sunny")                                                                            \
    X(WEATHER_CLEAR, "Klart", "Clear")                                                                             \
    X(WEATHER_PARTLY, "Halvklart", "Partly cloudy")                                                                \
    X(WEATHER_CLOUDY, "Molnigt", "Cloudy")                                                                         \
    X(WEATHER_FOG, "Dimmigt", "Foggy")                                                                             \
    X(WEATHER_RAIN, "Regnar", "Raining")                                                                           \
    X(WEATHER_SNOW, "Snöar", "Snowing")                                                                            \
    X(WEATHER_THUNDER, "Åskar", "Thunder")                                                                         \
    X(WEATHER_COLDER, ", känns kallare", ", feels colder")                                                         \
    X(WEATHER_WINDY, ", blåsigt", ", windy")                                                                       \
    X(WEATHER_WARM, " och varmt", " and warm")                                                                     \
    X(WEAR_HALSDUK, "HALSDUK", "SCARF")                                                                            \
    X(WEAR_JACKA, "JACKA", "JACKET")                                                                               \
    X(WEAR_KANGOR, "KÄNGOR", "BOOTS")                                                                              \
    X(WEAR_KEPS, "KEPS", "CAP")                                                                                    \
    X(WEAR_MOSSA, "MÖSSA", "HAT")                                                                                  \
    X(WEAR_OVERALL, "OVERALL", "SNOWSUIT")                                                                         \
    X(WEAR_REGNJACKA, "REGNJACKA", "RAINCOAT")                                                                     \
    X(WEAR_SHORTS, "SHORTS", "SHORTS")                                                                             \
    X(WEAR_SKOR, "SKOR", "SHOES")                                                                                  \
    X(WEAR_SOLGLASOGON, "SOLBRILLOR", "SHADES")                                                                    \
    X(WEAR_STOVLAR, "STÖVLAR", "WELLIES")                                                                          \
    X(WEAR_T_SHIRT, "T-SHIRT", "T-SHIRT")                                                                          \
    X(WEAR_TROJA, "TRÖJA", "SWEATER")                                                                              \
    X(WEAR_VANTAR, "VANTAR", "MITTENS")                                                                            \
    X(WEATHER_RAIN_OR_SNOW, "REGN/SNÖ", "RAIN/SNOW")                                                               \
    X(WEATHER_LOW, "LÄGST", "LOW")                                                                                 \
    X(WEATHER_HIGH, "HÖGST", "HIGH")                                                                               \
    X(WEATHER_FETCHING_1, "Hämtar vädret", "Getting the weather")                                                  \
    X(WEATHER_FETCHING_2, "Strax klart", "Almost ready")                                                           \
    X(WEATHER_FETCHING_SHORT, "Hämtar…", "Loading…")                                                               \
    X(WEATHER_NO_WIFI_1, "Inget Wi-Fi just nu", "No Wi-Fi right now")                                              \
    X(WEATHER_NO_WIFI_2, "Vädret kommer sen", "Weather comes later")                                               \
    X(WEATHER_NO_WIFI_SHORT, "Inget Wi-Fi", "No Wi-Fi")                                                            \
    X(WEATHER_FAILED_1, "Inget väder just nu", "No weather right now")                                             \
    X(WEATHER_FAILED_2, "Försöker snart igen", "Trying again soon")                                                \
    X(WEATHER_FAILED_SHORT, "Inget än", "Nothing yet")                                                             \
    X(WEATHER_SOON, "Strax…", "Soon…")                                                                             \
    X(WEATHER_SOON_1, "Hämtar", "Getting")                                                                         \
    X(WEATHER_SOON_2, "vädret", "the weather")                                                                     \
    X(WEATHER_OH, "Oj då!", "Uh-oh!")                                                                              \
    X(WEATHER_OH_1, "Inget Wi-Fi", "No Wi-Fi")                                                                     \
    X(WEATHER_OH_2, "just nu", "right now")                                                                        \
    X(WEATHER_HMM, "Hmm…", "Hmm…")                                                                                 \
    X(WEATHER_HMM_1, "Vädret kom", "No weather")                                                                   \
    X(WEATHER_HMM_2, "inte fram", "this time")                                                                     \
    X(WEATHER_AGAIN, "Försök igen", "Try again")                                                                   \
    X(WEATHER_DAY_PARTLY, "Halvklart", "Some cloud")                                                               \
    X(WEATHER_DAY_FOG, "Dimma", "Fog")                                                                             \
    X(WEATHER_DAY_RAIN, "Regn", "Rain")                                                                            \
    X(WEATHER_DAY_SNOW, "Snöfall", "Snow")                                                                         \
    X(WEATHER_DAY_THUNDER, "Åska", "Thunder")                                                                      \
    X(WEATHER_DAY_WIND, "Blåsigt", "Windy")                                                                        \
    X(WEATHER_LOWEST, "Lägst %d°", "Low %d°")                                                                      \
    X(WEATHER_WIND_MS, "Vind %d m/s", "Wind %d m/s")                                                               \
    X(WEATHER_AT_NIGHT, "NATT", "NIGHT")                                                                           \
    X(WEATHER_MORNING, "MORGON", "MORNING")                                                                        \
    X(WEATHER_DAYTIME, "DAG", "DAY")                                                                               \
    X(WEATHER_EVENING, "KVÄLL", "EVENING")                                                                         \
    X(WEATHER_FEELS, "KÄNNS", "FEELS")                                                                             \
    X(WEATHER_RAIN_FACT, "REGN", "RAIN")                                                                           \
    X(WEATHER_SNOW_FACT, "SNÖ", "SNOW")                                                                            \
    X(WEATHER_SUNRISE, "SOL UPP", "SUNRISE")                                                                       \
    X(WEATHER_SUNSET, "SOL NER", "SUNSET")                                                                         \
    X(AIR_LEARNING, "Lär sig…", "Learning…")                                                                       \
    X(AIR_NO_ANSWER, "Inget svar", "No answer")                                                                    \
    X(AIR_TITLE, "Luften inne", "Inside air")                                                                      \
    X(AIR_LEARNING_1, "Klar om", "Ready in")                                                                       \
    X(AIR_LEARNING_2, "några dagar", "a few days")                                                                 \
    X(AIR_HMM_1, "Mätaren", "The sensor")                                                                          \
    X(AIR_HMM_2, "svarar inte", "is quiet")                                                                        \
    X(AIR_TEMP, "TEMPERATUR", "TEMPERATURE")                                                                       \
    X(AIR_HUMIDITY, "LUFTFUKT", "HUMIDITY")                                                                        \
    X(AIR_PRESSURE, "LUFTTRYCK", "PRESSURE")                                                                       \
    X(AIR_ABOUT_TEMP, "Temperatur", "Temp")                                                                        \
    X(AIR_TEMP_LOW, "SVALT", "COOL")                                                                               \
    X(AIR_TEMP_OK, "LAGOM", "JUST RIGHT")                                                                          \
    X(AIR_TEMP_HIGH, "VARMT", "WARM")                                                                              \
    X(AIR_TEMP_1, "Så varmt är rummet.", "This is how warm it is.")                                                \
    X(AIR_TEMP_2, "Det är lättast att sova", "A slightly cool room")                                               \
    X(AIR_TEMP_3, "när det är lite svalt.", "is easiest to sleep in.")                                             \
    X(AIR_ABOUT_HUMIDITY, "Luftfukt", "Humidity")                                                                  \
    X(AIR_HUMIDITY_LOW, "TORRT", "DRY")                                                                            \
    X(AIR_HUMIDITY_OK, "LAGOM", "JUST RIGHT")                                                                      \
    X(AIR_HUMIDITY_HIGH, "FUKTIGT", "DAMP")                                                                        \
    X(AIR_HUMIDITY_1, "Så fuktig är luften.", "This is how damp it is.")                                           \
    X(AIR_HUMIDITY_2, "Vid 100% blir det dimma.", "At 100% you get fog.")                                          \
    X(AIR_HUMIDITY_3, "På vintern är den torr.", "In winter it is dry.")                                           \
    X(AIR_ABOUT_PRESSURE, "Lufttryck", "Pressure")                                                                 \
    X(AIR_PRESSURE_LOW, "LÅGT", "LOW")                                                                             \
    X(AIR_PRESSURE_OK, "NORMALT", "NORMAL")                                                                        \
    X(AIR_PRESSURE_HIGH, "HÖGT", "HIGH")                                                                           \
    X(AIR_PRESSURE_1, "Så hårt trycker luften.", "How hard air presses.")                                          \
    X(AIR_PRESSURE_2, "Lågt: ofta regn.", "Low: often rain.")                                                      \
    X(AIR_PRESSURE_3, "Högt: ofta sol.", "High: often sun.")                                                       \
    X(AIR_OKAY, "Okej", "Okay")                                                                                    \
    X(ALARMS_EDIT, "Ändra alarm", "Edit alarm")                                                                    \
    X(ALARMS_NEW, "Nytt alarm", "New alarm")                                                                       \
    X(ALARMS_DELETE, "Ta bort", "Delete")                                                                          \
    X(ALARMS_DAYS, "Dagar", "Days")                                                                                 \
    X(ALARMS_WHICH_DAYS, "Vilka dagar?", "Which days?")                                                             \
    X(ALARMS_PICK_DAYS, "Välj dagar", "Pick days")                                                                  \
    X(ALARMS_EVERY_DAY, "Alla dagar", "Every day")                                                                  \
    X(ALARMS_TITLE, "Alarm", "Alarms")                                                                             \
    X(ALARMS_EMPTY, "Inga alarm än", "No alarms yet")                                                              \
    X(ALARMS_ALL_BUT, "Alla utom %s", "All but %s")                                                                 \
    X(ALARMS_SOME, "%d dagar", "%d days")                                                                           \
    X(ALARMS_ONCE, "Bara en gång", "Just once")                                                                     \
    X(TABS_ALARM, "ALARM", "ALARM")                                                                                \
    X(TABS_STOPWATCH, "STOPPUR", "STOPWATCH")                                                                      \
    X(TABS_TIMER, "TIMER", "TIMER")                                                                                \
    X(STOPWATCH_TITLE, "Stoppur", "Stopwatch")                                                                     \
    X(STOPWATCH_LAP, "Varv", "Lap")                                                                                \
    X(STOPWATCH_STOP, "Stopp", "Stop")                                                                             \
    X(STOPWATCH_RESET, "Nolla", "Reset")                                                                           \
    X(STOPWATCH_START, "Starta", "Start")                                                                          \
    X(STOPWATCH_LAP_TIME, "%d:%02d,%d", "%d:%02d.%d")                                                              \
    X(TIMER_TITLE, "Timer", "Timer")                                                                               \
    X(TIMER_PAUSE, "Pausa", "Pause")                                                                               \
    X(TIMER_RESUME, "Fortsätt", "Resume")                                                                          \
    X(TIMER_UP, "Tiden är ute!", "Time's up!")                                                                     \
    X(TIMER_MINUTES, "MIN", "MIN")                                                                                 \
    X(TIMER_SECONDS, "SEK", "SEC")                                                                                 \
    X(TIMER_AGAIN, "Igen", "Again")                                                                                \
    X(COMMON_CANCEL, "Avbryt", "Cancel")                                                                           \
    X(COMMON_DONE, "Klar!", "Done!")                                                                               \
    X(SETTINGS_WHO, "Vem väcker", "Who wakes")                                                                     \
    X(TECH_CLOCK_VALUE_AUTO, "auto", "auto")                                                                   \
    /* Location (T8), clock (T9), reset (T10) */                                                                   \
    X(CLOCKSET_AUTO, "Automatiskt", "Automatic")                                                          \
    X(CLOCKSET_NO_WIFI, "Inget Wi-Fi", "No Wi-Fi")                                                                 \
    X(CLOCKSET_SYNCED, "Ställd via Wi-Fi %s", "Set via Wi-Fi %s")                                                  \
    X(CLOCKSET_NOT_SYNCED, "Väntar på Wi-Fi…", "Waiting for Wi-Fi…")                                               \
    X(CLOCKSET_COL_DAY, "Dag", "Day")                                                                              \
    X(CLOCKSET_COL_MONTH, "Mån", "Mon")                                                                            \
    X(CLOCKSET_COL_YEAR, "År", "Year")                                                                             \
    X(CLOCKSET_COL_HOUR, "Tim", "Hr")                                                                              \
    X(CLOCKSET_COL_MINUTE, "Min", "Min")                                                                           \
    X(RESET_WARNING_TITLE, "Allt raderas!", "All is erased!")                                                  \
    X(RESET_WHAT_1, "Alarm, inställningar, Wi-Fi", "Alarms, settings, Wi-Fi")                                  \
    X(RESET_WHAT_2, "och stjärnor försvinner.", "and stars are erased.")                                       \
    X(RESET_LIKE_NEW, "Klockan blir som ny.", "The clock will be like new.")                                   \
    X(RESET_HOLD, "Håll inne i 3 sekunder", "Hold for 3 seconds")                                                  \
    /* First-time setup (O1-O6) */                                                                                 \
    X(SETUP_WIFI_QUESTION, "Ska vi använda Wi-Fi?", "Shall we use Wi-Fi?")                                         \
    X(SETUP_WIFI_WHY_1, "Då ställer jag klockan", "Then I set the clock")                                          \
    X(SETUP_WIFI_WHY_2, "och visar vädret, själv!", "and show the weather!")                                       \
    X(SETUP_WIFI_YES, "Ja!", "Yes!")                                                                               \
    X(SETUP_WIFI_YES_SUB, "välj nätverk", "pick your network")                                                     \
    X(SETUP_WIFI_NO, "Nej tack", "No thanks")                                                                      \
    X(SETUP_WIFI_NO_SUB, "utan Wi-Fi", "without Wi-Fi")                                                            \
    X(SETUP_WHERE, "Var bor du?", "Your town?")                                                                    \
    X(SETUP_ALARM, "Väckning", "Wake-up")                                                                          \
    X(SETUP_NEXT, "Nästa", "Next")                                                                                 \
    X(GIFT_START, "Dra och väck oss!", "Slide to wake us!")                                                        \
    X(GIFT_AWAKE, "GOD MORRRGON!", "GOOD MORNING!")                                                                \
    X(GIFT_TITLE, "Slå in", "Wrap it")                                                                             \
    X(GIFT_LIKE_NEW, "Klockan blir som ny!", "Like a new clock!")                                                  \
    X(GIFT_WHAT_1, "Låtar, spel, alarm och val", "Songs, games, alarms and")                                       \
    X(GIFT_WHAT_2, "försvinner. Wi-Fi och", "choices are erased. Wi-Fi")                                           \
    X(GIFT_WHAT_3, "födelsedagar finns kvar.", "and birthdays are kept.")                                          \
    X(GIFT_PACK, "Slå in som present", "Wrap as a gift")                                                          \
    X(SETUP_DONE, "NU KÖR VI!", "LET'S GO!")                                                                       \
    /* Wi-Fi (T4-T6) and the setup portal */                                                                       \
    X(WIFI_NOT_CONNECTED, "Inte ansluten", "Offline")                                                          \
    X(WIFI_CONNECTED, "Ansluten!", "Connected!")                                                               \
    X(WIFI_CONNECTING, "Ansluter…", "Connecting…")                                                                 \
    X(WIFI_FAILED, "Kunde inte ansluta", "Couldn't connect")                                                       \
    X(WIFI_WHY_1, "Med Wi-Fi ställer klockan", "With Wi-Fi the clock sets")                                    \
    X(WIFI_WHY_2, "tiden själv, visar vädret", "the time, shows weather")                                      \
    X(WIFI_WHY_3, "och kan uppdateras.", "and can be updated.")                                                \
    X(WIFI_CONNECT_PICK, "Välj nätverk", "Pick a network")                                                         \
    X(WIFI_OFFLINE_OK, "Klockan fungerar ändå.", "The clock works anyway.")                                    \
    X(WIFI_RESCAN_BUTTON, "Sök igen", "Search again")                                                              \
    X(WIFI_NO_NETWORKS, "Hittar inga nätverk.", "No networks found.")                                              \
    X(WIFI_LOOKING, "Letar efter nätverk…", "Looking for networks…")                                               \
    X(WIFI_LOOKING_BUTTON, "Letar…", "Looking…")                                                                   \
    X(WIFI_PASSWORD_FOR, "Lösenord till %s", "Password for %s")                                                    \
    X(WIFI_CONNECT_BUTTON, "Anslut", "Join")                                                                   \
    X(WIFI_WRONG_PASSWORD, "Kom inte in. Fel lösenord?", "Couldn't connect. Wrong password?")                      \
    X(KEY_SPACE, "mellanslag", "space")                                                                            \
    X(WIFI_TIME_AUTO, "Tiden ställs automatiskt.", "The time sets itself.")                                    \
    X(WIFI_LAST_SYNC, "Senast: %s", "Last: %s")                                                                    \
    X(WIFI_TODAY, "i dag", "today")                                                                                \
    X(WIFI_YESTERDAY, "i går", "yesterday")                                                                        \
    X(WIFI_NEVER, "aldrig", "never")                                                                               \
    X(WIFI_CHANGE, "Byt nätverk", "Change network")                                                                \
    X(WIFI_FORGET, "Glöm nätverket", "Forget network")                                                         \
    /* Update (T7): OTA is designed, not built yet */                                                              \
    X(UPDATE_CURRENT, "Du har %s", "You have %s")                                                                  \
    X(UPDATE_AVAILABLE, "Ny version!", "New version!")                                                         \
    X(UPDATE_UP_TO_DATE, "Senaste versionen", "You're up to date")                                             \
    X(UPDATE_VERSIONS, "Du har %s · ny: %s", "Now %s · new: %s")                                                   \
    X(UPDATE_CHECKING, "Söker…", "Checking…")                                                                      \
    X(UPDATE_INSTALLING, "Installerar… %d %%", "Installing… %d %%")                                                \
    X(UPDATE_DONT_UNPLUG, "Dra inte ur sladden", "Don't unplug")                                                   \
    X(UPDATE_RESTARTING, "Klart! Startar om…", "Done! Restarting…")                                                \
    X(UPDATE_FAILED, "Det gick inte", "That didn't work")                                                          \
    X(UPDATE_AUTO_NIGHT, "Auto på natten", "Auto at night")                                                    \
    X(UPDATE_CHECK, "Sök efter uppdatering", "Check for update")                                                   \
    X(UPDATE_INSTALL, "Installera %s", "Install %s")                                                               \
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
const char *weekdayShortName(int weekday); // "Tors", with a capital
const char *monthName(int month);     // 1 = January
const char *monthShortName(int month); // 1 = jan / Jan
const char *hourWord(int hour);       // 1-12 as a word: "sju" / "seven"
const char *languageName(uint8_t lang); // always in its own language

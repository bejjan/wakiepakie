// Sound demo: a tour of what the buzzer can do, one section at a time, with
// the name of each section on screen. Tap (or send 'x') to stop.

#include "app.h"

static Step buf[400];

static void showSection(int n, int total, const char *title, const char *line1, const char *line2)
{
    char head[40];
    snprintf(head, sizeof(head), tr(S_SOUND_DEMO_HEADER), n, total);
    display.clearDisplay();
    display.setTextColor(BLACK);
    display.setTextSize(1);
    display.setFont(&FreeSans12pt8b);
    printCentered(head, 300, 50);
    display.setFont(&FreeSansBold24pt8b);
    printCentered(title, 300, 250);
    display.setFont(&FreeSans18pt8b);
    printCentered(line1, 300, 330);
    printCentered(line2, 300, 375);
    display.setFont(&FreeSans12pt8b);
    char vol[40];
    snprintf(vol, sizeof(vol), "%s %s", tr(S_SETTINGS_VOLUME), volumeName(audioGetVolume()));
    printCentered(vol, 300, 510);
    printCentered(tr(S_TAP_TO_STOP), 300, SAFE_MAX - 10);
    display.partialUpdate(false, false);
    Serial.printf("Sound demo: %s\n", title);
}

static int sweep(Step *out, int n, int fromHz, int toHz, int stepHz, uint16_t stepMs)
{
    int dir = toHz > fromHz ? 1 : -1;
    for (int f = fromHz; dir > 0 ? f <= toHz : f >= toHz; f += dir * stepHz)
        out[n++] = {(uint16_t)f, stepMs};
    return n;
}

void runSoundDemo()
{
    const int TOTAL = 8;
    int n;
    const uint8_t savedVolume = audioGetVolume();

    // 1. Range: a two-octave E major scale, E5 (659 Hz) to E7 (2637 Hz).
    showSection(1, TOTAL, tr(S_SND_RANGE), tr(S_SND_RANGE_1), "659 - 2637 Hz");
    {
        static const uint8_t scale[] = {76, 78, 80, 81, 83, 85, 87, 88, 90, 92, 93, 95, 97, 99, 100};
        n = 0;
        for (uint8_t m : scale)
            buf[n++] = {noteHz(m), 170}, buf[n++] = {0, 30};
        if (!audioPlayAndWait(buf, n))
            return;
    }

    // 2. Slide: the full range, low to high and back, as smooth as the
    // digital potentiometer allows.
    showSection(2, TOTAL, tr(S_SND_SLIDE), tr(S_SND_SLIDE_1), "627 - 2979 Hz");
    n = sweep(buf, 0, 627, 2979, 12, 12);
    n = sweep(buf, n, 2979, 627, 12, 12);
    if (!audioPlayAndWait(buf, n))
        return;

    // 3. Siren: fast up-and-down slides.
    showSection(3, TOTAL, tr(S_SND_SIREN), tr(S_SND_SIREN_1), tr(S_SND_SIREN_2));
    n = 0;
    for (int r = 0; r < 4; r++)
    {
        n = sweep(buf, n, 900, 1800, 25, 8);
        n = sweep(buf, n, 1800, 900, 25, 8);
    }
    if (!audioPlayAndWait(buf, n))
        return;

    // 4. Short and long notes.
    showSection(4, TOTAL, tr(S_SND_SHORT_LONG), tr(S_SND_SHORT_LONG_1), tr(S_SND_SHORT_LONG_2));
    n = 0;
    for (int i = 0; i < 8; i++)
        buf[n++] = {noteHz(i % 2 ? 90 : 86), 35}, buf[n++] = {0, 165};
    buf[n++] = {0, 400};
    for (int i = 0; i < 8; i++)
        buf[n++] = {noteHz(i % 2 ? 90 : 86), 200};
    if (!audioPlayAndWait(buf, n))
        return;

    // 5. Trill and vibrato.
    showSection(5, TOTAL, tr(S_SND_TRILL), tr(S_SND_TRILL_1), tr(S_SND_TRILL_2));
    n = 0;
    for (int i = 0; i < 30; i++)
        buf[n++] = {noteHz(i % 2 ? 90 : 88), 50};
    buf[n++] = {0, 300};
    for (int i = 0; i < 160; i++) // ~6 Hz vibrato, +-30 Hz around A6
        buf[n++] = {(uint16_t)(1760 + 30 * sinf(i * 2 * PI / 13)), 12};
    if (!audioPlayAndWait(buf, n))
        return;

    // 6. Birds: little chirps - quick upward flicks.
    showSection(6, TOTAL, tr(S_SND_BIRDS), tr(S_SND_BIRDS_1), "");
    n = 0;
    for (int c = 0; c < 6; c++)
    {
        n = sweep(buf, n, 1900 + (c % 3) * 150, 2900, 90, 7);
        buf[n++] = {0, (uint16_t)(c % 3 == 2 ? 450 : 90)};
    }
    if (!audioPlayAndWait(buf, n))
        return;

    // 7. Volume: the same phrase at every volume level.
    for (uint8_t v = VOLUME_LOW; v <= VOLUME_NORMAL; v++)
    {
        audioSetVolume(v);
        char line[40];
        snprintf(line, sizeof(line), "%s %s", tr(S_SETTINGS_VOLUME), volumeName(v));
        showSection(7, TOTAL, tr(S_SETTINGS_VOLUME), line, tr(v == VOLUME_NORMAL ? S_SND_ALWAYS_ON : S_SND_PULSED));
        static const uint8_t phrase[][2] = {{86, 1}, {90, 1}, {93, 1}, {98, 2}, {0, 2}};
        n = buildMelody(buf, 400, phrase, 5, 180, 20);
        if (!audioPlayAndWait(buf, n))
        {
            audioSetVolume(savedVolume);
            return;
        }
    }
    audioSetVolume(savedVolume);

    // 8. A tune (the default alarm tune).
    RtttlInfo info;
    n = parseRtttl(BUILTIN_TUNES[0], buf, 400, &info);
    showSection(8, TOTAL, tr(S_SND_TUNE), info.name, "");
    audioPlayAndWait(buf, n);
}

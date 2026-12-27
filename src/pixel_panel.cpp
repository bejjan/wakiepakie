#include "pixel_panel.h"

#include "games.h"
#include "graypanel.h"
#include "ripple.h"
#include "screens.h"
#include "touch_catch.h"
#include "ui.h"
#include "weather.h"

// What the panel shows, by cell: a gray 0-7, or DOTS + a gray that's there as a dot pattern, or
// FINE + the number of a pattern that has been asked for (pxFineCell()). Those keep their numbers.
static const uint8_t DOTS = 8, FINE = 16;
static const int FINE_MAX = 256 - FINE; // (the texts in "Fråga pappa" have about 140 between them)
static uint16_t *finePatterns = nullptr;
static int fineCount = 0;
static uint8_t *shown = nullptr;
static uint8_t *scenery = nullptr; // the background, kept from one draw to the next
static bool onPanel = false;
static ScreenId shownScreen;
static bool shownNight = false;
static int dottedCells = 0;
static bool shownPlain = false; // pure black and white
static bool counting = false;
static bool quick = false; // pxQuick()
static int turned = 0; // cells that changed in quick updates since the last full refresh

// Quick updates leave faint shadows. A full refresh clears them, but it flashes, so it only comes
// when another screen opens once this many cells have turned: never by itself, nor on the same screen.
// While she plays or sets an alarm (playing() below) it waits for a pause, and for three times as many.
int pxShadowCells = PX_N * PX_N * 3 / 2;
// Quick taps in a row: the button stays down between them, and the panel stays powered, which saves
// time on each redraw. Longer where taps in a row are likely. And there only once the press has been
// seen for a while: drawing one can take 400 ms by itself, and letting go at once after it switched
// the panel off again, so that every tap in a row took 670 ms.
static const unsigned long RELEASE_MS = 200, RELEASE_REPEATS_MS = 400, SEEN_REPEATS_MS = 250;
static const unsigned long POWERED_MS = 1500; // a finger that rests on a button: not for longer than this
static bool tapRepeats = false;
static const unsigned long RETRY_MS = 2000; // after a refresh the panel didn\'t take
static unsigned long touchedLast = 0;        // when a finger was last on the screen

static uint8_t *cellBuffer()
{
#if GRAY_DEVICE
    return (uint8_t *)ps_malloc(PX_N * PX_N);
#else
    return (uint8_t *)malloc(PX_N * PX_N);
#endif
}

void pxTarget(uint8_t id, int x, int y, int w, int h, bool repeats)
{
    addTarget(id, x * 3, y * 3, w * 3, h * 3, repeats);
}

uint8_t pxFineCell(uint16_t black)
{
    const int ink = __builtin_popcount(black & 0x1FF);
    if (ink == 0 || ink == 9)
        return ink ? 0 : 7;
    if (!finePatterns)
        finePatterns = (uint16_t *)malloc(FINE_MAX * sizeof(uint16_t));
    for (int i = 0; i < fineCount; i++)
        if (finePatterns[i] == black)
            return FINE + i;
    if (!finePatterns || fineCount == FINE_MAX)
        return ink > 4 ? 0 : 7;
    finePatterns[fineCount] = black;
    return FINE + fineCount++;
}

static bool dots(uint8_t v)
{
    return v >= DOTS && v < FINE;
}

// The gray of one of the panel's pixels in a cell like that.
static uint8_t pixelIn(uint8_t v, int x, int y)
{
    return v >= FINE ? (finePatterns[v - FINE] >> (y % 3 * 3 + x % 3) & 1 ? 0 : 7) : v >= DOTS ? grayDots(x, y, v - DOTS) : v;
}

bool pxAllocate()
{
    if (pxCanvas)
        return true;
    pxCanvas = cellBuffer(), shown = cellBuffer(), scenery = cellBuffer();
    if (pxCanvas && shown && scenery)
        return true;
    free(pxCanvas), free(shown), free(scenery);
    pxCanvas = nullptr;
    Serial.println("Pixel screens: out of memory");
    return false;
}

uint8_t *pxRoom()
{
    static uint8_t *room = nullptr;
    if (!room)
        room = cellBuffer();
    return room;
}

static int keptScenery = -1; // what's in scenery

static bool begin(bool plain)
{
    counting = quick = false;
    if (!pxAllocate())
        return false;
    pxPlain = plain;
    // The pages look the same day and night. (The clock face, in kompis2.cpp, has a night of its own.)
    pxNight = screen == SCR_TOO_EARLY || screen == SCR_GIFT || screen == SCR_TREE_LIT ||
              screen == SCR_ASK;
    pxClear();
    return true;
}

bool pxBeginPlain()
{
    if (!begin(true))
        return false;
    const int key = 1 << 20 | pxNight; // white lines on black, then
    if (key != keptScenery && kompis2LineFrame(scenery, pxNight ? 0 : 7, pxNight ? 7 : 0))
        keptScenery = key;
    memcpy(pxCanvas, scenery, PX_N * PX_N);
    return true;
}

void pxEmptyBelow(int y)
{
    memcpy(pxCanvas + y * PX_N, scenery + y * PX_N, (PX_N - y) * PX_N);
}

bool pxBeginGameTitle(int game, bool english)
{
    if (!begin(false))
        return false;
    const int KEY = 1 << 22 | game << 1 | english;
    if (KEY != keptScenery)
    {
        keptScenery = -1;
        if (!kompis2GameTitle(scenery, game, english))
            return false;
        keptScenery = KEY;
    }
    memcpy(pxCanvas, scenery, PX_N * PX_N);
    return true;
}

bool pxBeginWallpaper()
{
    if (!begin(false))
        return false;
    const int KEY = 1 << 21;
    if (KEY != keptScenery)
    {
        const int STRIPE = 10;
        const uint8_t ODD = 6, CROSS = 7;
        for (int y = 0, i = 0; y < PX_N; y++)
            for (int x = 0; x < PX_N; x++, i++)
            {
                int dx = abs(x % (2 * STRIPE) - 14), dy = abs(y % 14 - 6);
                scenery[i] = dx + dy < 2 ? CROSS : x / STRIPE % 2 ? ODD : ODD - 1;
            }
        keptScenery = -1;
        if (!kompis2Frame(scenery))
            return false;
        keptScenery = KEY;
    }
    memcpy(pxCanvas, scenery, PX_N * PX_N);
    return true;
}

bool pxBeginTitle()
{
    if (!begin(false))
        return false;
    const int key = 1 << 23 | pxNight;
    if (key != keptScenery && !kompis2TitleScenery(scenery, pxNight))
    {
        keptScenery = -1;
        return false;
    }
    keptScenery = key;
    memcpy(pxCanvas, scenery, PX_N * PX_N);
    return true;
}

bool pxBeginOwn()
{
    return begin(false);
}

bool pxBeginScene()
{
    return begin(false) && kompis2Scenery(pxCanvas, screen == SCR_TOO_EARLY);
}

void pxQuick()
{
    quick = true;
}

void pxCounting()
{
    counting = true;
}

bool pxBegin(bool weather, int cond, bool falling)
{
    if (!begin(false))
        return false;
    int m = nowMinuteOfDay();
    if (cond < 0)
        cond = weather ? weatherCondition() : COND_NONE;
    int key = weather << 1 | (weather ? cond << 2 | dayPhase(m) << 8 : 0) | kompis2InUmea() << 19 | falling << 24;
    if (key != keptScenery && kompis2MenuScenery(scenery, weather, cond, falling))
        keptScenery = key;
    memcpy(pxCanvas, scenery, PX_N * PX_N);
    return true;
}

static bool inGrays(uint8_t v)
{
    return v != 0 && v < 7;
}

static void coarseFromCells(const uint8_t *cells)
{
    const int N = PX_N;
#if GRAY_DEVICE
    if (display.getRotation() == 0)
    {
        // Straight into the panel's rows (screen columns, bottom to top), three alike at a time.
        const size_t rowBytes = E_INK_WIDTH / 2;
        for (int nx = 0; nx < N; nx++)
        {
            uint8_t line[E_INK_WIDTH / 2];
            for (int i = 0; i < N; i += 2) // two native pixels: six on the panel, three bytes
            {
                uint8_t a = cells[(N - 1 - i) * N + nx], b = cells[(N - 2 - i) * N + nx];
                uint8_t *p = line + i / 2 * 3;
                p[0] = a << 4 | a, p[1] = a << 4 | b, p[2] = b << 4 | b;
            }
            for (int k = 0; k < 3; k++)
                memcpy(display.DMemory4Bit + rowBytes * (nx * 3 + k), line, rowBytes);
        }
        return;
    }
#endif
    for (int y = 0; y < E_INK_HEIGHT; y++)
    {
        const uint8_t *row = cells + (y / 3) * N;
        for (int x = 0; x < E_INK_WIDTH; x++)
            gset(x, y, row[x / 3]);
    }
}

void grayFromCells(const uint8_t *cells)
{
    coarseFromCells(cells);
    for (int i = 0; i < PX_N * PX_N && fineCount; i++)
        if (cells[i] >= FINE)
            for (int k = 0; k < 9; k++)
            {
                const int x = i % PX_N * 3 + k % 3, y = i / PX_N * 3 + k / 3;
                gset(x, y, pixelIn(cells[i], x, y));
            }
}

static bool differs() // is there anything to update?
{
    for (int i = 0; i < PX_N * PX_N; i++)
        if (pxCanvas[i] != shown[i])
            return true;
    return false;
}

static bool musicScreen(ScreenId s)
{
    return s >= SCR_MUSIC && s <= SCR_SONG_SETTINGS;
}

// The alarms, the stopwatch and the timer: going between two of them turns a fifth of the cells already.
static bool alarmScreen(ScreenId s)
{
    return s == SCR_ALARMS || s == SCR_SET_ALARM || s == SCR_ALARM_DAYS || s == SCR_PICK_DAYS || s == SCR_STOPWATCH || s == SCR_TIMER;
}

// From one page of a game to another, or among a song's or the alarms'.
static bool playing()
{
    return (gameScreen(shownScreen) && gameScreen(screen)) || (musicScreen(shownScreen) && musicScreen(screen)) ||
           (alarmScreen(shownScreen) && alarmScreen(screen));
}

static bool shadowsShow()
{
    if (!pxShadowCells || counting || pxPressed || shownScreen == screen)
        return false;
    if (!playing())
        return turned > pxShadowCells;
    const bool pause = screen == SCR_GAME_WON || screen == SCR_MATHS_END || screen == SCR_MEMORY_END || screen == SCR_QUIZ_BOARD ||
                       screen == SCR_MUSIC || screen == SCR_ALARMS;
    return pause && turned > 3 * pxShadowCells;
}

// Places to clear on the way (pxWipe()).
struct Wipe
{
    int x0, y0, x1, y1;
};
static Wipe wipes[4];
static int wipeCount = 0;
int pxWipeSteps = 2;

void pxWipe(int x, int y, int w, int h)
{
    if (wipeCount < 4)
        wipes[wipeCount++] = {x, y, x + w, y + h};
}

static bool wiped(int x, int y)
{
    for (int i = 0; i < wipeCount; i++)
        if (x >= wipes[i].x0 && x < wipes[i].x1 && y >= wipes[i].y0 && y < wipes[i].y1)
            return true;
    return false;
}

// Where the next page grows from (pxZoom()).
static struct
{
    int x, y, w, h; // w 0: it doesn't
} zoom;
int pxZoomSteps = 2;

void pxZoom(int x, int y, int w, int h) { zoom = {x, y, w, h}; }

#if GRAY_DEVICE
// A cell that's black or white all over, into the 1-bit buffers, however the panel is turned.
static void driveCell(int cx, int cy, bool white)
{
    int x0 = cx * 3, y0 = cy * 3, x1 = x0 + 2, y1 = y0 + 2;
    toPanel(x0, y0);
    toPanel(x1, y1);
    const int px = min(x0, x1), py = min(y0, y1), bits = 7 << (px % 8);
    uint8_t *row = (white ? display.DMemoryNew : display._partial) + E_INK_WIDTH / 8 * py + px / 8;
    for (int i = 0; i < 3; i++, row += E_INK_WIDTH / 8)
    {
        row[0] |= bits;
        if (bits > 255)
            row[1] |= bits >> 8;
    }
}
#endif

// The cells that differ from what's on the panel, as a 1-bit update. A gray can't be reached
// that way: it becomes its dot pattern. Cells that are right already aren't touched, except where
// something is wiped: there every one is driven, to `blank` or (-1) to what's wanted.
static int quickUpdate(bool leaveOn, int blank = -1)
{
    int changed = 0;
    bool driven = false;
#if GRAY_DEVICE
    display.selectDisplayMode(INKPLATE_1BIT);
    const size_t bitBytes = E_INK_WIDTH * E_INK_HEIGHT / 8;
    memset(display.DMemoryNew, 0, bitBytes);
    memset(display._partial, 0, bitBytes);
#endif
    dottedCells = 0;
    // Column by column: those are the panel's rows, and its buffers are in slow memory.
    for (int cx = 0; cx < PX_N; cx++)
        for (int cy = 0; cy < PX_N; cy++)
        {
            uint8_t want = pxCanvas[cy * PX_N + cx], &is = shown[cy * PX_N + cx];
            const bool wipe = wipeCount && wiped(cx, cy);
            if (wipe && blank >= 0)
                want = blank;
            if (inGrays(want) && want != is)
                want += DOTS;
            if (want != is || wipe)
            {
                changed += !wipe; // (no shadow)
                driven = true;
#if GRAY_DEVICE
                const auto plain = [](uint8_t v) { return v == 0 || v == 7; };
                const bool whole = plain(is) && plain(want);
                if (whole)
                    driveCell(cx, cy, want);
                for (int y = cy * 3; y < cy * 3 + 3 && !whole; y++)
                    for (int x = cx * 3; x < cx * 3 + 3; x++)
                    {
                        uint8_t from = pixelIn(is, x, y);
                        uint8_t to = pixelIn(want, x, y);
                        if (from == to && !wipe)
                            continue;
                        // Black before for a pixel turning white, black after for one turning
                        // black; all others are the same in both, and the library leaves them.
                        int px = x, py = y;
                        toPanel(px, py);
                        (to ? display.DMemoryNew : display._partial)[E_INK_WIDTH / 8 * py + px / 8] |= 1 << (px % 8);
                    }
#endif
                is = want;
            }
            dottedCells += dots(is);
        }
#if GRAY_DEVICE
    if (driven)
    {
        display._blockPartial = 0;
        if (!panelPowerUp())
            return -1;
        display.partialUpdate(true, leaveOn);
    }
#else
    // The simulator: the panel as it would look.
    display.selectDisplayMode(INKPLATE_3BIT);
    for (int y = 0; y < E_INK_HEIGHT; y++)
        for (int x = 0; x < E_INK_WIDTH; x++)
        {
            uint8_t v = shown[y / 3 * PX_N + x / 3];
            gset(x, y, pixelIn(v, x, y));
        }
    display.partialUpdate(true, leaveOn);
    display.selectDisplayMode(INKPLATE_1BIT); // (clears its frame; the panel keeps the picture)
#endif
    return changed;
}

// The page on the canvas on its way there: smaller, with a black edge, on top of what was shown.
static void zoomIn()
{
    const int EDGE = 2;
    uint8_t *page = pxCanvas, *room = pxRoom();
    if (!room)
        return;
    memcpy(room, shown, PX_N * PX_N);
    for (int i = 1; i <= pxZoomSteps; i++)
    {
        const auto on = [i](int from, int to) { return from + (to - from) * i / (pxZoomSteps + 1); };
        const int x = on(zoom.x, 0), y = on(zoom.y, 0), w = on(zoom.w, PX_N), h = on(zoom.h, PX_N);
        for (int cy = 0; cy < h; cy++)
            for (int cx = 0; cx < w; cx++)
            {
                const bool edge = cx < EDGE || cy < EDGE || cx >= w - EDGE || cy >= h - EDGE;
                room[(y + cy) * PX_N + x + cx] = edge ? 0 : page[cy * PX_N / h * PX_N + cx * PX_N / w];
            }
        pxCanvas = room;
        const int changed = quickUpdate(true);
        pxCanvas = page;
        if (changed < 0)
            return;
        turned += changed;
    }
}

static const ScreenId SCREEN_UNKNOWN = (ScreenId)255;
static bool keepPowered = false; // more follows right away
static bool moreSoon = false;    // or soon (pxMoreSoon())
static bool leftPowered = false;

static unsigned long shownAt = 0;

// How far in a page is: the clock, the shelf, its box of games, and what's opened from any of them.
static int depthOf(ScreenId s)
{
    return s == SCR_CLOCK || s == SCR_NIGHT ? 0 : s == SCR_APPS ? 1 : s == SCR_GAMES ? 2 : 3;
}

void pxFullRefresh()
{
    panelBlack(fullBlack);
    const int from = onPanel ? depthOf(shownScreen) : 0, to = depthOf(screen); // (home isn't drawn here)
    const bool tapped = touchedAt && millis() - touchedAt < 3000; // it didn't change by itself
    if (tapped && to != from)
    {
        // Something that opens grows from the finger. What closes shrinks back to where it was tapped
        // on the shelf, or in the box there; on the way to the clock it shrinks to the finger.
        struct Place
        {
            int x, y;
        };
        static Place opened[3] = {{-1, -1}, {-1, -1}, {-1, -1}}; // by depth: what was tapped there last
        Place at = {tapX, tapY};
        const bool closes = to < from;
        if (!closes)
            opened[from] = at;
        else if (to && opened[to].x >= 0) // (not after a restart)
            at = opened[to];
        Serial.printf("Circle: %s (%d, %d)\n", closes ? "shrinks to" : "grows from", at.x, at.y);
        if (rippleRefresh(at.x, at.y, closes))
            return;
    }
    display.display();
}

static void show(bool full, bool leaveOn)
{
    extern unsigned long screenUpdates, drawStartedAt;
    screenUpdates++;
    unsigned long drawn = millis();
    bool plain = pxPlain && shownPlain;
    bool gray = full || !onPanel || shownScreen == SCREEN_UNKNOWN || (shownScreen != screen && !plain) || shownNight != pxNight;
    // On a gray screen only a press is quick: anything else would leave dots instead of grays.
    if (!gray)
        gray = plain ? shadowsShow() : !pxPressed && !quick && differs();
    int changed = PX_N * PX_N;
    if (gray)
    {
        display.selectDisplayMode(INKPLATE_3BIT);
        grayFromCells(pxCanvas);
        if (panelPowerUp())
        {
            pxFullRefresh();
            memcpy(shown, pxCanvas, PX_N * PX_N);
        }
        else
            changed = -1;
        dottedCells = turned = 0;
        display.selectDisplayMode(INKPLATE_1BIT);
    }
    else
    {
        changed = 0;
        if (zoom.w)
            zoomIn();
        for (int i = wipeCount ? pxWipeSteps : 0; i > 0 && changed >= 0; i--) // white last
            changed = quickUpdate(true, i % 2 ? 7 : 0), turned += max(changed, 0);
        if (changed >= 0 && (wipeCount || differs())) // (the panel takes 0.16 s even for nothing)
            changed = quickUpdate(leaveOn);
        turned += max(changed, 0);
    }
    wipeCount = zoom.w = 0;
    if (!leaveOn)
        display.einkOff(); // (nothing if it's off already)
    onPanel = true;
    shownScreen = changed < 0 ? SCREEN_UNKNOWN : screen; // it failed: a gray refresh next time
    shownAt = millis();
    shownNight = pxNight;
    shownPlain = pxPlain;
    kompis2Left();
    Serial.printf("[%lu] Pixel screen %d: %s, %d cells (%d dotted), %lu + %lu ms\n", millis(), screen,
                  gray ? "gray refresh" : "quick update", changed, dottedCells, drawn - drawStartedAt, millis() - drawn);
}

void pxMoreSoon()
{
    moreSoon = true;
}

void pxShow(bool full)
{
    bool leaveOn = (keepPowered && pxPressed) || moreSoon;
    keepPowered = moreSoon = false;
    leftPowered = leaveOn;
    show(full, leaveOn);
}

bool pxOnPanel()
{
    return onPanel;
}

void pxLeft()
{
    onPanel = false;
    pxPressed = 0;
    display.einkOff();
}

void pxTap(uint8_t id, bool repeats)
{
    extern unsigned long screenUpdates;
    touchedLast = millis();
    tapRepeats = repeats;
    pxPressed = id;
    if (pxStays(id))
    {
        // The press and what it changes in one update; pxTick() lets go.
        unsigned long before = screenUpdates;
        pxHeld();
        onTarget(id);
        if (screenUpdates == before)
            drawScreen(false);
        return;
    }
    keepPowered = true;
    drawScreen(false); // pressed; the next screen's refresh follows
    keepPowered = false;
    pxPressed = 0;
    ScreenId from = screen;
    unsigned long before = screenUpdates;
    onTarget(id);
    if (screenUpdates == before && screen == from)
        drawScreen(false); // nothing came of it
    display.einkOff(); // (if nothing has yet)
}

void pxHeld()
{
    keepPowered = pxPressed != 0; // for the redraw that follows
}

void pxTick(bool fingerDown)
{
    if (!onPanel)
        return;
    if (leftPowered && millis() - shownAt > POWERED_MS)
    {
        leftPowered = false;
        display.einkOff(); // (nothing if it's off already)
    }
    if (fingerDown)
        touchedLast = millis();
    else if (pxPressed && !tapsWaiting() && millis() - touchedLast >= (tapRepeats ? RELEASE_REPEATS_MS : RELEASE_MS) &&
             (!tapRepeats || millis() - shownAt >= SEEN_REPEATS_MS))
    {
        pxPressed = 0;
        drawScreen(false);
    }
    else if (!pxPressed && shownScreen == SCREEN_UNKNOWN && millis() - shownAt >= RETRY_MS)
        drawScreen(false); // the refresh failed: once more
}

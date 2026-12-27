#include "paper_game.h"

#include "battery.h"
#include "cheer.h"
#include "games.h"
#include "graypanel.h"
#include "pixel_panel.h"
#include "rita_pages.h"
#include "screens.h"
#include "touch_catch.h"
#include "ui.h"
#include "wand.h"

#include <math.h>
#if GRAY_DEVICE
#include <nvs.h>
#endif

// A finger that's back so soon and so near goes on with the same line: the clock misses touches on battery.
static const unsigned long JOINS_WITHIN_MS = 200;
static const float JOINS_WITHIN = 20, LEAST_STEP = 1.5f; // cells; closer points are only a finger that trembles
static const float SKETCH_WIDTH = 2;                     // her line while she draws with the wand
static const int UNDO_STEPS = 20;

// What takes room, all of it in the large memory.
static struct Papers
{
    Paper paper[2];  // "Fritt" and "Spegel"
    Paper sketch;    // the wand's line, on the paper as it was
    Paper shown;     // and with the last bit of the line, while she draws
    Paper before[UNDO_STEPS];
    Spot line[WAND_POINTS];
    uint8_t saved[1 + PAPER_BYTES];
} *all = nullptr;
static bool changed[2] = {};
static int steps = 0; // that can be undone

static bool mirror = false;
static DrawPage page = {}; // what's chosen
static uint8_t copies = 0; // of MIRROR; it's saved with that paper
static DrawTool drawsWith = TOOL_PEN; // while the mirror is chosen

static bool onPaper = false; // the finger came down there, not on a button
static bool going = false;   // a line that isn't finished
static Pen pen;
static DrawTool lineTool;
static int linePoints = 0;
static float lineLength = 0;
static Spot lastSpot;
static unsigned long lastAt = 0;

static bool allocate()
{
    if (!all)
    {
#if GRAY_DEVICE
        all = (Papers *)ps_malloc(sizeof(Papers));
#else
        all = (Papers *)malloc(sizeof(Papers));
#endif
        if (all)
            memset(all, 0, sizeof(Papers));
        else
            Serial.println("Rita: no memory for the papers");
    }
    return all;
}

static Paper &paper()
{
    return all->paper[mirror];
}

static int mirrored()
{
    return mirror ? MIRROR[copies] : 1;
}

// ---- Drawing -------------------------------------------------------------------------------------

static void keepForUndo()
{
    if (steps == UNDO_STEPS)
        memmove(all->before, all->before + 1, --steps * sizeof(Paper));
    all->before[steps++] = paper();
    changed[mirror] = true;
}

static void begin()
{
    keepForUndo();
    lineTool = page.tool == TOOL_STAMP ? drawsWith : page.tool;
    linePoints = 0, lineLength = 0;
    if (lineTool == TOOL_WAND)
    {
        all->sketch = paper();
        penStart(pen, SKETCH_WIDTH, FILL_BLACK);
    }
    else if (lineTool == TOOL_ERASER)
        penStart(pen, WIDTH[page.eraser], FILL_ERASE);
    else
        penStart(pen, WIDTH[page.width], (Fill)page.fill);
    going = true;
}

void paperEnd()
{
    if (!going)
        return;
    going = false;
    Ink ink(paper(), mirrored());
    if (lineTool == TOOL_WAND)
    {
        const unsigned long from = millis();
        wandDraw(ink, (WandPen)page.wand, all->line, linePoints, paper().strokes);
        Serial.printf("Wand %d: %d points, %d copies, %lu ms\n", page.wand, linePoints, mirrored(), millis() - from);
    }
    else
        penTail(pen, ink);
    paper().strokes++;
}

static void goesTo(Spot to)
{
    if (linePoints)
    {
        const float step = hypotf(to.x - lastSpot.x, to.y - lastSpot.y);
        if (step < LEAST_STEP)
            return;
        lineLength += step;
    }
    if (lineTool == TOOL_WAND)
    {
        if (linePoints == WAND_POINTS || lineLength > WAND_LENGTH) // so long a line is several
        {
            paperEnd();
            begin();
            goesTo(lastSpot);
            lineLength = hypotf(to.x - lastSpot.x, to.y - lastSpot.y);
        }
        all->line[linePoints] = to;
    }
    linePoints++;
    lastSpot = to;
    Ink ink(lineTool == TOOL_WAND ? all->sketch : paper(), mirrored());
    penMove(pen, ink, to);
}

// Where the finger has been since the last time. true: there's more to see.
static bool follow()
{
    TrailPoint p[16];
    bool more = false;
    const unsigned long from = micros();
    while (const int n = trailTake(p, 16))
        for (int i = 0; i < n; i++)
        {
            const Spot to = {p[i].x / 3.0f - PAPER_X, p[i].y / 3.0f - PAPER_Y};
            if (p[i].begins)
            {
                const Target *t = targetAt(p[i].x, p[i].y, TAP_SLOP);
                onPaper = t && t->id == T_SPOT_0 + SPOT_PAPER;
                const bool joins = going && onPaper && p[i].at - lastAt <= JOINS_WITHIN_MS &&
                                   hypotf(to.x - lastSpot.x, to.y - lastSpot.y) <= JOINS_WITHIN;
                if (!joins)
                {
                    more |= going;
                    paperEnd();
                    if (onPaper)
                        begin();
                }
            }
            if (!onPaper || !going)
                continue;
            lastInteraction = millis();
            lastAt = p[i].at;
            const int before = linePoints;
            goesTo(to);
            more |= linePoints != before;
        }
    if (more && going)
    {
        all->shown = lineTool == TOOL_WAND ? all->sketch : paper();
        Ink ink(all->shown, mirrored());
        penTail(pen, ink);
    }
    static const unsigned long SLOW_US = 50000;
    if (more && micros() - from > SLOW_US)
        Serial.printf("Drawing the line took %lu ms\n", (micros() - from) / 1000);
    return more;
}

void paperTick()
{
    if (follow())
    {
        pxMoreSoon();
        drawScreen(false);
    }
    else if (going && !touchIsDown() && millis() - lastAt > JOINS_WITHIN_MS)
    {
        paperEnd();
        if (lineTool == TOOL_WAND)
            drawScreen(false); // what it turned into
    }
}

// ---- The page ------------------------------------------------------------------------------------

static void choose(DrawTool t)
{
    page.tool = t;
    if (t == TOOL_PEN || t == TOOL_WAND)
        drawsWith = t;
    trailWatch(t != TOOL_STAMP || mirror); // stamps are taps
}

void paperOpen(bool mirrors)
{
    if (!allocate())
    {
        gameSound(SOUND_STUCK);
        drawScreen(false);
        return;
    }
    mirror = mirrors;
    steps = 0;
    onPaper = false;
    page = {};
    page.width = 1, page.eraser = WIDTHS - 1;
    drawsWith = TOOL_PEN;
    choose(mirror && paperBlank(paper()) ? TOOL_STAMP : TOOL_PEN);

    // Touches are missed without the cable: a tip, once a day.
    static int tipOn = 0; // the day of the month
    const int today = display.rtc.getDay();
    const BatteryIcon power = batteryIcon();
    if (power != BATTERY_PLUGGED && power != BATTERY_NONE && tipOn != today)
        page.cable = true, tipOn = today;
    goTo(SCR_DRAW);
}

void paperDraw()
{
    if (!all)
        return;
    page.mirror = mirror;
    page.copies = copies;
    page.paper = going ? &all->shown : &paper();
    pageDraw(page);
}

static void chooseInTray(int i)
{
    if (i < 0)
        return;
    if (page.tool == TOOL_PEN)
        (i < WIDTHS ? page.width : page.fill) = i < WIDTHS ? i : i - WIDTHS;
    else if (page.tool == TOOL_WAND)
        page.wand = i;
    else if (page.tool == TOOL_ERASER)
        page.eraser = i;
    else if (!mirror)
        page.stamp = i;
    else if (copies != i)
        copies = i, changed[mirror] = true;
}

void paperTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    follow();
    if (id == T_SPOT_0 + SPOT_PAPER && (page.tool != TOOL_STAMP || mirror))
    {
        drawScreen(false);
        return;
    }
    paperEnd();
    if (id == T_BACK)
    {
        gameLeft(); // saved
        trailWatch(false);
        goTo(SCR_RITA);
        return;
    }
    if (spot == SPOT_PAPER)
    {
        keepForUndo();
        stampOn(paper(), page.stamp, tapX / 3 - PAPER_X, tapY / 3 - PAPER_Y);
        paper().strokes++;
    }
    else if (spot >= SPOT_TOOL && spot < SPOT_TOOL + DRAW_TOOLS)
        choose((DrawTool)(spot - SPOT_TOOL));
    else if (spot == SPOT_TRAY)
        chooseInTray(trayAt(page, tapX / 3));
    else if (spot == SPOT_CABLE_OKAY)
        page.cable = false;
    else if (spot == SPOT_ERASE_ALL)
    {
        keepForUndo();
        paper() = {};
    }
    else if (spot == SPOT_DRAW_UNDO)
    {
        if (steps)
            paper() = all->before[--steps], changed[mirror] = true;
        else
            gameSound(SOUND_STUCK);
    }
    drawScreen(false);
}

// ---- Saving --------------------------------------------------------------------------------------

static const char *const KEYS[2] = {"paper", "mirror"};

void paperLoad(Preferences &p)
{
    for (int i = 0; i < 2; i++)
    {
        const size_t size = p.isKey(KEYS[i]) ? p.getBytesLength(KEYS[i]) : 0;
        if (size < 2 || size > sizeof(all->saved) || !allocate())
            continue;
        p.getBytes(KEYS[i], all->saved, size);
        paperUnpack(all->paper[i], all->saved + 1, size - 1);
        if (i)
            copies = all->saved[0] % MIRRORS;
    }
}

bool paperChanged()
{
    return changed[0] || changed[1];
}

// The alarms and everything else she has made are saved in the same place, and it's small. A drawing never
// takes the last of it.
static bool roomFor(int bytes)
{
#if GRAY_DEVICE
    const int ENTRY = 32, IN_USE = 126 /* a page for moving things about */, FOR_OTHERS = 80;
    nvs_stats_t s;
    if (nvs_get_stats(nullptr, &s) != ESP_OK)
        return false;
    const int needs = bytes / ENTRY + 4, free = (int)s.free_entries - IN_USE;
    Serial.printf("Rita: a drawing of %d bytes; %d of %d free\n", bytes, free * ENTRY, ((int)s.total_entries - IN_USE) * ENTRY);
    return free >= needs + FOR_OTHERS;
#else
    return bytes > 0;
#endif
}

void paperSave(Preferences &p)
{
    for (int i = 0; i < 2; i++)
    {
        if (!changed[i])
            continue;
        all->saved[0] = i ? copies : 0;
        const int size = paperPack(all->paper[i], all->saved + 1);
        if (!size || !roomFor(size + 1) || p.putBytes(KEYS[i], all->saved, size + 1) != (size_t)size + 1)
        {
            Serial.println("Rita: there's no room to save that; it's there until the clock restarts");
            continue; // it's tried again the next time
        }
        changed[i] = false;
    }
}

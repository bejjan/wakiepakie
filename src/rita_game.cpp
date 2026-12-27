#include "rita_game.h"

#include "cheer.h"
#include "games.h"
#include "paper_game.h"
#include "pixel_panel.h"
#include "rita_pages.h"
#include "screens.h"
#include "touch_catch.h"
#include "ui.h"

static const unsigned long FLICKER_EVERY_MS = 700, FLICKER_FOR_MS = 30000;

static Tree tree = {};
static Tree before;             // what the trash took down, until something else is done
static bool takenDown = false;
static bool treeChanged = false;
static TreeThing chosen = TREE_BALL;

static TreePen pen = {};
static bool onTree = false;     // the finger came down there, not on a button
static bool firstGarland = false; // it's being drawn: the tip stays
static bool saidFull = false;   // about this stroke

static unsigned long litAt = 0, flickerAt = 0; // 0: the flames stand still
static int candles = 0;         // which way they lean
static bool roomDrawn = false, flickers = false;

bool ritaScreen(ScreenId s)
{
    return s == SCR_RITA || s == SCR_TREE || s == SCR_TREE_LIT || s == SCR_DRAW;
}

void ritaOpen()
{
    goTo(SCR_RITA);
}

static void choose(TreeThing t)
{
    chosen = t;
    onTree = firstGarland = false;
    trailWatch(t == TREE_GARLAND);
}

void drawRita(bool full)
{
    if (screen == SCR_TREE_LIT)
    {
        if (!pxBeginOwn())
            return;
        pageTreeLit(tree, candles, roomDrawn);
        roomDrawn = true;
        if (flickers)
            pxQuick(); // only black and white change
        pxShow(full);
        return;
    }
    if (!pxBeginPlain())
        return;
    if (screen == SCR_RITA)
        pageRita();
    else if (screen == SCR_DRAW)
        paperDraw();
    else
        pageTree({&tree, chosen, chosen == TREE_GARLAND && (!tree.garlands || firstGarland)});
    pxShow(full);
}

// ---- The tree ------------------------------------------------------------------------------------

static void hang()
{
    int w, h;
    treeThingSize(chosen, &w, &h);
    if (!treeHang(tree, chosen, tapX / 3 - TREE_X, tapY / 3 - TREE_Y, w, h))
    {
        gameSound(SOUND_STUCK);
        return;
    }
    treeChanged = true, takenDown = false;
}

// Where the finger has been since the last time. true: there are more beads.
static bool follow()
{
    TrailPoint p[16];
    bool more = false;
    while (const int n = trailTake(p, 16))
        for (int i = 0; i < n; i++)
        {
            if (p[i].begins)
            {
                const Target *t = targetAt(p[i].x, p[i].y, TAP_SLOP);
                onTree = t && t->id == T_SPOT_0 + SPOT_TREE;
                saidFull = false;
            }
            if (!onTree)
                continue;
            lastInteraction = millis();
            const bool none = !tree.garlands;
            const TreeDrawn drawn = treeDraw(tree, pen, p[i].x / 3.0f - TREE_X, p[i].y / 3.0f - TREE_Y, p[i].at, p[i].begins, treeCell);
            if (drawn == TREE_FULL && !saidFull)
                gameSound(SOUND_STUCK), saidFull = true;
            firstGarland |= none && tree.garlands;
            more |= drawn == TREE_MORE;
        }
    if (more)
        treeChanged = true, takenDown = false;
    return more;
}

static void undo()
{
    if (takenDown)
        tree = before;
    else if (!treeUndo(tree))
        return;
    takenDown = false, treeChanged = true;
    pen = {};
}

static void takeDown()
{
    before = tree;
    tree = {};
    takenDown = treeChanged = true;
    pen = {};
}

static void light()
{
    gameLeft(); // saved
    trailWatch(false);
    candles = 0;
    roomDrawn = false;
    goTo(SCR_TREE_LIT);
    bool any = false;
    for (int i = 0; i < tree.things; i++)
        any |= tree.thing[i].thing == TREE_CANDLE;
    litAt = millis(); // from when it can be seen
    flickerAt = any ? max(1UL, litAt + FLICKER_EVERY_MS) : 0;
}

void ritaTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    if (screen == SCR_DRAW)
        paperTarget(id);
    else if (screen == SCR_TREE_LIT) // its X
    {
        flickerAt = 0;
        choose(chosen);
        goTo(SCR_TREE);
    }
    else if (screen == SCR_RITA)
    {
        if (id == T_BACK)
            goTo(SCR_APPS);
        else if (spot == SPOT_RITA_DRESS)
            goTo(SCR_DRESS);
        else if (spot == SPOT_RITA_FREE || spot == SPOT_RITA_MIRROR)
            paperOpen(spot == SPOT_RITA_MIRROR);
        else
        {
            pen = {};
            choose(TREE_BALL);
            goTo(SCR_TREE);
        }
    }
    else if (id == T_BACK)
    {
        gameLeft(); // saved
        trailWatch(false);
        goTo(SCR_RITA);
    }
    else if (spot == SPOT_TREE_LIGHT)
        light();
    else
    {
        if (spot == SPOT_TREE_BOX)
            choose(treeBoxAt(tapX / 3, tapY / 3));
        else if (spot == SPOT_TREE_UNDO)
            undo();
        else if (spot == SPOT_TREE_BARE)
            takeDown();
        else if (chosen == TREE_GARLAND)
            follow();
        else
            hang();
        drawScreen(false);
    }
}

bool ritaTakes(int spot)
{
    if (screen == SCR_DRAW)
        return spot == SPOT_PAPER || spot == SPOT_DRAW_UNDO;
    return screen == SCR_TREE && (spot == SPOT_TREE || spot == SPOT_TREE_BOX || spot == SPOT_TREE_UNDO);
}

void ritaLeft()
{
    paperEnd();
}

void ritaTick()
{
    if (screen == SCR_DRAW)
    {
        paperTick();
        return;
    }
    if (screen == SCR_TREE && chosen == TREE_GARLAND)
    {
        if (follow())
        {
            pxMoreSoon();
            drawScreen(false);
        }
        else if (firstGarland && !touchIsDown() && !pxPressed)
        {
            firstGarland = false;
            drawScreen(false); // without the tip
        }
        return;
    }
    trailWatch(false); // (the alarm may have come)
    if (screen != SCR_TREE_LIT || !flickerAt || pxPressed || tapsWaiting() || (long)(millis() - flickerAt) < 0)
        return;
    flickerAt = millis() - litAt < FLICKER_FOR_MS ? max(1UL, millis() + FLICKER_EVERY_MS) : 0;
    candles = !candles;
    flickers = true;
    drawScreen(false);
    flickers = false;
}

// ---- Saving --------------------------------------------------------------------------------------

void ritaLoad(Preferences &p)
{
    uint8_t *saved = (uint8_t *)malloc(TREE_BYTES); // (large for the stack)
    if (saved && p.isKey("tree") && p.getBytesLength("tree") <= TREE_BYTES)
        treeUnpack(tree, saved, p.getBytes("tree", saved, TREE_BYTES));
    free(saved);
    paperLoad(p);
}

bool ritaChanged()
{
    return treeChanged || paperChanged();
}

void ritaSave(Preferences &p)
{
    paperSave(p);
    if (!treeChanged)
        return;
    uint8_t *saved = (uint8_t *)malloc(TREE_BYTES);
    if (!saved)
        return;
    p.putBytes("tree", saved, treePack(tree, saved));
    free(saved);
    treeChanged = false;
}

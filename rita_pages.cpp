#include "rita_pages.h"

#include "app.h"

#include <math.h>
#include <string.h>

// ---- B1 ------------------------------------------------------------------------------------------

static void tile(int x, Str name, PxSprite picture, PxSprite rim, bool tree, uint8_t id)
{
    const int Y = 39, W = 89, H = 151, MIDDLE = 44, TREE_MIDDLE = 61, BAND = 120;
    const PxFace f = pxButton(x, Y, W, H, PX_LIGHT, id);
    const int y = Y + f.d;
    if (f.pressed)
        picture = rim;
    // The band covers where the figure ends.
    const int top = tree ? TREE_MIDDLE - pxSpriteHeight(picture) / 2 : BAND - pxSpriteHeight(picture) + f.pressed;
    pxSprite(picture, x + MIDDLE - pxSpriteWidth(picture) / 2, y + top);
    pxRect(x + 3, y + BAND, W - 6, 26, f.ink);
    pxTextMid(PX_TITLE, tr(name), x + W / 2.0f, y + 134, 7 - f.ink);
}

void pageRita()
{
    pxHeader(tr(S_APPS_RITA), T_BACK);
    tile(10, S_RITA_TREE, SP_RITA_TILE_TREE, SP_RITA_TILE_TREE_RIM, true, T_SPOT_0 + SPOT_RITA_TREE);
    tile(101, S_RITA_DRESS, SP_RITA_TILE_DRESS, SP_RITA_TILE_DRESS_RIM, false, T_SPOT_0 + SPOT_RITA_DRESS);
}

// ---- The tree and what hangs in it ---------------------------------------------------------------

static const PxSprite THINGS[TREE_THINGS][2] = {
    // For a white compartment; and with a light edge, for a black one and for the tree.
    {SP_RITA_THING_BALL, SP_RITA_THING_BALL_RIM},       {SP_RITA_THING_STRIPED, SP_RITA_THING_STRIPED_RIM},
    {SP_RITA_THING_CANDLE, SP_RITA_THING_CANDLE_RIM},   {SP_RITA_THING_STAR, SP_RITA_THING_STAR_RIM},
    {SP_RITA_THING_GARLAND, SP_RITA_THING_GARLAND_RIM}, {SP_RITA_THING_CANE, SP_RITA_THING_CANE_RIM},
    {SP_RITA_THING_GINGERBREAD, SP_RITA_THING_GINGERBREAD_RIM},
    {SP_RITA_THING_PRESENT, SP_RITA_THING_PRESENT_RIM}, {SP_RITA_THING_DAD, SP_RITA_THING_DAD_RIM},
    {SP_RITA_THING_MOA, SP_RITA_THING_MOA_RIM},
};

void treeThingSize(TreeThing t, int *w, int *h)
{
    *w = pxSpriteWidth(THINGS[t][1]), *h = pxSpriteHeight(THINGS[t][1]);
}

static uint8_t treeCells[TREE_H][(TREE_W + 7) / 8]; // a bit for each cell: is it the tree's?
static bool treeCellsReady = false;

bool treeCell(int x, int y)
{
    return x >= 0 && y >= 0 && x < TREE_W && y < TREE_H && treeCells[y][x / 8] >> (x % 8) & 1;
}

static const uint8_t NOTHING = 255, BRANCH = 100, SNOW = 101; // none of them a gray

static void findTreeCells()
{
    uint8_t *room = pxRoom(), *canvas = pxCanvas;
    if (treeCellsReady || !room)
        return;
    memset(room, NOTHING, PX_N * PX_N);
    pxCanvas = room;
    pxSprite(SP_RITA_TREE, 0, 0);
    pxCanvas = canvas;
    for (int y = 0; y < TREE_H; y++)
        for (int x = 0; x < TREE_W; x++)
            if (room[y * PX_N + x] != NOTHING)
                treeCells[y][x / 8] |= 1 << (x % 8);
    treeCellsReady = true;
}

// A white bead with a black edge, only where there's tree.
static void drawBead(int left, int top, int x, int y)
{
    for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++)
            if (abs(dx) + abs(dy) < 4 && treeCell(x + dx, y + dy))
                pxRect(left + x + dx, top + y + dy, 1, 1, abs(dx) < 2 && abs(dy) < 2 ? 7 : 0);
}

// The tree's top left corner is at (left, top). candles: -1, or which way their flames lean.
static void drawHung(const Tree &t, int left, int top, int candles)
{
    for (int i = 0; i < t.beads; i++)
        drawBead(left, top, t.bead[i].x, t.bead[i].y);
    for (int i = 0; i < t.things; i++)
    {
        const auto &n = t.thing[i];
        const PxSprite picture = THINGS[n.thing][1];
        const int x = left + n.x - pxSpriteWidth(picture) / 2, y = top + n.y - pxSpriteHeight(picture) / 2;
        pxSprite(picture, x, y);
        if (n.thing == TREE_CANDLE && candles >= 0) // the core of the flame, every other one the other way
            pxRect(x + 6, y + 5 + (i + candles) % 2, 1, 2, 0);
    }
}

// ---- B2 ------------------------------------------------------------------------------------------

static const int BOX_X = 10, BOX_Y = 38, BOX_W = 57, BOX_H = 152, STEP_X = 27, STEP_Y = 30, SHELVES = 5;

TreeThing treeBoxAt(int x, int y)
{
    return (TreeThing)(constrain((y - BOX_Y - 1) / STEP_Y, 0, SHELVES - 1) * 2 + (x >= BOX_X + 2 + STEP_X));
}

static void drawBox(TreeThing chosen)
{
    pxRect(BOX_X, BOX_Y, BOX_W, BOX_H, 0);
    pxRect(BOX_X + 2, BOX_Y + 2, BOX_W - 4, BOX_H - 4, 7);
    for (int i = 1; i < SHELVES; i++)
        pxRect(BOX_X, BOX_Y + i * STEP_Y, BOX_W, 2, 0);
    for (int i = 0; i < TREE_THINGS; i++)
    {
        const int x = BOX_X + 2 + i % 2 * STEP_X, y = BOX_Y + 2 + i / 2 * STEP_Y;
        const bool on = i == chosen;
        if (on)
            pxRect(x, y, STEP_X - (i % 2 == 0), STEP_Y - 2, 0);
        const PxSprite picture = THINGS[i][on];
        pxSprite(picture, x + 13 - pxSpriteWidth(picture) / 2, y + 14 - pxSpriteHeight(picture) / 2);
    }
    pxArea(BOX_X, BOX_Y, BOX_W, BOX_H, T_SPOT_0 + SPOT_TREE_BOX, true);
}

void pageTree(const TreePage &p)
{
    const bool empty = treeEmpty(*p.tree);
    findTreeCells();
    pxIconButton(10, 10, 28, 26, IC_BACK, T_BACK, PX_DARK);
    pxIconButton(39, 10, 28, 26, IC_UNDO, T_SPOT_0 + SPOT_TREE_UNDO, PX_LIGHT, true);
    drawBox(p.chosen);
    if (p.drag || empty)
        pxSmallLines(tr(p.drag ? S_RITA_DRAG : S_RITA_HANG), empty ? 166 : 170, empty ? 18 : 46, 8, 0, PX_CENTER);
    pxSprite(SP_RITA_TREE, TREE_X, TREE_Y);
    drawHung(*p.tree, TREE_X, TREE_Y, -1);
    // Where they meet, the buttons win over the tree: they come first.
    if (!empty)
        pxIconButton(162, 10, 28, 26, IC_TRASH, T_SPOT_0 + SPOT_TREE_BARE, PX_LIGHT, true);
    pxTextButton(72, 162, 118, 28, tr(S_RITA_LIGHT), T_SPOT_0 + SPOT_TREE_LIGHT, IC_BULB, PX_DARK);
    pxArea(TREE_X, TREE_Y + TREE_TOP, TREE_W, TREE_BOTTOM - TREE_TOP, T_SPOT_0 + SPOT_TREE, true);
}

// ---- B3 ------------------------------------------------------------------------------------------

static const int LIT_X = 39, LIT_Y = 14, FLOOR = 158;

// The room by the light from the top of the tree and from each candle.
static void drawRoom(const Tree &t)
{
    uint8_t x[TREE_MOST_THINGS + 1], y[TREE_MOST_THINGS + 1];
    int lights = 0;
    x[lights] = LIT_X + 61, y[lights++] = LIT_Y + 11;
    for (int i = 0; i < t.things; i++)
        if (t.thing[i].thing == TREE_CANDLE)
            x[lights] = LIT_X + t.thing[i].x, y[lights++] = LIT_Y + t.thing[i].y - 7;

    // A bell curve in two directions is one for the columns times one for the rows.
    float bell[PX_N], row[TREE_MOST_THINGS + 1];
    for (int i = 0; i < PX_N; i++)
        bell[i] = expf(-i * i / 1152.0f);

    memset(pxCanvas, NOTHING, PX_N * PX_N);
    pxSprite(SP_RITA_TREE, LIT_X, LIT_Y, BRANCH, SNOW);
    for (int cy = 0; cy < PX_N; cy++)
    {
        for (int i = 0; i < lights; i++)
            row[i] = bell[abs(cy - y[i])];
        for (int cx = 0; cx < PX_N; cx++)
        {
            uint8_t &cell = pxCanvas[cy * PX_N + cx];
            if (cell == SNOW)
            {
                cell = 3;
                continue;
            }
            float sum = 0;
            for (int i = 0; i < lights; i++)
                sum += bell[abs(cx - x[i])] * row[i];
            const int light = min((int)(sum * 2.6f), 4), u = cx - LIT_X, v = cy - LIT_Y;
            if (cell == BRANCH)
                cell = min(light / 2, 1);
            else if (treeCell(u - 1, v) || treeCell(u + 1, v) || treeCell(u, v - 1) || treeCell(u, v + 1))
                cell = 0; // an edge around the tree
            else if (cy < FLOOR)
                cell = 1 + min(light, 3) - (cx / 10 % 2 == 0); // striped wallpaper
            else
            {
                const float a = (cx - 100) / 78.0f, b = (cy - 174) / 15.0f, r = a * a + b * b;
                if (r < 1)
                    cell = r > .72f && r < .86f ? 5 : 3; // the rug
                else
                    cell = (cy - FLOOR) % 11 == 0 ? 0 : 1 + min(light, 3) / 2; // the floorboards
            }
        }
    }

    // The glow around the flames, one size at a time for all of them.
    static const struct { uint8_t far, gray; } GLOW[] = {{109, 2}, {53, 4}, {29, 6}}; // far: squared
    for (const auto &g : GLOW)
        for (int i = 1; i < lights; i++)
            for (int dy = -10; dy <= 10; dy++)
                for (int dx = -10; dx <= 10; dx++)
                    if (dx * dx + dy * dy <= g.far)
                        pxRect(x[i] + dx, y[i] + dy, 1, 1, g.gray);
}

void pageTreeLit(const Tree &t, int candles, bool sameRoom)
{
    findTreeCells();
    uint8_t *room = pxRoom();
    if (sameRoom && room)
        memcpy(pxCanvas, room, PX_N * PX_N);
    else
    {
        drawRoom(t);
        if (room)
            memcpy(room, pxCanvas, PX_N * PX_N);
    }
    drawHung(t, LIT_X, LIT_Y, candles);
    pxSprite(SP_RITA_SANTA_DAD, 4, 144);
    pxSprite(SP_RITA_SANTA_MOA, 140, 147);
    pxIconButton(10, 10, 26, 26, IC_CLOSE, T_BACK, PX_DARK);
}

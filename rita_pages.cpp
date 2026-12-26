#include "rita_pages.h"

#include "app.h"
#include "game_pages.h"

#include <math.h>
#include <string.h>

// ---- B1 ------------------------------------------------------------------------------------------

void pageRita()
{
    static const struct
    {
        Str name;
        PxSprite picture, pressed;
    } TILES[] = {{S_RITA_FREE, SP_RITA_START_FREE, SP_RITA_START_FREE_PRESSED},
                 {S_RITA_MIRROR, SP_RITA_START_MIRROR, SP_RITA_START_MIRROR_PRESSED},
                 {S_RITA_TREE, SP_RITA_START_TREE, SP_RITA_START_TREE_PRESSED},
                 {S_RITA_DRESS, SP_RITA_START_DRESS, SP_RITA_START_DRESS_PRESSED}};
    pxHeader(tr(S_APPS_RITA), T_BACK, true);
    for (int i = 0; i < 4; i++)
    {
        const int x = 10 + i % 2 * 91, y = 39 + i / 2 * 77;
        const PxFace f = pxButton(x, y, 89, 74, PX_LIGHT, T_SPOT_0 + SPOT_RITA_FREE + i);
        const PxSprite picture = f.pressed ? TILES[i].pressed : TILES[i].picture;
        pxSprite(picture, x + 44 - pxSpriteWidth(picture) / 2, y + 26 - pxSpriteHeight(picture) / 2 + f.d);
        pxTextMid(PX_TITLE, tr(TILES[i].name), x + 44.5f, y + 59 + f.d, f.ink);
    }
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
    pxIconButton(10, 10, 28, 26, IC_BACK, T_BACK, PX_LIGHT);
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
    pxIconButton(10, 10, 26, 26, IC_CLOSE, T_BACK, PX_LIGHT);
}

// ---- B4 and B5 -----------------------------------------------------------------------------------

const uint8_t WIDTH[WIDTHS] = {3, 6, 10}, MIRROR[MIRRORS] = {2, 4, 10, 16};

// The picture on white, and on black.
static const PxSprite WIDTH_ART[WIDTHS][2] = {{SP_RITA_WIDTH_3, SP_RITA_WIDTH_3_ON},
                                              {SP_RITA_WIDTH_6, SP_RITA_WIDTH_6_ON},
                                              {SP_RITA_WIDTH_10, SP_RITA_WIDTH_10_ON}};
static const PxSprite FILL_ART[FILLS][2] = {{SP_RITA_FILL_0, SP_RITA_FILL_0_ON},
                                            {SP_RITA_FILL_1, SP_RITA_FILL_1_ON},
                                            {SP_RITA_FILL_2, SP_RITA_FILL_2_ON},
                                            {SP_RITA_FILL_3, SP_RITA_FILL_3_ON}};
static const PxSprite WAND_ART[][2] = {{SP_RITA_PEN_VINE, SP_RITA_PEN_VINE_ON},
                                       {SP_RITA_PEN_GRASS, SP_RITA_PEN_GRASS_ON},
                                       {SP_RITA_PEN_HOUSES, SP_RITA_PEN_HOUSES_ON},
                                       {SP_RITA_PEN_CATERPILLAR, SP_RITA_PEN_CATERPILLAR_ON},
                                       {SP_RITA_PEN_RAINBOW, SP_RITA_PEN_RAINBOW_ON},
                                       {SP_RITA_PEN_PAWS, SP_RITA_PEN_PAWS_ON}};
static const PxSprite STAMP_ART[STAMPS][2] = {{SP_RITA_STAMP_STAR, SP_RITA_STAMP_STAR_ON},
                                              {SP_RITA_STAMP_HEART, SP_RITA_STAMP_HEART_ON},
                                              {SP_RITA_STAMP_FLOWER, SP_RITA_STAMP_FLOWER_ON},
                                              {SP_RITA_STAMP_CAT, SP_RITA_STAMP_CAT_ON},
                                              {SP_RITA_STAMP_DAD, SP_RITA_STAMP_DAD_ON},
                                              {SP_RITA_STAMP_MOA, SP_RITA_STAMP_MOA_ON}};
static const PxSprite MIRROR_ART[MIRRORS][2] = {{SP_RITA_MIRROR_2, SP_RITA_MIRROR_2_ON},
                                                {SP_RITA_MIRROR_4, SP_RITA_MIRROR_4_ON},
                                                {SP_RITA_MIRROR_10, SP_RITA_MIRROR_10_ON},
                                                {SP_RITA_MIRROR_16, SP_RITA_MIRROR_16_ON}};

static const int TRAY_Y = 162, TRAY_H = 28;

// Choices side by side in the tray.
struct Row
{
    int x, w, count;
    const PxSprite (*art)[2];
    int middle;     // of its picture, from the choice's left edge
    bool dots;      // of even sizes: they lie half a cell down and to the right
};
static const Row WIDTH_ROW = {PAPER_X + 1, 21, WIDTHS, WIDTH_ART, 10, true};
static const Row FILL_ROW = {PAPER_X + 65, 21, FILLS, FILL_ART, 10, false};
static const Row WAND_ROW = {PAPER_X + 3, 24, 6, WAND_ART, 12, false};
static const Row STAMP_ROW = {PAPER_X + 3, 24, STAMPS, STAMP_ART, 12, false};
static const Row MIRROR_ROW = {PAPER_X + 1, 37, MIRRORS, MIRROR_ART, 18, false};

static void drawRow(const Row &r, int chosen)
{
    for (int i = 0; i < r.count; i++)
    {
        const int x = r.x + i * r.w;
        const bool on = i == chosen;
        if (on)
            pxRect(x, TRAY_Y + 1, r.w, TRAY_H - 2, 0);
        const PxSprite s = r.art[i][on];
        pxSprite(s, x + r.middle - (pxSpriteWidth(s) - r.dots) / 2, TRAY_Y + 14 - (pxSpriteHeight(s) - r.dots) / 2);
    }
}

static int inRow(const Row &r, int x)
{
    return constrain((x - r.x) / r.w, 0, r.count - 1);
}

int trayAt(const DrawPage &p, int x)
{
    switch (p.tool)
    {
    case TOOL_PEN:
        return x < FILL_ROW.x ? inRow(WIDTH_ROW, x) : WIDTHS + inRow(FILL_ROW, x);
    case TOOL_WAND:
        return inRow(WAND_ROW, x);
    case TOOL_STAMP:
        return inRow(p.mirror ? MIRROR_ROW : STAMP_ROW, x);
    default:
        return x < FILL_ROW.x ? inRow(WIDTH_ROW, x) : -1;
    }
}

static void drawTray(const DrawPage &p)
{
    pxRect(PAPER_X, TRAY_Y, PAPER_N, TRAY_H, 0);
    pxRect(PAPER_X + 1, TRAY_Y + 1, PAPER_N - 2, TRAY_H - 2, 7);
    const bool widths = p.tool == TOOL_PEN || p.tool == TOOL_ERASER;
    if (widths)
    {
        drawRow(WIDTH_ROW, p.tool == TOOL_PEN ? p.width : p.eraser);
        pxRect(FILL_ROW.x - 1, TRAY_Y + 1, 1, TRAY_H - 2, 0);
    }
    if (p.tool == TOOL_PEN)
        drawRow(FILL_ROW, p.fill);
    else if (p.tool == TOOL_WAND)
        drawRow(WAND_ROW, p.wand);
    else if (p.tool == TOOL_STAMP)
        drawRow(p.mirror ? MIRROR_ROW : STAMP_ROW, p.mirror ? p.copies : p.stamp);
    else
    {
        const uint8_t id = T_SPOT_0 + SPOT_ERASE_ALL;
        const bool pressed = pxPressed == id;
        if (pressed)
            pxRect(FILL_ROW.x, TRAY_Y + 1, 84, TRAY_H - 2, 0);
        pxTextMid(PX_LABEL, tr(S_RITA_ERASE), FILL_ROW.x + 42, TRAY_Y + 14, pressed ? 7 : 0);
        if (!p.cable)
            pxArea(FILL_ROW.x, TRAY_Y, 85, TRAY_H, id, true);
    }
    if (!p.cable)
        pxArea(PAPER_X, TRAY_Y, p.tool == TOOL_ERASER ? 64 : PAPER_N, TRAY_H, T_SPOT_0 + SPOT_TRAY, true);
}

// The paper with what's on it, and in "Spegel" the help lines where it's untouched.
static void drawPaper(const DrawPage &p, bool tip)
{
    pxRect(PAPER_X, PAPER_Y, PAPER_N, PAPER_N, 0);
    for (int y = 1; y < PAPER_N - 1; y++)
    {
        uint8_t *cell = pxCanvas + (PAPER_Y + y) * PX_N + PAPER_X;
        for (int x = 1; x < PAPER_N - 1; x++)
            cell[x] = paperBit(p.paper->black[y], x) ? 0 : 7;
    }
    int x, y;
    for (int n = 0; p.mirror && helpDot(MIRROR[p.copies], n, &x, &y); n++)
        if (x >= 0 && !paperBit(p.paper->touched[y], x) && !(tip && y >= 136))
            pxRect(PAPER_X + x, PAPER_Y + y, 1, 1, 0);
    if (tip)
    {
        static const Str TIPS[MIRRORS] = {S_RITA_TWO, S_RITA_FOUR, S_RITA_TEN, S_RITA_SIXTEEN};
        pxSmallLines(tr(TIPS[p.copies]), PAPER_X + 75, PAPER_Y + 142, 8, 0, PX_CENTER);
    }
}

void pageDraw(const DrawPage &p)
{
    static const PxSprite TOOLS[DRAW_TOOLS + 1][2] = {{SP_RITA_TOOL_PEN_BLACK, SP_RITA_TOOL_PEN_WHITE},
                                                      {SP_RITA_TOOL_WAND_BLACK, SP_RITA_TOOL_WAND_WHITE},
                                                      {SP_RITA_TOOL_STAMP_BLACK, SP_RITA_TOOL_STAMP_WHITE},
                                                      {SP_RITA_TOOL_ERASER_BLACK, SP_RITA_TOOL_ERASER_WHITE},
                                                      {SP_RITA_TOOL_MIRROR_BLACK, SP_RITA_TOOL_MIRROR_WHITE}};
    static const PxSprite UNDO[2] = {SP_RITA_TOOL_UNDO_BLACK, SP_RITA_TOOL_UNDO_WHITE};
    static const uint8_t Y[DRAW_TOOLS] = {41, 72, 103, 134}, H[DRAW_TOOLS] = {28, 28, 28, 27};
    const int X = 10, W = 28;
    const auto tool = [](const PxSprite art[2], int y, int h, const PxFace &f) {
        const PxSprite s = art[f.ink == 7];
        pxSprite(s, X + W / 2 - pxSpriteWidth(s) / 2, y + f.d + (h - 2 - pxSpriteHeight(s)) / 2);
    };
    const auto id = [&p](int id) -> uint8_t { return p.cable ? 0 : id; }; // nothing under the tip can be tapped

    drawPaper(p, p.mirror && paperBlank(*p.paper));
    pxIconButton(X, 10, W, 28, IC_BACK, id(T_BACK), PX_DARK);
    for (int i = 0; i < DRAW_TOOLS; i++)
    {
        const PxFace f = pxButton(X, Y[i], W, H[i], i == p.tool ? PX_CHOSEN : PX_LIGHT, id(T_SPOT_0 + SPOT_TOOL + i), true);
        tool(TOOLS[i == TOOL_STAMP && p.mirror ? DRAW_TOOLS : i], Y[i], H[i], f);
    }
    tool(UNDO, 164, 26, pxButton(X, 164, W, 26, PX_LIGHT, id(T_SPOT_0 + SPOT_DRAW_UNDO), true));
    drawTray(p);
    if (!p.cable)
    {
        pxArea(PAPER_X, PAPER_Y, PAPER_N, PAPER_N, T_SPOT_0 + SPOT_PAPER, true);
        return;
    }
    pagePopup(tr(S_RITA_CABLE), tr(S_RITA_CABLE_WHY));
    pxTextButton(22, 108, 156, 28, tr(S_AIR_OKAY), T_SPOT_0 + SPOT_CABLE_OKAY, -1, PX_DARK);
}

void stampOn(Paper &paper, int stamp, int x, int y)
{
    uint8_t *room = pxRoom(), *canvas = pxCanvas;
    if (!room)
        return;
    const PxSprite s = STAMP_ART[stamp][0];
    const int w = pxSpriteWidth(s), h = pxSpriteHeight(s);
    memset(room, NOTHING, PX_N * h);
    pxCanvas = room;
    pxSprite(s, 0, 0);
    pxCanvas = canvas;
    for (int v = 0; v < h; v++)
        for (int u = 0; u < w; u++)
            if (room[v * PX_N + u] != NOTHING)
                paperPut(paper, x - w / 2 + u, y - h / 2 + v, !room[v * PX_N + u]);
}

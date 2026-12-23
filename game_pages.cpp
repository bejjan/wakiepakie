#include "game_pages.h"

#include "app.h"
#include "characters.h"

#include <stdio.h>
#include <string.h>

static uint8_t paper() { return 7 - pxInk(); }

// ---- M1: the apps --------------------------------------------------------------------------------

static PxThing windowFor(WeatherCond weather)
{
    static const PxThing WINDOWS[COND_COUNT][2] = {
        {THING_WINDOW_NONE_DAY, THING_WINDOW_NONE_NIGHT},     {THING_WINDOW_SUNNY_DAY, THING_WINDOW_SUNNY_NIGHT},
        {THING_WINDOW_PARTLY_DAY, THING_WINDOW_PARTLY_NIGHT}, {THING_WINDOW_CLOUDY_DAY, THING_WINDOW_CLOUDY_NIGHT},
        {THING_WINDOW_FOG_DAY, THING_WINDOW_FOG_NIGHT},       {THING_WINDOW_RAIN_DAY, THING_WINDOW_RAIN_NIGHT},
        {THING_WINDOW_SNOW_DAY, THING_WINDOW_SNOW_NIGHT},     {THING_WINDOW_THUNDER_DAY, THING_WINDOW_THUNDER_NIGHT},
        {THING_WINDOW_WIND_DAY, THING_WINDOW_WIND_NIGHT},
    };
    return WINDOWS[weather][pxNight];
}

static void drawPlank(int y)
{
    const int X = 8, W = 184, H = 16;
    static const uint8_t GRAIN[][2] = {{3, 30}, {60, 22}, {120, 40}, {20, 18}, {95, 26}, {150, 24}}; // column, length
    pxRect(X, y, W, H, 0);
    pxRect(X + 1, y + 1, W - 2, 3, pxNight ? 3 : 5);
    pxRect(X + 1, y + 5, W - 2, 10, pxNight ? 2 : 3);
    pxRect(X + 1, y + 14, W - 2, 1, pxNight ? 0 : 1);
    for (int i = 0; i < 6; i++)
        pxRect(X + 1 + GRAIN[i][0], y + 6 + i % 3 * 3 + i / 3, GRAIN[i][1], 1, pxNight ? 1 : 2);
    for (int j = 0; j < 3; j++) // its shadow on the wall
        for (int i = j % 2; i < W; i += 2)
            pxRect(X + i, y + H + j, 1, 1, 0);
}

// A shelf. Each thing's compartment is its button, and the whole of it turns when it's pressed. Only
// to and from black and white, so that a quick update shows it well on this page, too.
void pageApps(WeatherCond weather)
{
    static const struct { int thing; Str name; uint8_t x, w; } APPS[APP_COUNT] = {
        {THING_ALARM, S_APPS_ALARM, 38, 47}, {THING_TIMER, S_APPS_TIMER, 85, 45}, {-1, S_APPS_WEATHER, 130, 60},
        {THING_MUSIC, S_APPS_MUSIC, 10, 60}, {THING_DRESS, S_APPS_DRESS, 70, 60}, {THING_MEMORY, S_APPS_MEMORY, 130, 60},
        {THING_SOLITAIRE, S_APPS_SOLITAIRE, 10, 60}, {THING_BLOCKS, S_APPS_BLOCKS, 70, 60}, {THING_SETTINGS, S_APPS_SETTINGS, 130, 60},
    };
    const int ABOVE = 44, H = 60; // of a compartment: over the plank, and with it
    for (int row = 0; row < 3; row++)
        drawPlank(50 + row * 60);
    pxIconButton(10, 10, 26, 26, IC_CLOSE, T_BACK, PX_DARK);
    for (int i = 0; i < APP_COUNT; i++)
    {
        const auto &a = APPS[i];
        const int plank = 50 + i / 3 * 60, cx = a.x + a.w / 2;
        const bool pressed = pxPressed == T_SPOT_0 + i;
        if (pressed)
            pxBox(a.x + 1, plank - ABOVE + 1, a.w - 2, H - 1, pxInk(), PX_ROUND + 6);
        if (i == APP_WEATHER)
            pxThing(windowFor(weather), cx, plank + 1); // its sill on the plank
        else
            pxThing((PxThing)a.thing, cx, plank + (i == APP_DRESS ? -1 : 2)); // (that one hangs)
        const char *name = tr(a.name);
        const int w = pxTextWidth(PX_NAME, name) + 6, x = cx - w / 2;
        if (!pressed)
        {
            pxRect(x, plank + 3, w, 13, 0);
            pxRect(x + 1, plank + 4, w - 2, 11, pxNight ? 6 : 7);
        }
        pxText(PX_NAME, name, x + 3, plank + 13, pressed ? paper() : 0);
        pxArea(a.x, plank - ABOVE, a.w, H, T_SPOT_0 + i, false);
    }
}

// ---- L1: "Klä på" --------------------------------------------------------------------------------

static const PxSprite DRESS_HEAD[CHARACTER_COUNT][3] = {
    {SP_GAME_DRESS_DAD_HAPPY, SP_GAME_DRESS_DAD_LAUGH, SP_GAME_DRESS_DAD_EXCITED},
    {SP_GAME_DRESS_MOA_HAPPY, SP_GAME_DRESS_MOA_LAUGH, SP_GAME_DRESS_MOA_EXCITED},
};
struct Hat
{
    PxSprite picture;
    int8_t middle, brow; // its column over the middle of the head, and its row at the forehead
};
static const Hat HATS[] = {{SP_GAME_HAT_MOSSA, 22, 35}, {SP_GAME_HAT_KEPS, 22, 21}, {SP_GAME_HAT_KRONA, 22, 21},
                           {SP_GAME_HAT_PARTY, 15, 35}, {SP_GAME_HAT_TOMTE, 26, 17}};
struct Cloth
{
    PxSprite picture;
    int8_t y; // below the neck
};
static const Cloth TOPS[] = {{SP_GAME_T_SHIRT, 2}, {SP_GAME_TROJA, 1}, {SP_GAME_JACKA, 1}, {SP_GAME_REGNJACKA, 1}, {SP_GAME_OVERALL, 3}};
static const Cloth LEGS[] = {{SP_GAME_BYXOR, 38}, {SP_GAME_SHORTS, 35}, {SP_GAME_KJOL, 37}};
static const Cloth SHOES[] = {{SP_GAME_GYMPASKOR, 74}, {SP_GAME_KANGOR, 62}, {SP_GAME_STOVLAR, 62}};

// The figure is put together in pxRoom(), DOLL_W x DOLL_H cells of it, with nothing (or, later, the
// outside) around it. At DOLL_M there is a margin for the white edge it gets at night.
static const int DOLL_M = 2, DOLL_W = 128 + 2 * DOLL_M, DOLL_H = 168 + 2 * DOLL_M, MIDDLE = DOLL_M + 64;
static const uint8_t NOTHING = 255, OUTSIDE = 254;

static void wear(PxSprite s, int middle, int y)
{
    pxSprite(s, middle - pxSpriteWidth(s) / 2, y);
}

// The outside: the empty cells that can be reached from the corner.
static void findOutside(uint8_t *room)
{
    room[0] = OUTSIDE;
    for (bool more = true; more;)
    {
        more = false;
        for (int back = 0; back < 2; back++)
            for (int k = 0; k < DOLL_W * DOLL_H; k++)
            {
                int i = back ? DOLL_W * DOLL_H - 1 - k : k, x = i % DOLL_W, y = i / DOLL_W, step = back ? 1 : -1;
                uint8_t *p = room + y * PX_N + x;
                bool besides = back ? x < DOLL_W - 1 : x > 0, above = back ? y < DOLL_H - 1 : y > 0;
                if (*p == NOTHING && ((besides && p[step] == OUTSIDE) || (above && p[step * PX_N] == OUTSIDE)))
                    *p = OUTSIDE, more = true;
            }
    }
}

// From pxRoom() to (x, y) on the canvas. At night with a white edge, a cell wide.
static void layDoll(uint8_t *room, int x, int y)
{
    if (pxNight)
        findOutside(room);
    for (int j = 0; j < DOLL_H; j++)
        for (int i = 0; i < DOLL_W; i++)
        {
            uint8_t v = room[j * PX_N + i];
            if (v > 7)
            {
                if (!pxNight)
                    continue;
                bool edge = false;
                for (int b = max(0, j - 1); b <= min(DOLL_H - 1, j + 1); b++)
                    for (int a = max(0, i - 1); a <= min(DOLL_W - 1, i + 1); a++)
                        edge = edge || room[b * PX_N + a] != OUTSIDE;
                if (!edge)
                    continue;
                v = 7;
            }
            pxRect(x + i, y + j, 1, 1, v);
        }
}

static void drawDoll(const DressPage &p)
{
    uint8_t *room = pxRoom(), *canvas = pxCanvas;
    if (!room)
        return;
    auto start = [&] { memset(room, NOTHING, PX_N * PX_N); pxCanvas = room; };
    const Hat *hat = p.worn[SLOT_HAT] ? &HATS[p.worn[SLOT_HAT] - 1] : nullptr;
    int hatTop[80]; // its first row in each column
    if (hat)
    {
        start();
        pxSprite(hat->picture, 0, 0);
        for (int i = 0; i < pxSpriteWidth(hat->picture); i++)
        {
            hatTop[i] = 0;
            while (hatTop[i] < pxSpriteHeight(hat->picture) && room[hatTop[i] * PX_N + i] == NOTHING)
                hatTop[i]++;
        }
    }

    start();
    PxSprite head = DRESS_HEAD[p.character][p.face];
    const int top = p.worn[SLOT_TOP], legs = p.worn[SLOT_LEGS], shoes = p.worn[SLOT_SHOES], extra = p.worn[SLOT_EXTRA];
    const int headWidth = pxSpriteWidth(head), headHeight = pxSpriteHeight(head), neck = DOLL_M + headHeight - 4;
    const int BODY = pxSpriteWidth(SP_GAME_BODY);
    wear(SP_GAME_BODY, MIDDLE, neck);
    if (legs == WORN_BYXOR || top == WORN_OVERALL) // they hide its legs
        pxRect(MIDDLE - BODY / 2, neck + 48, BODY, 26, NOTHING);
    if (shoes == WORN_KANGOR || shoes == WORN_STOVLAR) // and these its feet
        pxRect(MIDDLE - BODY / 2, neck + 64, BODY, 28, NOTHING);
    if (legs && top != WORN_OVERALL)
        wear(LEGS[legs - 1].picture, MIDDLE, neck + LEGS[legs - 1].y);
    if (shoes)
        wear(SHOES[shoes - 1].picture, MIDDLE, neck + SHOES[shoes - 1].y);
    if (top)
        wear(TOPS[top - 1].picture, MIDDLE, neck + TOPS[top - 1].y);
    if (extra == WORN_HALSDUK)
        wear(SP_GAME_HALSDUK, MIDDLE, neck - 2);
    if (extra == WORN_VANTAR)
    {
        wear(SP_GAME_VANTE_LEFT, MIDDLE - 21, neck + 33);
        wear(SP_GAME_VANTE_RIGHT, MIDDLE + 21, neck + 33);
    }
    const int headX = MIDDLE - headWidth / 2;
    pxSprite(head, headX, DOLL_M);
    if (extra == WORN_SOLGLASOGON)
        wear(SP_GAME_SOLGLASOGON, headX + headWidth / 2 - (p.character ? 2 : 0), DOLL_M + headHeight * (p.character ? 40 : 42) / 100);

    int low = DOLL_H - 1; // the lowest row with something in it: it stands on row 189
    auto empty = [&](int row) {
        for (int i = 0; i < DOLL_W; i++)
            if (room[row * PX_N + i] != NOTHING)
                return false;
        return true;
    };
    while (low > 0 && empty(low))
        low--;
    int y = 189 - low, hatX = hat ? MIDDLE - hat->middle : 0;
    int hatY = hat ? max(9, y + DOLL_M + headHeight * 3 / 10 - hat->brow) : 0;
    if (hat && p.worn[SLOT_HAT] != WORN_PARTY) // no hair above it
        for (int i = 0; i < pxSpriteWidth(hat->picture); i++)
            if (hatTop[i] < pxSpriteHeight(hat->picture))
                pxRect(hatX + i, 0, 1, hatY - y + hatTop[i], NOTHING);
    const int X = 100 - MIDDLE;
    pxCanvas = canvas;
    layDoll(room, X, y);
    if (hat)
    {
        start();
        pxSprite(hat->picture, DOLL_M, DOLL_M);
        pxCanvas = canvas;
        layDoll(room, X + hatX - DOLL_M, hatY - DOLL_M);
    }
}

void pageDress(const DressPage &p)
{
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    pxIconButton(164, 10, 26, 26, IC_DICE, T_SPOT_0 + SPOT_DRESS_DICE, PX_DARK, true);
    pxArea(51, 0, 99, 115, T_SPOT_0 + SPOT_DRESS_FACE, true);
    drawDoll(p);
    for (int i = 0; i < SLOT_COUNT; i++)
    {
        int y = 39 + i * 30 + (i ? 1 : 0);
        pxIconButton(10, y, 26, 30, IC_BACK, T_SPOT_0 + i, PX_LIGHT, true);
        pxIconButton(164, y, 26, 30, IC_FORWARD, T_SPOT_0 + SPOT_DRESS_NEXT + i, PX_LIGHT, true);
    }
}

// ---- L2: Memory ----------------------------------------------------------------------------------

static const PxSprite MEMORY_FACE[MEMORY_FACES] = {
    SP_GAME_MEMORY_DAD_LAUGH,   SP_GAME_MEMORY_MOA_EXCITED, SP_GAME_MEMORY_DAD_SLEEPING, SP_GAME_MEMORY_MOA_SLEEPING,
    SP_GAME_MEMORY_DAD_SHOCKED, SP_GAME_MEMORY_MOA_LAUGH,   SP_GAME_MEMORY_DAD_EXCITED,  SP_GAME_MEMORY_MOA_SURPRISED};

void memoryCardPlace(int card, int *x, int *y, int *w, int *h)
{
    *x = 10 + card % 4 * 45 + (card % 4 > 1 ? 1 : 0), *y = 39 + card / 4 * 51;
    *w = 44, *h = 49;
}

// The thick outline of the card that's pressed: in the gap around it and inside, not on its neighbours.
static void frameMemory(int x, int y, int w, int h, uint8_t inside)
{
    pxFrame(x - 1, y - 1, w + 2, h + 2, 3, 1, 3, pxInk());
    pxFrame(x, y, w, h, 3, 4, 2, inside);
}

void pageMemory(const MemoryPage &p)
{
    const bool pair = p.pair >= 0, cheer = pair && p.cheer;
    pxHeader(tr(cheer ? S_MEMORY_PAIR : S_APPS_MEMORY), T_BACK);
    char found[8];
    snprintf(found, sizeof(found), "%d/%d", p.found - (pair && !cheer), MEMORY_PAIRS);
    pxText(PX_LABEL, found, 188, 28, pxInk(), PX_RIGHT);
    for (int i = 0; i < MEMORY_CARDS; i++)
    {
        int x, y, W, H;
        memoryCardPlace(i, &x, &y, &W, &H);
        pxArea(x, y, W, H, T_SPOT_0 + i, true);
        if (i == p.turning)
        {
            pxBox(x + W / 2 - 5, y, 10, H, pxInk(), 2);
            pxRect(x + W / 2 - 1, y + 2, 4, H - 4, paper());
            continue;
        }
        if (p.card[i] == CARD_DOWN)
        {
            // Black with a sun on it, twice as large as the icon.
            PxFace f = pxKey(x, y, W, H, false, pxNight ? PX_LIGHT : PX_DARK);
            pxIconTwice(IC_SUN, x + W / 2, y + 23, f.ink);
            if (i == p.pressed)
                frameMemory(x, y, W, H, f.ink);
            continue;
        }
        pxBox(x, y, W, H, pxInk(), 3);
        pxBox(x + 1, y + 1, W - 2, H - 2, 7, 2);
        PxSprite face = MEMORY_FACE[p.face[i]];
        pxSprite(face, x + W / 2 - pxSpriteWidth(face) / 2, y + 25 - pxSpriteHeight(face) / 2);
        const bool ofPair = pair && p.card[i] == CARD_FOUND && p.face[i] == p.pair;
        if (p.card[i] == CARD_CHOSEN || (ofPair && !cheer))
            pxFrame(x + 1, y + 1, W - 2, H - 2, 2, 2, 2, 0);
        if (i == p.pressed)
            frameMemory(x, y, W, H, 0);
        if (p.card[i] == CARD_FOUND && (cheer || !ofPair)) // ticked off, a new pair with a large one
        {
            const int size = ofPair ? 30 : 16, cx = x + W - 2 - size / 2, cy = y + H - 2 - size / 2;
            pxBox(cx - size / 2 - 1, cy - size / 2 - 1, size + 2, size + 2, 7, ofPair ? 9 : 6);
            pxBox(cx - size / 2, cy - size / 2, size, size, 0, ofPair ? 8 : 5);
            ofPair ? pxIconTwice(IC_CHECK, cx, cy, 7) : pxIcon(IC_CHECK, cx, cy, 7);
        }
    }
}

// ---- L3: "Patiens" -------------------------------------------------------------------------------

static const int CARD_W = 26, CARD_H = 34, TOP_Y = 4, PILES_Y = 42;
static const PxSprite SUIT[] = {SP_GAME_SUIT_HEARTS, SP_GAME_SUIT_SPADES, SP_GAME_SUIT_DIAMONDS, SP_GAME_SUIT_CLUBS};
static const PxSprite SUIT_NARROW[] = {SP_GAME_SUIT_HEARTS_NARROW, SP_GAME_SUIT_SPADES_NARROW,
                                       SP_GAME_SUIT_DIAMONDS_NARROW, SP_GAME_SUIT_CLUBS_NARROW};
static const PxSprite SUIT_BIG[] = {SP_GAME_SUIT_HEARTS_BIG, SP_GAME_SUIT_SPADES_BIG, SP_GAME_SUIT_DIAMONDS_BIG,
                                    SP_GAME_SUIT_CLUBS_BIG};

static int pileX(int i) { return 3 + i * 28; }

static void drawCard(int card, int x, int y, bool covered)
{
    int suit = solSuit(card), rank = solRank(card);
    bool black = suit % 2; // spades and clubs: a black strip at the top
    uint8_t ink = black ? 7 : 0;
    pxBox(x, y, CARD_W, CARD_H, pxNight ? 7 : 0, 2);
    pxBox(x + 1, y + 1, CARD_W - 2, CARD_H - 2, 7, 1);
    if (black)
        pxBox(x + 1, y + 1, CARD_W - 2, 12, 0, 1);
    char number[4];
    snprintf(number, sizeof(number), "%d", rank);
    const char *text = rank == 1 ? "A" : rank == 11 ? tr(S_CARDS_JACK) : rank == 12 ? tr(S_CARDS_QUEEN) : rank == 13 ? tr(S_CARDS_KING) : number;
    bool wide = rank == 11 && text[1]; // "Kn" leaves less room for the suit
    pxText(PX_LABEL, text, x + (wide ? 2 : 3), y + 12, ink);
    if (wide)
        pxSprite(SUIT_NARROW[suit], x + CARD_W - 9, y + 3, ink, 7 - ink);
    else
        pxSprite(SUIT[suit], x + CARD_W - 11, y + 2, ink, 7 - ink);
    if (!covered)
        pxSprite(SUIT_BIG[suit], x + (CARD_W - pxSpriteWidth(SUIT_BIG[suit])) / 2, y + 14);
}

static void drawBack(int x, int y)
{
    uint8_t ink = pxInk();
    pxBox(x, y, CARD_W, CARD_H, ink, 2);
    pxBox(x + 1, y + 1, CARD_W - 2, CARD_H - 2, 7 - ink, 1);
    for (int j = 0; j < CARD_H - 6; j++)
        for (int i = 0; i < CARD_W - 6; i++)
            if ((i + j) % 6 == 0 || (i - j) % 6 == 0)
                pxRect(x + 3 + i, y + 3 + j, 1, 1, ink);
}

static void drawPlace(int x, int y, int suit) // an empty one, dashed; suit: -1 for none
{
    uint8_t ink = pxInk();
    pxBox(x, y, CARD_W, CARD_H, ink, 2);
    for (int j = 0; j < CARD_H; j++) // two cells of every four
        for (int i = 0; i < CARD_W; i++)
            if ((i + j) % 4 < 2 && pxCanvas[(y + j) * PX_N + x + i] == ink)
                pxRect(x + i, y + j, 1, 1, 7 - ink);
    pxBox(x + 1, y + 1, CARD_W - 2, CARD_H - 2, 7 - ink, 1);
    if (suit >= 0)
        pxSprite(SUIT[suit], x + 8, y + 12, ink, 7 - ink);
}

// Where the cards of a pile are, up to and with card n; returns its row.
static int cardY(const SolPile &p, int n, int *strip)
{
    int open = p.count - p.hidden, step = open > 1 ? min(14, (98 - p.hidden * 3) / (open - 1)) : 0;
    if (strip)
        *strip = step;
    return PILES_Y + min(n, (int)p.hidden) * 3 + max(0, n - p.hidden) * step;
}

int solitaireAt(const Solitaire &s, int x, int y, int *card, int *strip)
{
    int i = constrain((x - 2) / 28, 0, SOL_PILES - 1);
    *card = *strip = 0;
    if (y < 40)
        return i == 0 ? SOL_STOCK : i == 1 ? SOL_TURNED : i > 2 ? SOL_SUIT + i - 3 : -1;
    const SolPile &p = s.pile[i];
    if (!p.count || y >= 175)
        return -1;
    int k = p.count - 1;
    while (k > p.hidden && y < cardY(p, k, strip))
        k--;
    cardY(p, k, strip);
    *card = k;
    return i;
}

// A thick frame around a card, or around those that move together: h cells of it.
static void frameCard(int x, int y, int h)
{
    pxFrame(x - 2, y - 2, CARD_W + 4, h + 4, 3, 2, 2, pxInk());
    if (pxNight)
        pxFrame(x, y, CARD_W, h, 2, 1, 1, 0);
}

void solitairePlace(const Solitaire &s, int at, int card, int *x, int *y)
{
    *x = pileX(at < SOL_PILES ? at : at == SOL_STOCK ? 0 : at == SOL_TURNED ? 1 : 3 + at - SOL_SUIT);
    *y = at < SOL_PILES ? cardY(s.pile[at], card, nullptr) : TOP_Y;
}

// What's pressed: as thick, but the cards under it stay readable. On its way it's drawn here, too.
static void drawPressed(const SolitairePage &p)
{
    const Solitaire &s = *p.game;
    const int at = p.pressed, card = p.pressedCard;
    int x, y, h = CARD_H;
    solitairePlace(s, at, card, &x, &y);
    if (at < SOL_PILES)
        h += cardY(s.pile[at], s.pile[at].count - 1, nullptr) - y;
    const bool covers = at < SOL_PILES && card > 0 && !p.halfway;
    if (p.halfway)
    {
        const int top = y;
        x = (x + p.x) / 2, y = (y + p.y) / 2;
        if (at >= SOL_SUIT)
            drawCard((at - SOL_SUIT) * 13 + s.up[at - SOL_SUIT] - 1, x, y, false);
        else
            for (int k = card; k < s.pile[at].count; k++)
                drawCard(s.pile[at].cards[k], x, y + cardY(s.pile[at], k, nullptr) - top, k < s.pile[at].count - 1);
    }
    pxFrame(x - 2, y - 2 + covers, CARD_W + 4, h + 4 - covers, 3, 2, 2, pxInk());
    if (pxNight)
        pxFrame(x, y + covers, CARD_W, h - covers, 2, 1, 1, 0);
}

static void drawPopup(const char *line)
{
    const int X = 14, Y = 55, W = 172, H = 90;
    pxBox(X, Y, W, H, paper(), 5);
    pxBox(X + 2, Y + 2, W - 4, H - 4, pxInk(), 4);
    pxBox(X + 4, Y + 4, W - 8, H - 8, paper(), 3);
    pxText(PX_TITLE, tr(S_CARDS_NEW_TITLE), 100, 80, pxInk(), PX_CENTER);
    pxText(PX_LABEL, line, 100, 98, pxInk(), PX_CENTER);
    pxTextButton(22, 108, 76, 28, tr(S_CARDS_NO), T_SPOT_0 + SPOT_NO, -1, PX_LIGHT);
    pxTextButton(102, 108, 76, 28, tr(S_CARDS_NEW), T_SPOT_0 + SPOT_YES, -1, PX_DARK);
}

void pageSolitaire(const SolitairePage &p)
{
    const Solitaire &s = *p.game;
    pxRect(0, 0, PX_N, PX_N, paper()); // the whole screen, without the frame
    if (s.stockCount)
        drawBack(pileX(0), TOP_Y);
    else
        drawPlace(pileX(0), TOP_Y, -1);
    if (s.turnedCount)
        drawCard(s.turned[s.turnedCount - 1], pileX(1), TOP_Y, false);
    else
        drawPlace(pileX(1), TOP_Y, -1);
    for (int i = 0; i < SOL_SUITS; i++)
    {
        int up = s.up[i] - (p.halfway && p.pressed == SOL_SUIT + i);
        if (up)
            drawCard(i * 13 + up - 1, pileX(3 + i), TOP_Y, false);
        else
            drawPlace(pileX(3 + i), TOP_Y, i);
    }
    for (int i = 0; i < SOL_PILES; i++)
    {
        const SolPile &pile = s.pile[i];
        const int count = p.halfway && p.pressed == i ? p.pressedCard : pile.count;
        if (!count)
            drawPlace(pileX(i), PILES_Y, -1);
        for (int k = 0; k < count; k++)
            if (k < pile.hidden)
                drawBack(pileX(i), cardY(pile, k, nullptr));
            else
                drawCard(pile.cards[k], pileX(i), cardY(pile, k, nullptr), k < count - 1);
    }
    if (p.tipStock)
        frameCard(pileX(0), TOP_Y, CARD_H);
    if (p.tip)
    {
        auto last = [&](int pile) { return cardY(s.pile[pile], max(0, s.pile[pile].count - 1), nullptr); };
        int from = p.tip->from, to = p.tip->to;
        if (from == SOL_TURNED)
            frameCard(pileX(1), TOP_Y, CARD_H);
        else
        {
            int y = cardY(s.pile[from], p.tip->card, nullptr);
            frameCard(pileX(from), y, last(from) + CARD_H - y);
        }
        if (to >= SOL_SUIT)
            frameCard(pileX(3 + to - SOL_SUIT), TOP_Y, CARD_H);
        else
            frameCard(pileX(to), last(to), CARD_H);
    }
    if (p.pressed >= 0)
        drawPressed(p);

    const int Y = 177, H = 22;
    static const struct { PxIcon icon; int text; uint8_t id; int x, w; bool stays; } BUTTONS[] = {
        {IC_BACK, -1, T_BACK, 3, 30, false},
        {IC_UNDO, S_CARDS_UNDO, T_SPOT_0 + SPOT_UNDO, 35, 62, true},
        {IC_BULB, S_CARDS_TIP, T_SPOT_0 + SPOT_TIP, 99, 55, true},
        {IC_CARDS, -1, T_SPOT_0 + SPOT_NEW, 156, 41, false},
    };
    for (const auto &b : BUTTONS)
    {
        PxFace f = pxButton(b.x, Y, b.w, H, b.id == T_BACK ? PX_DARK : PX_LIGHT, p.ask ? 0 : b.id, b.stays);
        pxGroup(b.x, b.x + b.w, pxMid(Y, H, f.d), b.icon, PX_LABEL, b.text < 0 ? nullptr : tr((Str)b.text), f.ink, 5);
    }
    if (p.ask)
        drawPopup(tr(p.ask == ASK_STUCK ? S_CARDS_STUCK : S_CARDS_LOST));
    else
        pxArea(0, 0, PX_N, 175, T_SPOT_0 + SPOT_TABLE, true);
}

// ---- L4: "Klossar" -------------------------------------------------------------------------------

static const int BOARD_X = 10, BOARD_Y = 37, SQUARE = BLOCK_SQUARE, BOARD = 6 * SQUARE + 3; // with its frame of two cells

void blocksCell(int x, int y, int *column, int *row)
{
    *column = constrain((x - BOARD_X - 2) / SQUARE, 0, BLOCKS_SIDE - 1);
    *row = constrain((y - BOARD_Y - 2) / SQUARE, 0, BLOCKS_SIDE - 1);
}

void pageBlocks(const Blocks &b, int level, int chosen, int pressed, int shift)
{
    const uint8_t ink = pxInk();
    const int X = BOARD_X + 2, Y = BOARD_Y + 2;
    pxHeader(tr(S_APPS_BLOCKS), T_BACK);
    char text[24];
    snprintf(text, sizeof(text), tr(S_BLOCKS_LEVEL), level);
    pxText(PX_LABEL, text, 188, 28, ink, PX_RIGHT);
    pxBox(BOARD_X, BOARD_Y, BOARD, BOARD, ink, 2);
    pxRect(X, Y, BOARD - 4, BOARD - 4, paper());
    pxRect(BOARD_X + BOARD - 2, Y + 2 * SQUARE + 1, 2, SQUARE - 3, paper()); // the way out
    pxArea(BOARD_X, BOARD_Y, BOARD, BOARD, T_SPOT_0 + SPOT_BOARD, true);
    for (int j = 0; j < BLOCKS_SIDE; j++)
        for (int i = 0; i < BLOCKS_SIDE; i++)
            pxRect(X + i * SQUARE + 11, Y + j * SQUARE + 11, 2, 2, ink);
    if (chosen >= 0) // rings: where it can go
    {
        const Block &k = b.block[chosen];
        int first, last;
        blockReach(b, chosen, &first, &last);
        for (int n = first; n <= last; n++)
        {
            int at = k.across ? k.x : k.y;
            if (n >= at && n < at + k.length)
                continue;
            int x = X + (k.across ? n : k.x) * SQUARE + 6, y = Y + (k.across ? k.y : n) * SQUARE + 6;
            pxBox(x, y, 12, 12, ink, 2);
            pxBox(x + 2, y + 2, 8, 8, paper(), 1);
        }
    }
    for (int i = 0; i < b.count; i++)
    {
        const Block &k = b.block[i];
        int x = X + k.x * SQUARE, y = Y + k.y * SQUARE;
        if (i == pressed)
            (k.across ? x : y) += shift;
        int w = (k.across ? k.length : 1) * SQUARE - 1, h = (k.across ? 1 : k.length) * SQUARE - 1;
        PxFace f = pxKey(x, y, w, h, i == chosen, i ? PX_LIGHT : PX_DARK);
        if (!i)
            pxIcon(IC_FACE, x + w / 2.0f, pxMid(y, h, f.d), f.ink);
        for (int n = 0; i && n < h - 8; n++) // the grain of the wood
            for (int m = 0; m < w - 6; m++)
                if (k.across ? n % 5 == 2 && (m + n * 3) % 13 < 9 : m % 5 == 2 && (n + m * 3) % 13 < 9)
                    pxRect(x + 3 + m, y + 3 + n + f.d, 1, 1, f.ink);
        if (i == pressed) // an outline in the gap around it and just inside, over none of the others
        {
            pxFrame(x - 1, y - 1, w + 2, h + 2, 2, 1, 2, ink);
            pxFrame(x, y, w, h, 2, 2, 1, f.ink);
        }
    }
    pxIcon(IC_FORWARD, BOARD_X + BOARD + 3, Y + 2 * SQUARE + 12, ink);
    pxIconButton(166, 130, 24, 28, IC_UNDO, T_SPOT_0 + SPOT_BLOCK_UNDO, PX_LIGHT, true);
    pxIconButton(166, 161, 24, 29, IC_RESET, T_SPOT_0 + SPOT_AGAIN, PX_LIGHT, true);
}

// ---- Well done! ----------------------------------------------------------------------------------

void pageWon(PxSprite head, const char *shout, const char *small, const char *button)
{
    pxIconButton(10, 10, 26, 26, IC_CLOSE, T_BACK, PX_DARK);
    pxSprite(head, 100 - pxSpriteWidth(head) / 2, 12);
    pxBurst(172, 34, 103, pxNight);
    pxText(PX_TITLE, shout, 100, 129, pxInk(), PX_CENTER);
    pxText(PX_LABEL, small, 100, 153, pxInk(), PX_CENTER);
    PxFace f = pxButton(10, 161, 180, 29, PX_DARK, T_SPOT_0);
    pxTextMid(PX_TITLE, button, 100, pxMid(161, 29, f.d), f.ink);
}

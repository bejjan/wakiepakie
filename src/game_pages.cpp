#include "game_pages.h"

#include "cheer.h"

#include "app.h"
#include "characters.h"
#include "screens.h"

#include <math.h>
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
    return WINDOWS[weather][isNight(nowMinuteOfDay())]; // what's outside, not the page's colours
}

static void drawPlank(int y)
{
    const int X = 8, W = 184, H = 16;
    static const uint8_t GRAIN[][2] = {{3, 30}, {60, 22}, {120, 40}, {20, 18}, {95, 26}, {150, 24}}; // column, length
    pxRect(X, y, W, H, 0);
    pxRect(X + 1, y + 1, W - 2, 3, 5);
    pxRect(X + 1, y + 5, W - 2, 10, 3);
    pxRect(X + 1, y + 14, W - 2, 1, 1);
    for (int i = 0; i < 6; i++)
        pxRect(X + 1 + GRAIN[i][0], y + 6 + i % 3 * 3 + i / 3, GRAIN[i][1], 1, 2);
    for (int j = 0; j < 3; j++) // its shadow on the wall
        for (int i = j % 2; i < W; i += 2)
            pxRect(X + i, y + H + j, 1, 1, 0);
}

struct OnShelf
{
    int thing; // -1: the window
    Str name;
    uint8_t x, w, plank; // its compartment, and what it stands on
};

// Each thing's compartment is its button, and the whole of it turns when it's pressed. Only to and
// from black and white, so that a quick update shows it well on these pages, too.
static void drawThings(const OnShelf *things, int count, WeatherCond weather)
{
    const int ABOVE = 44, H = 60; // of a compartment: over the plank, and with it
    for (int i = 0; i < count; i++)
    {
        const OnShelf &a = things[i];
        const int cx = a.x + a.w / 2;
        const bool pressed = pxPressed == T_SPOT_0 + i;
        if (pressed)
            pxBox(a.x + 1, a.plank - ABOVE + 1, a.w - 2, H - 1, pxInk(), PX_ROUND + 6);
        if (a.thing < 0)
            pxThing(windowFor(weather), cx, a.plank + 1); // its sill on the plank
        else
            pxThing((PxThing)a.thing, cx, a.plank + 2);
        const char *name = tr(a.name);
        const int w = pxTextWidth(PX_NAME, name) + 6, x = cx - w / 2;
        if (!pressed)
        {
            pxRect(x, a.plank + 3, w, 13, 0);
            pxRect(x + 1, a.plank + 4, w - 2, 11, 7);
        }
        pxText(PX_NAME, name, x + 3, a.plank + 13, pressed ? paper() : 0);
        pxArea(a.x, a.plank - ABOVE, a.w, H, T_SPOT_0 + i, false);
    }
}

// In two columns, clear of the cross.
void pageApps(WeatherCond weather)
{
    static const OnShelf APPS[APP_COUNT] = {
        {THING_ASK, S_APPS_ASK, 38, 52, 50},      {-1, S_APPS_WEATHER, 100, 72, 50},
        {THING_MUSIC, S_APPS_MUSIC, 28, 72, 110}, {THING_RITA, S_APPS_RITA, 100, 72, 110},
        {THING_GAMES, S_APPS_GAMES, 28, 72, 170}, {THING_SETTINGS, S_APPS_SETTINGS, 100, 72, 170},
    };
    for (int y = 50; y <= 170; y += 60)
        drawPlank(y);
    pxBackButton(true);
    drawThings(APPS, APP_COUNT, weather);
}

// ---- M1s: the box of games -----------------------------------------------------------------------

void pageGames()
{
    static const OnShelf GAMES[BOX_COUNT] = {
        {THING_QUIZ, S_APPS_QUIZ, 10, 90, 98},           {THING_MATHS, S_APPS_MATHS, 100, 90, 98},
        {THING_MEMORY, S_APPS_MEMORY, 10, 60, 170},      {THING_SOLITAIRE, S_APPS_SOLITAIRE, 70, 60, 170},
        {THING_BLOCKS, S_APPS_BLOCKS, 130, 60, 170},
    };
    drawPlank(98);
    drawPlank(170);
    pxBackButton(true);
    const char *name = tr(S_APPS_GAMES);
    const int text = pxTextWidth(PX_TITLE, name), w = text + 14, x = 100 - w / 2;
    pxRect(x, 12, w, 23, 0);
    pxRect(x + 1, 13, w - 2, 21, 7);
    pxText(PX_TITLE, name, 100 - (text + 1) / 2, 30, 0);
    drawThings(GAMES, BOX_COUNT, COND_NONE);
}

// ---- L2a, L3a, L3f, L4a, L6a: a game's title screen -----------------------------------------------

void pageGameTitle(bool goingOn)
{
    const int Y = 162, H = 30;
    const char *text = tr(goingOn ? S_TITLE_GO_ON : S_TITLE_START);
    const int w = max(96, pxTextWidth(PX_TITLE, text) + 32);
    pxBackButton(true);
    const PxFace f = pxButton(100 - w / 2, Y, w, H, PX_LIGHT, T_SPOT_0);
    pxTextMid(PX_TITLE, text, 100, pxMid(Y, H, f.d) + (strstr(text, "Ä") != nullptr), f.ink); // (its dots need room)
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
// What's on the body, in the order it's drawn: the first is innermost. Low shoes are under the trouser
// legs, but trousers go down into the boots and the skirt lies over them.
static const struct
{
    Slot slot;
    uint8_t worn;
    PxSprite picture; // each has its place on the screen
} LAYERS[] = {
    {SLOT_SHOES, WORN_SKOR, SP_WORN_SKOR},          {SLOT_LEGS, WORN_BYXOR, SP_WORN_BYXOR},
    {SLOT_LEGS, WORN_SHORTS, SP_WORN_SHORTS},       {SLOT_TOP, WORN_OVERALL, SP_WORN_OVERALL},
    {SLOT_SHOES, WORN_KANGOR, SP_WORN_KANGOR},      {SLOT_SHOES, WORN_STOVLAR, SP_WORN_STOVLAR},
    {SLOT_LEGS, WORN_KJOL, SP_WORN_KJOL},           {SLOT_TOP, WORN_T_SHIRT, SP_WORN_T_SHIRT},
    {SLOT_TOP, WORN_TROJA, SP_WORN_TROJA},          {SLOT_TOP, WORN_JACKA, SP_WORN_JACKA},
    {SLOT_TOP, WORN_REGNJACKA, SP_WORN_REGNJACKA},  {SLOT_MITTS, 1, SP_WORN_VANTAR},
    {SLOT_SCARF, 1, SP_WORN_HALSDUK},
};

// The figure is put together in pxRoom(), where it is on the screen, with nothing around it. It has the
// columns from DOLL_X on.
static const int DOLL_X = 125, MIDDLE = 157, CHIN = 105;
static const uint8_t NOTHING = 255;

// From pxRoom() to the canvas.
static void layDoll(const uint8_t *room)
{
    for (int y = 0; y < PX_N; y++)
        for (int x = DOLL_X; x < PX_N; x++)
            if (room[y * PX_N + x] != NOTHING)
                pxCanvas[y * PX_N + x] = room[y * PX_N + x];
}

static void drawDoll(const DressPage &p)
{
    uint8_t *room = pxRoom(), *canvas = pxCanvas;
    if (!room)
        return;
    const uint8_t *worn = p.outfit.worn;
    const Hat *hat = worn[SLOT_HAT] ? &HATS[worn[SLOT_HAT] - 1] : nullptr;
    pxCanvas = room;
    int hatTop[80]; // its first row in each column
    if (hat)
    {
        memset(room, NOTHING, PX_N * PX_N);
        pxSprite(hat->picture, 0, 0);
        for (int i = 0; i < pxSpriteWidth(hat->picture); i++)
        {
            hatTop[i] = 0;
            while (hatTop[i] < pxSpriteHeight(hat->picture) && room[hatTop[i] * PX_N + i] == NOTHING)
                hatTop[i]++;
        }
    }

    memset(room, NOTHING, PX_N * PX_N);
    // The body without what would show beside the clothes: its shorts, and its feet.
    static const PxSprite BODY[2][2] = {{SP_WORN_BODY, SP_WORN_BODY_SHOD}, {SP_WORN_BODY_COVERED, SP_WORN_BODY_COVERED_SHOD}};
    pxSpriteInPlace(BODY[worn[SLOT_LEGS] || worn[SLOT_TOP] == WORN_OVERALL][worn[SLOT_SHOES] != 0]);
    for (const auto &l : LAYERS)
        if (worn[l.slot] == l.worn)
            pxSpriteInPlace(l.picture);

    // Moa laughs with a tilt, and sunglasses don't.
    const bool glasses = worn[SLOT_GLASSES], moa = p.character == CHAR_MOA;
    PxSprite head = DRESS_HEAD[p.character][glasses && moa ? FACE_HAPPY : p.face];
    const int height = pxSpriteHeight(head), headY = CHIN - height;
    pxSprite(head, MIDDLE - pxSpriteWidth(head) / 2, headY);
    if (glasses)
        pxSprite(SP_GAME_SOLGLASOGON, MIDDLE - pxSpriteWidth(SP_GAME_SOLGLASOGON) / 2 - (moa ? 2 : 0),
                 headY + height * (moa ? 40 : 42) / 100);
    if (hat)
    {
        const int x = MIDDLE - hat->middle, y = max(9, headY + height * 3 / 10 - hat->brow);
        if (worn[SLOT_HAT] != WORN_PARTY) // no hair above it
            for (int i = 0; i < pxSpriteWidth(hat->picture); i++)
                if (hatTop[i] < pxSpriteHeight(hat->picture))
                    pxRect(x + i, 0, 1, y + hatTop[i], NOTHING);
        pxSprite(hat->picture, x, y);
    }
    pxCanvas = canvas;
    layDoll(room);
}

const Garment WARDROBE[GARMENTS_THERE] = {
    {SLOT_HAT, WORN_MOSSA},   {SLOT_HAT, WORN_KEPS},     {SLOT_HAT, WORN_KRONA},     {SLOT_HAT, WORN_TOMTE},
    {SLOT_HAT, WORN_PARTY},   {SLOT_GLASSES, 1},         {SLOT_SCARF, 1},            {SLOT_MITTS, 1},
    {SLOT_TOP, WORN_T_SHIRT}, {SLOT_TOP, WORN_TROJA},    {SLOT_TOP, WORN_JACKA},     {SLOT_TOP, WORN_REGNJACKA},
    {SLOT_TOP, WORN_OVERALL}, {SLOT_LEGS, WORN_BYXOR},   {SLOT_LEGS, WORN_SHORTS},   {SLOT_LEGS, WORN_KJOL},
    {SLOT_SHOES, WORN_SKOR},  {SLOT_SHOES, WORN_KANGOR}, {SLOT_SHOES, WORN_STOVLAR},
};

static const int WARDROBE_X = 9, WARDROBE_Y = 39, COMPARTMENT_W = 28, COMPARTMENT_H = 30, COLUMNS = 4, ROWS = 5;

int wardrobeAt(int x, int y)
{
    return constrain((y - WARDROBE_Y - 1) / COMPARTMENT_H, 0, ROWS - 1) * COLUMNS +
           constrain((x - WARDROBE_X - 1) / COMPARTMENT_W, 0, COLUMNS - 1);
}

// Four by five compartments, with rails for what hangs. What's worn has its compartment turned. There's
// no pressed look: a tap turns it at once.
static void drawWardrobe(const Outfit &o)
{
    // For white compartments, and with a light edge for black ones.
    static const PxSprite PICTURES[GARMENTS_THERE][2] = {
        {SP_WARDROBE_MOSSA, SP_WARDROBE_MOSSA_RIM},         {SP_WARDROBE_KEPS, SP_WARDROBE_KEPS_RIM},
        {SP_WARDROBE_KRONA, SP_WARDROBE_KRONA_RIM},         {SP_WARDROBE_TOMTE, SP_WARDROBE_TOMTE_RIM},
        {SP_WARDROBE_PARTY, SP_WARDROBE_PARTY_RIM},         {SP_WARDROBE_SOLGLASOGON, SP_WARDROBE_SOLGLASOGON_RIM},
        {SP_WARDROBE_HALSDUK, SP_WARDROBE_HALSDUK_RIM},     {SP_WARDROBE_VANTAR, SP_WARDROBE_VANTAR_RIM},
        {SP_WARDROBE_T_SHIRT, SP_WARDROBE_T_SHIRT_RIM},     {SP_WARDROBE_TROJA, SP_WARDROBE_TROJA_RIM},
        {SP_WARDROBE_JACKA, SP_WARDROBE_JACKA_RIM},         {SP_WARDROBE_REGNJACKA, SP_WARDROBE_REGNJACKA_RIM},
        {SP_WARDROBE_OVERALL, SP_WARDROBE_OVERALL_RIM},     {SP_WARDROBE_BYXOR, SP_WARDROBE_BYXOR_RIM},
        {SP_WARDROBE_SHORTS, SP_WARDROBE_SHORTS_RIM},       {SP_WARDROBE_KJOL, SP_WARDROBE_KJOL_RIM},
        {SP_WARDROBE_SKOR, SP_WARDROBE_SKOR_RIM},           {SP_WARDROBE_KANGOR, SP_WARDROBE_KANGOR_RIM},
        {SP_WARDROBE_STOVLAR, SP_WARDROBE_STOVLAR_RIM},
    };
    const int X = WARDROBE_X, Y = WARDROBE_Y, W = COMPARTMENT_W, H = COMPARTMENT_H;
    pxRect(X, Y, COLUMNS * W + 2, ROWS * H + 2, pxInk());
    pxRect(X + 2, Y + 2, COLUMNS * W - 2, ROWS * H - 2, paper());
    for (int row = 1; row < ROWS; row++)
        pxRect(X + 2, Y + row * H - 1, COLUMNS * W - 2, 2, pxInk());
    pxArea(X + 1, Y + 1, COLUMNS * W, (ROWS - 1) * H, T_SPOT_0 + SPOT_WARDROBE, true);
    pxArea(X + 1, Y + 1 + (ROWS - 1) * H, (COLUMNS - 1) * W, H, T_SPOT_0 + SPOT_WARDROBE, true); // beside the dice
    for (int i = 0; i <= GARMENTS_THERE; i++)
    {
        const int row = i / COLUMNS, x = X + 1 + i % COLUMNS * W, y = Y + 1 + row * H;
        if (i == GARMENTS_THERE)
        {
            pxIconButton(x + 1, y + 1, 26, 26, IC_DICE, T_SPOT_0 + SPOT_DRESS_DICE, PX_LIGHT, true);
            break;
        }
        const bool worn = o.worn[WARDROBE[i].slot] == WARDROBE[i].worn, hangs = row == 2 || row == 3;
        if (hangs)
            pxRect(max(x, X + 2), y + 3, min(W, X + COLUMNS * W - max(x, X + 2)), 1, pxInk());
        if (worn)
            pxBox(x + 1, y + 1, W - 2, H - 2, pxInk());
        const PxSprite picture = PICTURES[i][worn];
        if (hangs)
            pxRect(x + W / 2 - 1, y + 2, 2, max(pxSpriteTop(picture) - y - 1, 2), worn ? 7 : 0);
        pxSpriteInPlace(picture);
    }
}

void pageDress(const DressPage &p)
{
    pxBackButton();
    drawWardrobe(p.outfit);
    for (int i = 0; i < CHARACTER_COUNT; i++)
    {
        const int x = 67 + i * 29;
        PxFace f = pxButton(x, 10, 27, 26, i == p.character ? PX_CHOSEN : PX_LIGHT, T_SPOT_0 + SPOT_DRESS_FACE + i, true);
        pxSmallHead((CharacterId)i, x + 13.5f, pxMid(10, 26, f.d) - .5f, f.ink);
    }
    drawDoll(p);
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
    pxBox(x, y, CARD_W, CARD_H, 0, 2);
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
        pxSprite(SUIT_BIG[suit], x + (CARD_W - pxSpriteWidth(SUIT_BIG[suit])) / 2, y + 23 - pxSpriteHeight(SUIT_BIG[suit]) / 2);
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
}

void pagePopup(const char *title, const char *line)
{
    const int X = 14, Y = 55, W = 172, H = 90;
    pxBox(X, Y, W, H, paper(), 5);
    pxBox(X + 2, Y + 2, W - 4, H - 4, pxInk(), 4);
    pxBox(X + 4, Y + 4, W - 8, H - 8, paper(), 3);
    pxText(PX_TITLE, title, 100, 80, pxInk(), PX_CENTER);
    pxText(PX_LABEL, line, 100, 98, pxInk(), PX_CENTER);
}

static void drawPopup(const char *line)
{
    pagePopup(tr(S_CARDS_NEW_TITLE), line);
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
        {IC_CLOSE, -1, T_BACK, 3, 30, false},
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

static const int SQUARE = BLOCK_SQUARE, BOARD = 6 * SQUARE + 3; // with its frame of two cells
// The board leaves room for the passage outside the door. When that's above or below there's none for the
// title.
static const struct { uint8_t x, y, buttonX; } BOARD_AT[] = {{10, 37, 166}, {39, 10, 10}, {37, 37, 10}, {10, 37, 166}}; // BlocksWay

void blocksCell(const Blocks &b, int x, int y, int *column, int *row)
{
    *column = constrain((x - BOARD_AT[b.way].x - 2) / SQUARE, 0, BLOCKS_SIDE - 1);
    *row = constrain((y - BOARD_AT[b.way].y - 2) / SQUARE, 0, BLOCKS_SIDE - 1);
}

static void drawBlock(int x, int y, const Block &k, bool smiling, bool down, bool framed, bool held = false)
{
    const int w = (k.across ? k.length : 1) * SQUARE - 1, h = (k.across ? 1 : k.length) * SQUARE - 1;
    PxFace f = pxKey(x, y, w, h, down && (smiling || !held), smiling || held ? PX_DARK : PX_LIGHT); // it changes colour when she has it
    if (smiling)
        pxStarFace(x + w / 2.0f, pxMid(y, h, f.d), f.ink); // the star that's her in "Matte" too
    for (int n = 0; !smiling && n < h - 8; n++) // the grain of the wood
        for (int m = 0; m < w - 6; m++)
            if (k.across ? n % 5 == 2 && (m + n * 3) % 13 < 9 : m % 5 == 2 && (n + m * 3) % 13 < 9)
                pxRect(x + 3 + m, y + 3 + n + f.d, 1, 1, f.ink);
    if (framed) // an outline in the gap around it and just inside, over none of the others
    {
        pxFrame(x - 1, y - 1, w + 2, h + 2, 2, 1, 2, pxInk());
        pxFrame(x, y, w, h, 2, 2, 1, f.ink);
    }
}

static void drawExitSign(int x, int y)
{
    pxRect(x, y, 24, 16, pxInk());
    pxTextMid(PX_LABEL, tr(S_BLOCKS_EXIT), x + 12.5f, y + 8, paper());
}

// Outside the door: his place there, dashed until the way is free. Then it's a button.
static void drawWayOut(int x, int y, BlocksWay way, bool free, bool on)
{
    static const PxIcon ARROW[] = {IC_FORWARD, IC_DOWN, IC_BACK, IC_UP};
    const bool across = way == WAY_RIGHT || way == WAY_LEFT;
    const int W = across ? 24 : SQUARE - 3, H = across ? SQUARE - 3 : 24;
    const uint8_t id = on ? T_SPOT_0 + SPOT_OUT : 0;
    if (free || (id && pxPressed == id))
    {
        PxFace f = pxButton(x, y, W, H, PX_DARK, id, true);
        pxIcon(ARROW[way], x + W / 2, pxMid(y, H, f.d), f.ink);
    }
    else
    {
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++)
            {
                const bool side = i == 0 || i == W - 1, end = j == 0 || j == H - 1;
                if (side != end && (i + j) / 2 % 2 == 0)
                    pxRect(x + i, y + j, 1, 1, pxInk());
            }
        pxStarFace(x + W / 2.0f, y + H / 2.0f, pxInk());
    }
    if (!on)
        return;
    const int left = way == WAY_LEFT ? 0 : across ? x - 2 : x - 4, right = way == WAY_RIGHT ? PX_N : across ? x + W + 2 : x + W + 4,
              top = way == WAY_UP ? 0 : across ? y - 4 : y - 2, bottom = way == WAY_DOWN ? PX_N : across ? y + H + 4 : y + H + 2;
    pxArea(left, top, right - left, bottom - top, id, true); // more than what's seen
}

void pageBlocks(const Blocks &b, int level, int chosen, int pressed, int shift, bool help)
{
    const uint8_t ink = pxInk();
    const Block &smiling = b.block[0];
    const BlocksWay way = b.way;
    const bool across = smiling.across, back = way == WAY_LEFT || way == WAY_UP;
    const int BOARD_X = BOARD_AT[way].x, BOARD_Y = BOARD_AT[way].y, BUTTON_X = BOARD_AT[way].buttonX, X = BOARD_X + 2, Y = BOARD_Y + 2;
    if (across)
        pxHeader(tr(S_APPS_BLOCKS), T_BACK);
    else
        pxBackButton(false);
    char text[24];
    snprintf(text, sizeof(text), tr(S_BLOCKS_LEVEL), level);
    if (way == WAY_DOWN) // in two lines, below the back button
    {
        char *number = strchr(text, ' ');
        *number++ = 0;
        pxTextMid(PX_LABEL, text, 21.5f, 50, ink);
        pxTextMid(PX_LABEL, number, 21.5f, 64, ink);
    }
    else
        pxText(PX_LABEL, text, 188, 28, ink, PX_RIGHT);
    pxBox(BOARD_X, BOARD_Y, BOARD, BOARD, ink, 2);
    pxRect(X, Y, BOARD - 4, BOARD - 4, paper());
    // The door, in the frame at the end of the smiling one's line, and the passage outside
    const int lineX = X + smiling.x * SQUARE, lineY = Y + smiling.y * SQUARE, doorX = back ? BOARD_X : BOARD_X + BOARD - 2,
              doorY = back ? BOARD_Y : BOARD_Y + BOARD - 2;
    if (across)
        pxRect(doorX, lineY + 1, 2, SQUARE - 3, paper());
    else
        pxRect(lineX + 1, doorY, SQUARE - 3, 2, paper());
    if (!help)
        pxArea(BOARD_X, BOARD_Y, BOARD, BOARD, T_SPOT_0 + SPOT_BOARD, true);
    for (int j = 0; j < BLOCKS_SIDE; j++)
        for (int i = 0; i < BLOCKS_SIDE; i++)
            pxRect(X + i * SQUARE + 11, Y + j * SQUARE + 11, 2, 2, ink);
    if (chosen >= 0) // rings: where it can go
    {
        const Block &k = b.block[chosen];
        int first, last;
        blockReach(b, chosen, &first, &last);
        for (int n = max(first, 0); n <= last && n < BLOCKS_SIDE; n++)
        {
            int at = k.across ? k.x : k.y;
            if (n >= at && n < at + k.length)
                continue;
            int x = X + (k.across ? n : k.x) * SQUARE + 6, y = Y + (k.across ? k.y : n) * SQUARE + 6;
            pxBox(x, y, 12, 12, ink, 2);
            pxBox(x + 2, y + 2, 8, 8, paper(), 1);
        }
    }
    const int start = (across ? smiling.x : smiling.y) * SQUARE + (pressed == 0 ? shift : 0), end = start + smiling.length * SQUARE;
    const bool out = blocksSolved(b) || start < 0 || end > BLOCKS_SIDE * SQUARE,
               free = !out && blocksWayOut(b);
    const bool stopped = !out && !free && pxPressed == T_SPOT_0 + SPOT_OUT; // those in the way show themselves
    auto draw = [&](int i) {
        const Block &k = b.block[i];
        const int along = i == pressed ? shift : 0;
        bool inTheWay = false;
        for (int n = back ? start / SQUARE - 1 : end / SQUARE; stopped && i && n >= 0 && n < BLOCKS_SIDE; n += back ? -1 : 1)
            inTheWay = inTheWay || blockAt(b, across ? n : smiling.x, across ? smiling.y : n) == i;
        drawBlock(X + k.x * SQUARE + (k.across ? along : 0), Y + k.y * SQUARE + (k.across ? 0 : along), k, i == 0,
                  i == chosen || inTheWay, i == pressed || inTheWay, i == chosen || i == pressed);
    };
    for (int i = out; i < b.count; i++)
        draw(i);
    const int WALL = 28, wallX = back ? doorX - WALL + 1 : doorX + 1, wallY = back ? doorY - WALL + 1 : doorY + 1;
    for (int side : {-2, SQUARE - 1})
        if (across)
            pxRect(wallX, lineY + side, WALL, 2, ink);
        else
            pxRect(lineX + side, wallY, 2, WALL, ink);
    const int outX = across ? (back ? BOARD_X - 26 : BOARD_X + BOARD + 2) : lineX + 1,
              outY = across ? lineY + 1 : back ? BOARD_Y - 26 : BOARD_Y + BOARD + 2;
    if (across)
        drawExitSign(outX, lineY - 20);
    else // beside it, where there's more room
        drawExitSign(smiling.x > 2 ? lineX - 28 : lineX + SQUARE + 3, outY + 4);
    if (out)
        draw(0); // on his way through
    else
        drawWayOut(outX, outY, way, free, !help);
    pxIconButton(BUTTON_X, 130, 24, 28, IC_UNDO, help ? 0 : T_SPOT_0 + SPOT_BLOCK_UNDO, PX_LIGHT, true);
    pxIconButton(BUTTON_X, 161, 24, 29, IC_RESTART, help ? 0 : T_SPOT_0 + SPOT_AGAIN, PX_LIGHT, true);
    if (!help)
        return;
    pxBox(14, 48, 172, 104, paper(), 5);
    pxBox(16, 50, 168, 100, ink, 4);
    pxBox(18, 52, 164, 96, paper(), 3);
    drawBlock(48, 60, {0, 0, 2, true}, true, false, false);
    pxIcon(IC_FORWARD, 107, 71, ink);
    drawExitSign(118, 62);
    pxText(PX_TITLE, tr(S_BLOCKS_HELP), 100, 103, ink, PX_CENTER);
    PxFace f = pxButton(22, 114, 156, 28, PX_DARK, T_SPOT_0 + SPOT_HELP_OK, true);
    pxTextMid(PX_TITLE, tr(S_BLOCKS_OKAY), 100, pxMid(114, 28, f.d), f.ink);
}

// ---- L5: "Fråga pappa" ---------------------------------------------------------------------------

static const struct
{
    Str text; // with its lines
    PxSprite face;
    bool small[LANG_COUNT]; // in small letters, or the thumbs would touch them
} ANSWERS[] = { // the yeses, the noes and then the rest (ask.h)
    {S_ANSWER_YES_1, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_2, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_3, SP_ASK_HEAD_LAUGH, {true, true}},
    {S_ANSWER_YES_4, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_5, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_6, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_YES_7, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_8, SP_ASK_HEAD_LAUGH, {true, false}},
    {S_ANSWER_YES_9, SP_ASK_HEAD_REFRESHED},
    {S_ANSWER_YES_10, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_11, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_12, SP_ASK_HEAD_REFRESHED},
    {S_ANSWER_YES_13, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_YES_14, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_15, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_16, SP_ASK_HEAD_SURPRISED},
    {S_ANSWER_YES_17, SP_ASK_HEAD_LAUGH, {true, true}},
    {S_ANSWER_YES_18, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_YES_19, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_20, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_21, SP_ASK_HEAD_REFRESHED},
    {S_ANSWER_YES_22, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_23, SP_ASK_HEAD_SURPRISED},
    {S_ANSWER_YES_24, SP_ASK_HEAD_NEUTRAL},
    {S_ANSWER_YES_25, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_26, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_YES_27, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_YES_28, SP_ASK_HEAD_EXCITED},
    {S_ANSWER_YES_29, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_YES_30, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_NO_1, SP_ASK_HEAD_ANGRY},
    {S_ANSWER_NO_2, SP_ASK_HEAD_ANGRY},
    {S_ANSWER_NO_3, SP_ASK_HEAD_NEUTRAL},
    {S_ANSWER_NO_4, SP_ASK_HEAD_TIRED},
    {S_ANSWER_NO_5, SP_ASK_HEAD_SHOCKED},
    {S_ANSWER_NO_6, SP_ASK_HEAD_NEUTRAL},
    {S_ANSWER_NO_7, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_NO_8, SP_ASK_HEAD_ANGRY, {true, false}},
    {S_ANSWER_NO_9, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_NO_10, SP_ASK_HEAD_NEUTRAL},
    {S_ANSWER_NO_11, SP_ASK_HEAD_TIRED},
    {S_ANSWER_NO_12, SP_ASK_HEAD_TIRED},
    {S_ANSWER_NO_13, SP_ASK_HEAD_SHOCKED},
    {S_ANSWER_NO_14, SP_ASK_HEAD_ANGRY},
    {S_ANSWER_NO_15, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_NO_16, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_NO_17, SP_ASK_HEAD_SHOCKED},
    {S_ANSWER_NO_18, SP_ASK_HEAD_ANGRY},
    {S_ANSWER_NO_19, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_NO_20, SP_ASK_HEAD_SHOCKED},
    {S_ANSWER_MAYBE_1, SP_ASK_HEAD_THINKING},
    {S_ANSWER_MAYBE_2, SP_ASK_HEAD_THINKING},
    {S_ANSWER_MAYBE_3, SP_ASK_HEAD_HAPPY},
    {S_ANSWER_MAYBE_4, SP_ASK_HEAD_SURPRISED},
    {S_ANSWER_MAYBE_5, SP_ASK_HEAD_THINKING},
    {S_ANSWER_MAYBE_6, SP_ASK_HEAD_REFRESHED},
    {S_ANSWER_MAYBE_7, SP_ASK_HEAD_TIRED},
    {S_ANSWER_MAYBE_8, SP_ASK_HEAD_THINKING},
    {S_ANSWER_MAYBE_9, SP_ASK_HEAD_NEUTRAL},
    {S_ANSWER_MAYBE_10, SP_ASK_HEAD_LAUGH},
    {S_ANSWER_MAYBE_11, SP_ASK_HEAD_SHOCKED},
};
static_assert(sizeof(ANSWERS) / sizeof(*ANSWERS) == ASK_ANSWERS, "ask.h says how many");

// What he says bulges with the glass. It's written flat first, on an empty page, and read back from there.
static const int BALL_X = 100, BALL_Y = 143, BALL_R = 47;
struct BallText
{
    static const int X = BALL_X - BALL_R, Y = BALL_Y - BALL_R, N = 2 * BALL_R;
    uint8_t rows[N][(N + 7) / 8];
    bool thin; // the small letters

    bool at(int x, int y) const
    {
        x -= X, y -= Y;
        return x >= 0 && y >= 0 && x < N && y < N && rows[y][x / 8] >> (x % 8) & 1;
    }
    void set(int x, int y) { rows[y - Y][(x - X) / 8] |= 1 << ((x - X) % 8); }
};

// In the largest letters that fit: a short word in twice the size of the titles. True: in the small ones.
static bool writeFlat(const char *text, bool small)
{
    const int CX = BALL_X, CY = BALL_Y, RADIUS = BALL_R, TEXT_Y = 137; // (clear of the hands)
    char line[4][24];
    int lines = 0, letters = 0;
    for (const char *s = text; *s && lines < 4; lines++)
    {
        int n = strcspn(s, "\n");
        snprintf(line[lines], sizeof(line[0]), "%.*s", n, s);
        s += n + (s[n] == '\n');
    }
    for (const char *s = text; *s; s++)
        letters += (*s & 0xC0) != 0x80; // (UTF-8)
    int w, h;
    pxTextSize(PX_TITLE, text, &w, &h); // half its width and height, then
    if (lines == 1 && letters <= 4 && hypotf(w, h) <= RADIUS - 6)
    {
        pxTextLarge(PX_TITLE, text, CX, TEXT_Y, 2, 0);
        return false;
    }
    for (PxFont f : {PX_TITLE, PX_LABEL})
    {
        const int cap = f == PX_TITLE ? 15 : 10, step = cap + 4;
        const float top = TEXT_Y - (cap + (lines - 1) * step) / 2.0f;
        bool fits = true;
        for (int i = 0; i < lines; i++)
        {
            const float up = fabsf(top + i * step - CY), down = fabsf(top + i * step + cap - CY);
            fits = fits && hypotf(pxTextWidth(f, line[i]) / 2.0f, max(up, down)) <= RADIUS - 5;
        }
        if (f == PX_TITLE && (small || !fits))
            continue;
        for (int i = 0; i < lines; i++)
            pxText(f, line[i], CX, (int)lrintf(top) + cap + i * step, 0, PX_CENTER);
        return f == PX_LABEL;
    }
    return false;
}

static void readFlat(BallText &t, const char *text, bool small) // before anything else is drawn
{
    const int X = BallText::X, Y = BallText::Y, N = BallText::N;
    t = {};
    pxRect(X, Y, N, N, 7);
    t.thin = writeFlat(text, small);
    for (int y = Y; y < Y + N; y++)
        for (int x = X; x < X + N; x++)
            if (!pxCanvas[y * PX_N + x])
                t.set(x, y);
    pxRect(X, Y, N, N, paper());
}

static void drawBulging(const BallText &flat)
{
    const int X = BallText::X, Y = BallText::Y, N = BallText::N, LENS_Y = BALL_Y - 3;
    // How much larger it is in the middle, and at the rim.
    const float middle = 1 / (flat.thin ? 1.3f : 1.4f), rim = 1 / (flat.thin ? .9f : .85f);
    const float more = (rim - middle) / (BALL_R * BALL_R);
    // In the panel's pixels: in whole cells the gaps in the letters would close.
    auto inkOf = [&](int x, int y) {
        uint16_t ink = 0;
        for (int k = 0; k < 9; k++)
        {
            static const float AT[3] = {.5f / 3, 1.5f / 3, 2.5f / 3};
            const float dx = x - BALL_X + AT[k % 3], dy = y - LENS_Y + AT[k / 3];
            const float from = middle + more * (dx * dx + dy * dy);
            ink |= flat.at((int)floorf(BALL_X + dx * from), (int)floorf(LENS_Y + dy * from)) << k;
        }
        return ink;
    };
    // The shine in the glass makes way for the letters.
    BallText near = {};
    for (int y = Y + 2; y < Y + N - 2; y++)
        for (int x = X + 2; x < X + N - 2; x++)
            for (int k = 0, ink = inkOf(x, y); k < 25 && ink; k++)
                near.set(x + k % 5 - 2, y + k / 5 - 2);
    const int SHINE_X = BALL_X - 15;
    bool cut = false;
    for (int y = Y; y < BALL_Y; y++)
        for (int x = X; x < SHINE_X; x++)
            cut = cut || (near.at(x, y) && !pxCanvas[y * PX_N + x]);
    for (int y = Y; y < Y + N; y++)
        for (int x = X; x < X + N; x++)
        {
            // (All of its long line, or what's left looks like part of a letter.)
            const float dx = x + .5f - BALL_X, dy = y + .5f - BALL_Y;
            const bool inside = dx * dx + dy * dy < (BALL_R - 3) * (BALL_R - 3);
            if (inside && (near.at(x, y) || (cut && x < SHINE_X && y < BALL_Y)))
                pxCanvas[y * PX_N + x] = pxFineCell(inkOf(x, y));
        }
}

// The night sky on the black page, with a full moon, and his robe in front of it.
static void drawSky()
{
    pxSpriteInPlace(SP_ASK_SKY);
    // Dusk, in dots, that fades to black halfway down. The moon, the stars and the frame keep a
    // black edge.
    const float DUSK = .25f, FROM = 45, TO = 125;
    static const uint8_t ORDER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int EDGE = 5, DOT = 1; // (a gray, until all of them are in place)
    auto lit = [](int x, int y) { return pxCanvas[y * PX_N + x] == 7; };
    for (int y = EDGE; y < TO; y++)
    {
        const float light = DUSK * fminf(1, (TO - y) / (TO - FROM));
        for (int x = EDGE; x < PX_N - EDGE; x++)
            if ((ORDER[y % 4][x % 4] + .5f) / 16 < light && !lit(x, y) && !lit(x - 1, y) && !lit(x + 1, y) && !lit(x, y - 1) && !lit(x, y + 1))
                pxCanvas[y * PX_N + x] = DOT;
    }
    for (int i = 0; i < (int)TO * PX_N; i++)
        if (pxCanvas[i] == DOT)
            pxCanvas[i] = 7;
    pxSpriteInPlace(SP_ASK_ROBE);
}

void pageAsk(int answer, int turn, bool again)
{
    static const PxSprite SWIRL[ASK_TURNS] = {SP_ASK_BALL_DARK_0, SP_ASK_BALL_DARK_1, SP_ASK_BALL_DARK_2};
    const bool thinking = answer == ASK_THINKING, answered = answer >= 0;
    const bool pressed = answered && pxPressed == T_SPOT_0, says = !thinking && !pressed;
    BallText text;
    if (says)
        readFlat(text, tr(answered ? ANSWERS[answer].text : S_ASK_IDLE), answered && ANSWERS[answer].small[language]);
    drawSky();
    pxSpriteInPlace(thinking ? SP_ASK_HEAD_THINKING : answered ? ANSWERS[answer].face : SP_ASK_HEAD_NEUTRAL);
    pxSpriteInPlace(SP_ASK_HAT);
    pxSpriteInPlace(thinking || pressed ? SWIRL[turn % ASK_TURNS] : SP_ASK_BALL_LIGHT);
    if (says)
        drawBulging(text);
    pxSpriteInPlace(SP_ASK_HANDS);
    if (answered && askKind(answer) == ASK_KIND_YES)
        pxSpriteInPlace(SP_ASK_STARS);
    if (again)
    {
        const bool english = language != LANG_SV;
        pxSpriteInPlace(english ? SP_ASK_BUBBLE_EN : SP_ASK_BUBBLE_SV);
        const float middle = english ? 167.5f : 168;
        pxTextMid(PX_LABEL, tr(S_ASK_AGAIN_1), middle, 61.5f, 0);
        pxTextMid(PX_LABEL, tr(S_ASK_AGAIN_2), middle, 72.5f, 0);
    }
    if (answered)
        pxArea(48, 91, 104, 104, T_SPOT_0, true);
    pxBackButton(true);
}

void pageAskShaking(int step, int side, int turn)
{
    static const int LEAN = 5; // of the head and the hat
    static const PxSprite BALL[][ASK_TURNS] = {{SP_ASK_GROW_1_0, SP_ASK_GROW_1_1, SP_ASK_GROW_1_2},
                                               {SP_ASK_GROW_2_0, SP_ASK_GROW_2_1, SP_ASK_GROW_2_2},
                                               {SP_ASK_GROW_3_0, SP_ASK_GROW_3_1, SP_ASK_GROW_3_2},
                                               {SP_ASK_GROW_4_0, SP_ASK_GROW_4_1, SP_ASK_GROW_4_2},
                                               {SP_ASK_GROW_5_0, SP_ASK_GROW_5_1, SP_ASK_GROW_5_2},
                                               {SP_ASK_BALL_DARK_0, SP_ASK_BALL_DARK_1, SP_ASK_BALL_DARK_2}};
    static const PxSprite SPARKS[][2] = {{SP_ASK_SPARKS_2_LEFT, SP_ASK_SPARKS_2_RIGHT},
                                         {SP_ASK_SPARKS_3_LEFT, SP_ASK_SPARKS_3_RIGHT},
                                         {SP_ASK_SPARKS_4_LEFT, SP_ASK_SPARKS_4_RIGHT},
                                         {SP_ASK_SPARKS_5_LEFT, SP_ASK_SPARKS_5_RIGHT},
                                         {SP_ASK_SPARKS_6_LEFT, SP_ASK_SPARKS_6_RIGHT}};
    const bool right = side > 0;
    drawSky();
    pxSpriteAside(step < 4 ? SP_ASK_HEAD_SURPRISED : SP_ASK_HEAD_SHOCKED, right ? LEAN : -LEAN, 0);
    pxSpriteAside(SP_ASK_HAT, right ? LEAN : -LEAN, step < 4 ? 0 : -1);
    pxSpriteInPlace(right ? SP_ASK_SWISH_LEFT : SP_ASK_SWISH_RIGHT); // where it came from
    pxSpriteInPlace(SP_ASK_BALL_LIGHT);
    pxSpriteInPlace(BALL[step - 1][turn % ASK_TURNS]);
    pxSpriteInPlace(SP_ASK_HANDS);
    if (step > 1)
        pxSpriteInPlace(SPARKS[step - 2][right]);
    pxBackButton(true);
}

// ---- Well done! ----------------------------------------------------------------------------------

void pageWon(PxSprite head, const char *shout, const char *small, int stars)
{
    drawConfetti();
    pxSprite(head, 100 - pxSpriteWidth(head) / 2, 108 - pxSpriteHeight(head)); // on the sign
    pxBurst(172, 34, 103);
    pxText(PX_TITLE, shout, 100, 129, pxInk(), PX_CENTER);
    const int before = stars ? 3 * 13 + 4 : 0, x = 100 - (before + pxTextWidth(PX_LABEL, small)) / 2;
    pxRect(x - 2, 142, before + pxTextWidth(PX_LABEL, small) + 4, 15, paper()); // no confetti behind it
    for (int k = 0; k < 3 && stars; k++)
        if (k < stars)
            pxSprite(SP_MATHS_POINT_STAR, x + k * 13, 143, pxInk());
        else
            pxRect(x + k * 13 + 4, 148, 3, 3, pxInk());
    pxText(PX_LABEL, small, x + before, 153, pxInk());
    PxFace f = pxButton(10, 161, 180, 29, PX_DARK, T_SPOT_0);
    pxTextMid(PX_TITLE, tr(S_GAMES_GO_ON), 100, pxMid(161, 29, f.d), f.ink);
}

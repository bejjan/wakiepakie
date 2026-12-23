#include "games.h"

#include "characters.h"
#include "game_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "shake.h"
#include "touch_catch.h"

#include <Preferences.h>

static const unsigned long WON_AFTER_MS = 900;     // the finished board is seen first
static const unsigned long FINISH_EVERY_MS = 450;  // the last cards go up by themselves

static unsigned long wonAt = 0;    // when to say so; 0: not won
static unsigned long finishAt = 0; // when the next card goes up; 0: none does

static unsigned long later(unsigned long ms)
{
    return max(1UL, millis() + ms);
}

static bool due(unsigned long at)
{
    return at && (long)(millis() - at) >= 0;
}

// ---- "Klä på" ------------------------------------------------------------------------------------

static DressPage dressed = {CHAR_DAD, FACE_HAPPY, {0, 0, 0, 0, 0}};
static bool dressChanged = false;

static void changeClothes(int slot, int step)
{
    uint8_t &worn = dressed.worn[slot];
    worn = (worn + SLOT_CHOICES[slot] + step) % SLOT_CHOICES[slot];
    if (slot == SLOT_LEGS && dressed.worn[SLOT_TOP] == WORN_OVERALL)
        dressed.worn[SLOT_TOP] = 0; // it would hide them
    dressed.face = FACE_HAPPY;
    dressChanged = true;
}

static void throwDice()
{
    do
        for (int i = 0; i < SLOT_COUNT; i++)
            dressed.worn[i] = random(SLOT_CHOICES[i]);
    while (!dressed.worn[SLOT_TOP] && !dressed.worn[SLOT_LEGS]);
    dressed.face = random(2) ? FACE_LAUGH : FACE_EXCITED;
    dressChanged = true;
}

static void dressTap(int spot)
{
    if (spot == SPOT_DRESS_DICE)
        throwDice();
    else if (spot == SPOT_DRESS_FACE)
    {
        dressed.character = (dressed.character + 1) % CHARACTER_COUNT;
        dressChanged = true;
    }
    else if (spot >= SPOT_DRESS_NEXT)
        changeClothes(spot - SPOT_DRESS_NEXT, 1);
    else
        changeClothes(spot, -1);
}

// ---- Memory --------------------------------------------------------------------------------------

static MemoryPage memory;
static int memoryTries = 0;
static bool memoryReady = false;

template <typename T> static void shuffle(T *list, int n)
{
    for (int i = n - 1; i > 0; i--)
    {
        int k = random(i + 1);
        T t = list[i];
        list[i] = list[k], list[k] = t;
    }
}

static void newMemory()
{
    uint8_t faces[MEMORY_FACES];
    for (int i = 0; i < MEMORY_FACES; i++)
        faces[i] = i;
    shuffle(faces, MEMORY_FACES);
    for (int i = 0; i < MEMORY_CARDS; i++)
    {
        memory.face[i] = faces[i / 2];
        memory.card[i] = CARD_DOWN;
    }
    shuffle(memory.face, MEMORY_CARDS);
    memory.found = memoryTries = 0;
    memoryReady = true;
}

static void memoryTap(int card)
{
    if (memory.card[card] == CARD_FOUND)
        return;
    int chosen[2], n = 0;
    for (int i = 0; i < MEMORY_CARDS; i++)
        if (memory.card[i] == CARD_CHOSEN)
            chosen[n++] = i;
    bool wasUp = memory.card[card] == CARD_CHOSEN;
    if (n == 2) // they didn't match, and she has looked at them for as long as she liked
    {
        memory.card[chosen[0]] = memory.card[chosen[1]] = CARD_DOWN;
        n = 0;
    }
    if (wasUp)
        return;
    memory.card[card] = CARD_CHOSEN;
    if (!n)
        return;
    memoryTries++;
    if (memory.face[card] != memory.face[chosen[0]])
        return;
    memory.card[card] = memory.card[chosen[0]] = CARD_FOUND;
    if (++memory.found == MEMORY_PAIRS)
        wonAt = later(WON_AFTER_MS);
}

// ---- "Patiens" -----------------------------------------------------------------------------------

static Solitaire cards;
static bool cardsReady = false, cardsChanged = false;
static SolMove tip;
static bool tipMove = false, tipStock = false;
static SolitaireAsk ask = ASK_NOTHING;

static void newDeal()
{
    static int deal = random(SOL_DEALS);
    deal = (deal + 1 + random(SOL_DEALS - 1)) % SOL_DEALS; // not the same again
    solDeal(cards, deal);
    cardsReady = cardsChanged = true;
    tipMove = tipStock = false;
    ask = ASK_NOTHING;
    finishAt = 0;
}

static void finishIfOpen()
{
    finishAt = solOpen(cards) && !solWon(cards) ? later(FINISH_EVERY_MS) : 0;
}

static void cardsMoved()
{
    cardsChanged = true;
    finishIfOpen();
    if (solWon(cards))
        wonAt = later(WON_AFTER_MS);
}

static bool place(int from, int card)
{
    SolMove m;
    if (!solPlace(cards, from, card, &m))
        return false;
    solDo(cards, m);
    return true;
}

static void tableTap()
{
    int card, strip, at = solitaireAt(cards, tapX / 3, tapY / 3, &card, &strip);
    // The framed card goes where the frame is.
    bool tipped = tipMove && tip.from == at && (at == SOL_TURNED || card >= tip.card), moved = false;
    tipMove = tipStock = false;
    if (tipped)
        solDo(cards, tip), moved = true;
    else if (at == SOL_STOCK)
        moved = solTurn(cards);
    else if (at >= SOL_SUIT)
        moved = solTakeDown(cards, at - SOL_SUIT);
    else if (at == SOL_TURNED)
        moved = place(at, 0);
    else if (at >= 0)
    {
        moved = place(at, card);
        // Too narrow a strip for a finger: it's the pile that was tapped, not one of its cards.
        const int FINGER = 12;
        if (!moved && strip < FINGER)
            moved = place(at, cards.pile[at].count - 1) || place(at, cards.pile[at].hidden);
    }
    if (moved)
        cardsMoved();
}

static void cardsTap(int spot)
{
    switch (spot)
    {
    case SPOT_TABLE:
        tableTap();
        break;
    case SPOT_UNDO:
        finishAt = 0;
        tipMove = tipStock = false;
        cardsChanged = solUndo(cards) || cardsChanged;
        break;
    case SPOT_TIP:
        tipMove = solHint(cards, &tip);
        if (!tipMove && solStuck(cards))
            ask = ASK_STUCK;
        tipStock = !tipMove && !ask;
        break;
    case SPOT_NEW:
        if (cards.moveCount)
            tipMove = tipStock = false, ask = ASK_NEW;
        else
            newDeal();
        break;
    case SPOT_NO:
        ask = ASK_NOTHING;
        finishIfOpen();
        break;
    case SPOT_YES:
        newDeal();
        break;
    }
}

// ---- "Klossar" -----------------------------------------------------------------------------------

static Blocks blocks;
static uint8_t level = 0;      // the one to play next, from 0
static uint8_t boardLevel = 0; // the one on the board
static bool blocksReady = false, levelChanged = false;
static int chosen = -1;

static void newBoard()
{
    boardLevel = level;
    blocksStart(blocks, level);
    chosen = -1;
    blocksReady = true;
}

static void blocksTap(int spot)
{
    if (spot == SPOT_AGAIN)
        newBoard();
    else if (spot == SPOT_BLOCK_UNDO)
    {
        if (blocksUndo(blocks))
            chosen = -1;
    }
    else
    {
        int x, y;
        blocksCell(tapX / 3, tapY / 3, &x, &y);
        if (chosen >= 0 && blockSlide(blocks, chosen, x, y))
        {
            chosen = -1;
            if (blocksSolved(blocks))
            {
                level = (level + 1) % blocksLevels();
                levelChanged = true;
                wonAt = later(WON_AFTER_MS);
            }
            return;
        }
        int at = blockAt(blocks, x, y);
        chosen = at == chosen ? -1 : at;
    }
}

// ---- Won -----------------------------------------------------------------------------------------

static ScreenId wonGame = SCR_MEMORY;

static void drawWon()
{
    char small[40], button[24];
    if (wonGame == SCR_MEMORY)
    {
        snprintf(small, sizeof(small), tr(S_MEMORY_TRIES), memoryTries);
        pageWon(SP_GAME_WON_MOA_LAUGH, tr(S_MEMORY_WON), small, tr(S_GAMES_AGAIN));
    }
    else if (wonGame == SCR_SOLITAIRE)
        pageWon(SP_GAME_WON_DAD_EXCITED, tr(S_CARDS_WON), tr(S_CARDS_ALL), tr(S_CARDS_NEW));
    else
    {
        snprintf(small, sizeof(small), tr(S_BLOCKS_DONE), boardLevel + 1);
        snprintf(button, sizeof(button), tr(S_BLOCKS_LEVEL), level + 1);
        pageWon(SP_GAME_WON_DAD_LAUGH, tr(S_BLOCKS_WON), small, button);
    }
}

// ---- Their screens -------------------------------------------------------------------------------

bool gameScreen(ScreenId s)
{
    return s >= SCR_DRESS && s <= SCR_GAME_WON;
}

void drawAppsPage(bool full)
{
    if (!pxBeginPlain())
        return;
    pageApps();
    pxShow(full);
}

void drawGame(bool full)
{
    if (!pxBeginPlain())
        return;
    if (screen == SCR_DRESS)
        pageDress(dressed);
    else if (screen == SCR_MEMORY)
    {
        if (!memoryReady)
            newMemory();
        pageMemory(memory);
    }
    else if (screen == SCR_SOLITAIRE)
    {
        if (!cardsReady)
            newDeal();
        pageSolitaire({&cards, tipMove ? &tip : nullptr, tipStock, ask});
    }
    else if (screen == SCR_BLOCKS)
    {
        if (!blocksReady)
            newBoard();
        pageBlocks(blocks, boardLevel + 1, chosen);
    }
    else
        drawWon();
    pxShow(full);
}

// As it was left, or a new round if that one was won.
static void openGame(ScreenId s)
{
    wonAt = finishAt = 0;
    if (s == SCR_MEMORY && memory.found == MEMORY_PAIRS)
        newMemory();
    else if (s == SCR_SOLITAIRE)
    {
        tipMove = tipStock = false;
        ask = ASK_NOTHING;
        if (!cardsReady || solWon(cards))
            newDeal();
        finishIfOpen();
    }
    else if (s == SCR_BLOCKS)
    {
        chosen = -1;
        if (blocksReady && blocksSolved(blocks))
            newBoard();
    }
    goTo(s, true);
}

void appsTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        goTo(homeScreen());
        return;
    }
    switch (id - T_SPOT_0)
    {
    case APP_ALARM: openAlarms(); break;
    case APP_TIMER: openTimer(); break;
    case APP_WEATHER: openWeather(); break;
    case APP_MUSIC: goTo(SCR_MUSIC); break;
    case APP_DRESS: openGame(SCR_DRESS); break;
    case APP_MEMORY: openGame(SCR_MEMORY); break;
    case APP_SOLITAIRE: openGame(SCR_SOLITAIRE); break;
    case APP_BLOCKS: openGame(SCR_BLOCKS); break;
    case APP_SETTINGS: goTo(SCR_SETTINGS); break;
    }
}

void gameTarget(uint8_t id)
{
    int spot = id - T_SPOT_0;
    if (id == T_BACK)
    {
        goTo(SCR_APPS);
        return;
    }
    if (screen == SCR_GAME_WON)
    {
        openGame(wonGame);
        return;
    }
    if (wonAt) // it's over: only looked at
        return;
    if (screen == SCR_DRESS)
        dressTap(spot);
    else if (screen == SCR_MEMORY)
        memoryTap(spot);
    else if (screen == SCR_SOLITAIRE)
        cardsTap(spot);
    else
        blocksTap(spot);
    drawScreen(false);
    if (wonAt)
        wonAt = later(WON_AFTER_MS); // from when it can be seen
}

bool gameTakes(uint8_t id)
{
    int spot = id - T_SPOT_0;
    return (screen == SCR_DRESS && spot >= 0 && spot < SPOT_DRESS_DICE) ||
           (screen == SCR_SOLITAIRE && (spot == SPOT_TABLE || spot == SPOT_UNDO)) ||
           (screen == SCR_BLOCKS && spot == SPOT_BLOCK_UNDO);
}

void gamesTick()
{
    // Shaking the clock throws the dice, if shaking does anything at all.
    static bool watching = false;
    bool watch = screen == SCR_DRESS && shakeSnooze;
    if (watch != watching)
    {
        watching = watch;
        shakeWatch(watch);
        if (watch)
            shakeTake(); // an old one
    }
    if (watch && shakeTake())
    {
        lastInteraction = millis();
        throwDice();
        TouchCatch keep;
        drawScreen(false);
    }

    if (!gameScreen(screen) || screen == SCR_GAME_WON)
        wonAt = finishAt = 0;
    if (due(wonAt))
    {
        wonAt = 0;
        wonGame = screen;
        goTo(SCR_GAME_WON, true);
    }
    else if (due(finishAt) && !ask)
    {
        lastInteraction = millis();
        finishAt = later(FINISH_EVERY_MS);
        if (!solFinish(cards))
        {
            finishAt = 0;
            return;
        }
        cardsChanged = true;
        bool won = solWon(cards);
        if (won)
            finishAt = 0;
        else
            pxMoreSoon();
        TouchCatch keep;
        drawScreen(false);
        if (won)
            wonAt = later(WON_AFTER_MS);
    }
}

// ---- Saving --------------------------------------------------------------------------------------

static const char *const STORE = "wakiegames"; // (factoryReset() clears it)

void gamesLoad()
{
    Preferences p;
    if (!p.begin(STORE, true))
        return; // nothing yet
    uint8_t saved[SOL_BYTES];
    if (p.isKey("dress") && p.getBytesLength("dress") == 1 + SLOT_COUNT)
    {
        p.getBytes("dress", saved, 1 + SLOT_COUNT);
        dressed.character = saved[0] % CHARACTER_COUNT;
        for (int i = 0; i < SLOT_COUNT; i++)
            dressed.worn[i] = saved[1 + i] % SLOT_CHOICES[i];
    }
    level = p.getUChar("level", 0) % blocksLevels();
    size_t size = p.isKey("cards") ? p.getBytesLength("cards") : 0;
    if (size && size <= sizeof(saved))
        cardsReady = solUnpack(cards, saved, p.getBytes("cards", saved, sizeof(saved)));
    p.end();
}

void gameLeft()
{
    if (!dressChanged && !levelChanged && !cardsChanged)
        return;
    Preferences p;
    if (!p.begin(STORE, false))
    {
        Serial.println("The games couldn't be saved");
        return;
    }
    uint8_t saved[SOL_BYTES];
    if (dressChanged)
    {
        saved[0] = dressed.character;
        memcpy(saved + 1, dressed.worn, SLOT_COUNT);
        p.putBytes("dress", saved, 1 + SLOT_COUNT);
    }
    if (levelChanged)
        p.putUChar("level", level);
    if (cardsChanged)
        p.putBytes("cards", saved, solPack(cards, saved));
    dressChanged = levelChanged = cardsChanged = false;
    p.end();
}

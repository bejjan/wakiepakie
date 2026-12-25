#include "games.h"

#include "characters.h"
#include "cheer.h"
#include "level_map.h"
#include "game_pages.h"
#include "maths_game.h"
#include "memory_game.h"
#include "ask_game.h"
#include "pixel_panel.h"
#include "rita_game.h"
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

// Set by a tap that moves something: it's drawn halfway first (that takes about a quarter of a second,
// so there's just the one), unless the next tap is waiting already.
static bool halfway = false;

static void drawHalfway()
{
    if (halfway && !drawsHeld && !tapsWaiting())
    {
        pxMoreSoon();
        drawScreen(false);
        pxHeld();
    }
    halfway = false;
}

// ---- "Klä på" ------------------------------------------------------------------------------------

static DressPage dressed = {CHAR_DAD, FACE_HAPPY, {}};
static bool dressChanged = false;

static void throwDice()
{
    outfitDice(dressed.outfit, [](long n) -> long { return random(n); });
    dressed.face = random(2) ? FACE_LAUGH : FACE_EXCITED;
    dressChanged = true;
}

static void dressTap(int spot)
{
    const int at = spot == SPOT_WARDROBE ? wardrobeAt(tapX / 3, tapY / 3) : GARMENTS_THERE;
    if (spot >= SPOT_DRESS_FACE)
        dressed.character = spot - SPOT_DRESS_FACE;
    else if (at == GARMENTS_THERE)
        throwDice();
    else
    {
        outfitTap(dressed.outfit, WARDROBE[at].slot, WARDROBE[at].worn);
        dressed.face = FACE_HAPPY;
    }
    dressChanged = true;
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

// What's outlined while the finger is on the table: the card it's on or, once that has moved, the
// card where it is now. So a card that stays where it is answers, too.
static int pressedAt = -1, pressedCard = 0;
static int fromX = 0, fromY = 0; // where it was

static void moveCard(const SolMove &m)
{
    solitairePlace(cards, m.from, m.card, &fromX, &fromY);
    halfway = true;
    pressedAt = m.to;
    pressedCard = m.to < SOL_PILES ? cards.pile[m.to].count : 0;
    solDo(cards, m);
}

static bool place(int from, int card)
{
    SolMove m;
    if (!solPlace(cards, from, card, &m))
        return false;
    moveCard(m);
    return true;
}

static bool takeDown(int suit)
{
    int card = suit * 13 + cards.up[suit] - 1;
    solitairePlace(cards, SOL_SUIT + suit, 0, &fromX, &fromY);
    if (!solTakeDown(cards, suit))
        return false;
    halfway = true;
    for (int i = 0; i < SOL_PILES; i++)
    {
        const SolPile &p = cards.pile[i];
        if (p.count && p.cards[p.count - 1] == card)
            pressedAt = i, pressedCard = p.count - 1;
    }
    return true;
}

static void tableTap()
{
    int card, strip, at = solitaireAt(cards, tapX / 3, tapY / 3, &card, &strip);
    // The framed card goes where the frame is.
    bool tipped = tipMove && tip.from == at && (at == SOL_TURNED || card >= tip.card), moved = false;
    tipMove = tipStock = false;
    bool empty = at == SOL_STOCK    ? !cards.stockCount && !cards.turnedCount
                 : at == SOL_TURNED ? !cards.turnedCount
                                    : at >= SOL_SUIT && !cards.up[at - SOL_SUIT];
    pressedAt = empty ? -1 : at, pressedCard = card;
    if (tipped)
        moveCard(tip), moved = true;
    else if (at == SOL_STOCK)
        moved = solTurn(cards);
    else if (at >= SOL_SUIT)
        moved = takeDown(at - SOL_SUIT);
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
static uint8_t level = 0;      // the one she's at on the map, from 0
static uint8_t stars[BLOCKS_LEVELS] = {}; // 1 to 3 for those she has solved
static int world = 0;          // the map that's shown
static uint8_t boardLevel = 0; // the one on the board
static bool blocksReady = false, levelChanged = false;
static bool blocksHelped = false, helpChanged = false; // what it's about has been shown, once
static int chosen = -1;
static int pressedBlock = -1; // under the finger, or the one that slid there
static int slidFrom = 0;      // its x or y before
static bool draggable = false; // the finger that pressed it is still down
static bool dragged = false;   // and has moved it
static int dragX, dragY;       // where the finger came down
static int dragBy = 0;         // so far, in cells along its line

static void newBoard()
{
    boardLevel = level;
    blocksStart(blocks, level);
    chosen = -1;
    blocksReady = true;
}

static int blockAlong(int block) // where it is on its line
{
    const Block &b = blocks.block[block];
    return b.across ? b.x : b.y;
}

static void slid() // that may have been the last one
{
    chosen = -1;
    gameSound(blocksSolved(blocks) ? SOUND_OUT : SOUND_DROP);
    if (!blocksSolved(blocks))
        return;
    stars[boardLevel] = max((int)stars[boardLevel], blocksStars(boardLevel, blocksMoves(blocks)));
    level = min(boardLevel + 1, BLOCKS_LEVELS - 1);
    levelChanged = true;
    wonAt = later(WON_AFTER_MS);
}

// The pressed block follows the finger, and stops at what's in its way.
static bool dragFollow()
{
    static const int START = 5, STEP = 3; // cells: less than that is a finger that isn't quite still
    const Block &b = blocks.block[pressedBlock];
    uint16_t x, y;
    fingerAt(&x, &y);
    int first, last, by = b.across ? (x - dragX) / 3 : (y - dragY) / 3;
    if (!dragged && abs(by) < START)
        return false;
    blockReach(blocks, pressedBlock, &first, &last);
    by = constrain(by, (first - blockAlong(pressedBlock)) * BLOCK_SQUARE,
                   (last + 1 - b.length - blockAlong(pressedBlock)) * BLOCK_SQUARE);
    if (dragged ? abs(by - dragBy) < STEP : !by)
        return false;
    if (lroundf((float)by / BLOCK_SQUARE) != lroundf((float)dragBy / BLOCK_SQUARE))
        gameSound(SOUND_NOTCH);
    dragged = true;
    dragBy = by;
    return true;
}

static void dragEnd()
{
    draggable = dragged = false;
    dragBy = 0;
}

// The finger has lifted: on to the nearest square. follow: where it lifted (unless it's back already,
// somewhere else).
static void dragDrop(bool follow)
{
    if (dragged)
    {
        if (follow)
            dragFollow();
        const Block &b = blocks.block[pressedBlock];
        const int by = lroundf((float)dragBy / BLOCK_SQUARE), to = blockAlong(pressedBlock) + by + (by > 0 ? b.length - 1 : 0);
        if (by)
            blockSlide(blocks, pressedBlock, b.across ? to : b.x, b.across ? b.y : to);
        chosen = -1;
        if (by)
            slid();
    }
    dragEnd();
}

static void dragTick()
{
    if (!draggable)
        return;
    if (screen != SCR_BLOCKS)
        dragEnd();
    else if (touchIsDown())
    {
        if (dragFollow())
        {
            lastInteraction = millis();
            pxMoreSoon();
            drawScreen(false);
        }
    }
    else if (!dragged)
        draggable = false;
    else
    {
        dragDrop(true);
        pxPressed = 0; // it lets go at once
        drawScreen(false);
        if (wonAt)
            wonAt = later(WON_AFTER_MS);
    }
}

static void drawMap()
{
    char button[24];
    snprintf(button, sizeof(button), tr(S_BLOCKS_LEVEL), level + 1);
    int total = 0;
    for (uint8_t n : stars)
        total += n;
    const int first = world * BLOCKS_IN_WORLD, open = blocksOpen(stars);
    LevelMap m = {tr((Str)(S_BLOCKS_WORLD_1 + world)), total, first + 1, BLOCKS_IN_WORLD,
                  level / BLOCKS_IN_WORLD == world ? level - first : -1, false, world, world > 0,
                  first + BLOCKS_IN_WORLD < open, button, {}};
    for (int i = 0; i < BLOCKS_IN_WORLD; i++)
        m.node[i] = {first + i < open, stars[first + i] > 0, (uint8_t)((1 << stars[first + i]) - 1)};
    pageMap(m);
}

static void openMap()
{
    world = level / BLOCKS_IN_WORLD;
    goTo(SCR_BLOCKS_MAP);
}

static void playLevel() // the one she's at
{
    if (!blocksReady || boardLevel != level || blocksSolved(blocks)) // or it's as she left it
        newBoard();
    chosen = -1;
    goTo(SCR_BLOCKS);
}

static void mapTap(int spot)
{
    const int at = world * BLOCKS_IN_WORLD + spot;
    if (spot == SPOT_MAP_BEFORE || spot == SPOT_MAP_AFTER)
        world = constrain(world + (spot == SPOT_MAP_AFTER ? 1 : -1), 0, BLOCKS_WORLDS - 1);
    else if (spot < BLOCKS_IN_WORLD && at != level) // she goes there first; a second tap, or the button, plays it
        level = at, levelChanged = true;
    else
    {
        playLevel();
        return;
    }
    drawScreen(false);
}

static void blocksTap(int spot)
{
    dragDrop(false);
    if (wonAt)
        return;
    if (spot == SPOT_AGAIN)
        newBoard();
    else if (spot == SPOT_HELP_OK)
        blocksHelped = helpChanged = true;
    else if (spot == SPOT_BLOCK_UNDO)
    {
        if (blocksUndo(blocks))
            chosen = -1;
    }
    else
    {
        int x = BLOCKS_SIDE, y = blocks.block[0].y; // outside the door
        if (spot == SPOT_OUT)
        {
            if (!blocksWayOut(blocks))
            {
                gameSound(SOUND_STUCK);
                return; // (the page shows what's in the way)
            }
            chosen = 0;
        }
        else
            blocksCell(tapX / 3, tapY / 3, &x, &y);
        pressedBlock = blockAt(blocks, x, y);
        if (chosen >= 0)
            slidFrom = blockAlong(chosen);
        if (chosen >= 0 && blockSlide(blocks, chosen, x, y))
        {
            halfway = true;
            pressedBlock = chosen;
            slid();
            return;
        }
        chosen = pressedBlock == chosen ? -1 : pressedBlock;
        int first = 0, last = 0;
        if (pressedBlock >= 0)
            blockReach(blocks, pressedBlock, &first, &last);
        gameSound(pressedBlock >= 0 && last - first >= blocks.block[pressedBlock].length ? SOUND_PICK : SOUND_STUCK);
        draggable = spot == SPOT_BOARD && pressedBlock >= 0;
        dragX = tapX, dragY = tapY;
    }
}

// ---- Won -----------------------------------------------------------------------------------------

static ScreenId wonGame = SCR_SOLITAIRE;

static bool sameWorld() // the next level is on the same map, and there is one
{
    return level != boardLevel && level / BLOCKS_IN_WORLD == boardLevel / BLOCKS_IN_WORLD;
}

static void drawWon()
{
    char small[40], button[24];
    if (wonGame == SCR_SOLITAIRE)
        pageWon(SP_GAME_WON_DAD_EXCITED, tr(S_CARDS_WON), tr(S_CARDS_ALL), tr(S_CARDS_NEW));
    else
    {
        const int moves = blocksMoves(blocks), fewest = blocksFewest(boardLevel);
        snprintf(small, sizeof(small), tr(moves > fewest ? S_BLOCKS_MOVES_OF : S_BLOCKS_MOVES), moves, fewest);
        if (sameWorld())
            snprintf(button, sizeof(button), tr(S_BLOCKS_LEVEL), level + 1);
        else // on to the next map
            snprintf(button, sizeof(button), "%s", tr((Str)(S_BLOCKS_WORLD_1 + level / BLOCKS_IN_WORLD)));
        pageWon(SP_GAME_WON_DAD_LAUGH, tr(S_BLOCKS_WON), small, button, blocksStars(boardLevel, moves));
    }
}

// ---- Their screens -------------------------------------------------------------------------------

bool gameScreen(ScreenId s)
{
    return s >= SCR_DRESS && s <= SCR_GAME_WON;
}

void drawAppsPage(bool full)
{
    // While a button is pressed the window stays as it is: only black and white can change quickly.
    static WeatherCond weather = COND_NONE;
    if (!pxPressed)
        weather = weatherCondition();
    if (!pxBeginWallpaper())
        return;
    pageApps(weather);
    pxShow(full);
}

static GameTitle title = TITLE_MEMORY; // whose title screen it is

static bool cardsGoingOn() { return cardsReady && cards.moveCount && !solWon(cards); }

static void drawTitle(bool full)
{
    static const Str LINE[] = {S_TITLE_MEMORY, S_TITLE_SOLITAIRE, S_TITLE_BLOCKS, S_TITLE_MATHS};
    const bool goingOn = title == TITLE_SOLITAIRE && cardsGoingOn();
    char button[24];
    const char *more = goingOn ? tr(S_TITLE_NEW_DEAL) : nullptr;
    if (title == TITLE_BLOCKS || title == TITLE_MATHS)
    {
        snprintf(button, sizeof(button), tr(S_BLOCKS_LEVEL), title == TITLE_BLOCKS ? level + 1 : mathsLevel());
        more = button;
    }
    if (!pxBeginGameTitle(title, language != LANG_SV))
        return;
    pageGameTitle(tr(goingOn ? S_TITLE_GO_ON : LINE[title]), more);
    pxShow(full);
}

void drawGame(bool full)
{
    if (screen == SCR_GAME_TITLE)
    {
        drawTitle(full);
        return;
    }
    if (mathsScreen(screen))
    {
        drawMaths(full);
        return;
    }
    if (ritaScreen(screen))
    {
        drawRita(full);
        return;
    }
    if (!pxBeginPlain())
        return;
    const bool pressed = pxPressed == T_SPOT_0 || dragged; // on the table or on the board
    if (dragged)
        pxCounting(); // no full refresh in the middle of it
    if (screen == SCR_DRESS)
        pageDress(dressed);
    else if (memoryScreen(screen))
        drawMemory();
    else if (screen == SCR_SOLITAIRE)
    {
        if (!cardsReady)
            newDeal();
        pageSolitaire({&cards, tipMove ? &tip : nullptr, tipStock, ask, pressed ? pressedAt : -1, pressedCard,
                       pressed && halfway, fromX, fromY});
    }
    else if (screen == SCR_BLOCKS)
    {
        if (!blocksReady)
            newBoard();
        const bool leaving = pxPressed == T_SPOT_0 + SPOT_OUT && blocksSolved(blocks);
        const int block = pressed || leaving ? pressedBlock : -1;
        const int shift = dragged ? dragBy : block >= 0 && halfway ? (slidFrom - blockAlong(block)) * BLOCK_SQUARE / 2 : 0;
        pageBlocks(blocks, boardLevel + 1, dragged ? -1 : chosen, block, shift, !blocksHelped);
    }
    else if (screen == SCR_BLOCKS_MAP)
        drawMap();
    else if (screen == SCR_ASK)
        drawAsk();
    else
        drawWon();
    pxShow(full);
}

// As it was left, or a new round if that one was won. newDealToo: "Patiens" asks for one, too.
static void openGame(ScreenId s, bool newDealToo = false)
{
    wonAt = finishAt = 0;
    if (s == SCR_SOLITAIRE)
    {
        tipMove = tipStock = false;
        ask = ASK_NOTHING;
        if (!cardsReady || solWon(cards))
            newDeal();
        finishIfOpen();
        if (newDealToo)
            ask = ASK_NEW;
    }
    else if (s == SCR_BLOCKS)
    {
        chosen = -1;
        if (blocksReady && blocksSolved(blocks))
            newBoard();
    }
    else if (s == SCR_ASK)
        askOpen();
    goTo(s);
}

static void openTitle(GameTitle t)
{
    title = t;
    goTo(SCR_GAME_TITLE);
}

static void titleTarget(uint8_t id)
{
    const bool more = id == T_SPOT_0 + SPOT_MORE;
    if (id == T_BACK)
        goTo(SCR_APPS);
    else if (title == TITLE_MEMORY)
        memoryOpen();
    else if (title == TITLE_SOLITAIRE)
        openGame(SCR_SOLITAIRE, more);
    else if (title == TITLE_BLOCKS)
        more ? openMap() : playLevel();
    else
        more ? mathsOpenLevels() : mathsOpen();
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
    case APP_MATHS: openTitle(TITLE_MATHS); break;
    case APP_ASK: openGame(SCR_ASK); break;
    case APP_WEATHER: openWeather(); break;
    case APP_MUSIC: goTo(SCR_MUSIC); break;
    case APP_RITA: ritaOpen(); break;
    case APP_MEMORY: openTitle(TITLE_MEMORY); break;
    case APP_SOLITAIRE: openTitle(TITLE_SOLITAIRE); break;
    case APP_BLOCKS: openTitle(TITLE_BLOCKS); break;
    case APP_SETTINGS: goTo(SCR_SETTINGS); break;
    }
}

void gameTarget(uint8_t id)
{
    if (screen == SCR_GAME_TITLE)
    {
        titleTarget(id);
        return;
    }
    if (mathsScreen(screen))
    {
        mathsTarget(id);
        return;
    }
    if (ritaScreen(screen))
    {
        ritaTarget(id);
        return;
    }
    if (memoryScreen(screen))
    {
        memoryTarget(id);
        return;
    }
    if (screen == SCR_ASK)
    {
        askTarget(id);
        return;
    }
    int spot = id - T_SPOT_0;
    if (id == T_BACK)
    {
        dragEnd();
        if (screen == SCR_BLOCKS || (screen == SCR_GAME_WON && wonGame == SCR_BLOCKS))
            openMap();
        else
            goTo(screen == SCR_DRESS ? SCR_RITA : SCR_APPS);
        return;
    }
    if (screen == SCR_GAME_WON)
    {
        if (wonGame == SCR_BLOCKS && !sameWorld())
            openMap();
        else
            openGame(wonGame);
        return;
    }
    if (screen == SCR_BLOCKS_MAP)
    {
        mapTap(spot);
        return;
    }
    if (wonAt) // it's over: only looked at
        return;
    if (screen == SCR_DRESS)
        dressTap(spot);
    else if (screen == SCR_SOLITAIRE)
        cardsTap(spot);
    else
        blocksTap(spot);
    drawHalfway();
    drawScreen(false);
    if (wonAt) // from when it can be seen
        wonAt = later(WON_AFTER_MS);
}

bool gameTakes(uint8_t id)
{
    int spot = id - T_SPOT_0;
    return ritaTakes(spot) || (screen == SCR_DRESS && spot == SPOT_WARDROBE) ||
           (screen == SCR_SOLITAIRE && (spot == SPOT_TABLE || spot == SPOT_UNDO)) ||
           (screen == SCR_BLOCKS && spot == SPOT_BLOCK_UNDO);
}

void gamesTick()
{
    mathsTick();
    askTick();
    ritaTick();
    memoryTick();
    dragTick();
    cheerTick();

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
        drawScreen(false);
    }

    if (!gameScreen(screen) || screen == SCR_GAME_WON)
        wonAt = finishAt = 0;
    if (due(wonAt))
    {
        wonAt = 0;
        wonGame = screen;
        const bool best = screen == SCR_BLOCKS && blocksStars(boardLevel, blocksMoves(blocks)) == 3;
        cheer(best ? SOUND_FIRST : SOUND_WON, true);
        goTo(SCR_GAME_WON);
        gameLeft(); // saves it already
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
        pressedAt = -1; // that one may be on its way, too
        bool won = solWon(cards);
        if (won)
            finishAt = 0;
        else
            pxMoreSoon();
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
    size_t worn = p.isKey("dress") ? p.getBytes("dress", saved, sizeof(saved)) : 0;
    if (worn && outfitUnpack(dressed.outfit, saved + 1, worn - 1))
        dressed.character = saved[0] % CHARACTER_COUNT;
    if (p.isKey("blockstars") && p.getBytesLength("blockstars") == sizeof(stars))
    {
        p.getBytes("blockstars", stars, sizeof(stars));
        for (uint8_t &n : stars)
            n = min((int)n, 3);
        level = min((int)p.getUChar("blocksAt", 0), blocksOpen(stars) - 1);
    }
    else // from when there were 24 levels
        level = blocksFromBefore(p.getUChar("level", 0), stars);
    blocksHelped = p.getBool("blocksHelp", false);
    mathsLoad(p);
    askLoad(p);
    ritaLoad(p);
    memoryLoad(p);
    size_t size = p.isKey("cards") ? p.getBytesLength("cards") : 0;
    if (size && size <= sizeof(saved))
        cardsReady = solUnpack(cards, saved, p.getBytes("cards", saved, sizeof(saved)));
    p.end();
}

void gameLeft()
{
    if (screen == SCR_ASK)
        askLeft();
    ritaLeft();
    if (!dressChanged && !levelChanged && !helpChanged && !cardsChanged && !mathsChanged() && !askChanged() && !ritaChanged() &&
        !memoryChanged())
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
        memcpy(saved + 1, dressed.outfit.worn, OUTFIT_BYTES);
        p.putBytes("dress", saved, 1 + OUTFIT_BYTES);
    }
    if (levelChanged)
    {
        p.putUChar("blocksAt", level);
        p.putBytes("blockstars", stars, sizeof(stars));
    }
    if (helpChanged)
        p.putBool("blocksHelp", true);
    if (mathsChanged())
        mathsSave(p);
    if (askChanged())
        askSave(p);
    if (ritaChanged())
        ritaSave(p);
    if (memoryChanged())
        memorySave(p);
    if (cardsChanged)
        p.putBytes("cards", saved, solPack(cards, saved));
    dressChanged = levelChanged = helpChanged = cardsChanged = false;
    p.end();
}

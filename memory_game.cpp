#include "memory_game.h"

#include "cheer.h"
#include "game_pages.h"
#include "games.h"
#include "memory_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "touch_catch.h"

static const unsigned long WON_AFTER_MS = 900;   // the finished board is seen first
static const unsigned long TURN_BACK_MS = 3000;  // two cards that don't match turn back
static const unsigned long PAIR_AFTER_MS = 500;  // both faces are seen first, then...
static const unsigned long PAIR_SHOWN_MS = 1500; // ..."Ett par!"
static const Step PAIR_SOUND[] = {{1047, 70}, {1319, 70}, {1568, 70}, {2093, 160}};

static MemoryScore scores[RIVALS];
static uint8_t record = 0; // her fewest tries alone; 0: none yet
static bool scoresReady = false, changed = false;

static MemoryScore *saved()
{
    for (int i = 0; i < RIVALS && !scoresReady; i++)
        memoryScoreReset(scores[i], (MemoryRival)i);
    scoresReady = true;
    return scores;
}

static unsigned long later(unsigned long ms) { return max(1UL, millis() + ms); }

static bool due(unsigned long at) { return at && (long)(millis() - at) >= 0; }

static long below(long n) { return random(n); }

// Set when a card turns: it's drawn from the side first, unless the next tap is waiting already.
static int turning = -1;

static void drawTurning()
{
    if (turning >= 0 && !drawsHeld && !tapsWaiting())
    {
        pxMoreSoon();
        drawScreen(false);
        pxHeld();
    }
    turning = -1;
}

static void deal(uint8_t *face, MemoryCard *card, uint8_t *back)
{
    static int lastBack = random(MEMORY_BACKS);
    lastBack = *back = (lastBack + 1 + random(MEMORY_BACKS - 1)) % MEMORY_BACKS; // not the same as the last time
    uint8_t faces[MEMORY_FACES];
    for (int i = 0; i < MEMORY_FACES; i++) // which six of them
    {
        const int k = random(i + 1);
        faces[i] = faces[k], faces[k] = i;
    }
    memoryDeal(face, below);
    Serial.print("Memory:"); // (for testing)
    for (int i = 0; i < MEMORY_CARDS; i++)
    {
        face[i] = faces[face[i]], card[i] = CARD_DOWN;
        Serial.printf(" %d", face[i]);
    }
    Serial.println();
}

// With a full refresh: shadows of the page before would show on the black cards.
static void openBoard(ScreenId board) { goTo(board, true); }

static int cardsUp(const MemoryCard *card, int up[2])
{
    int n = 0;
    for (int i = 0; i < MEMORY_CARDS; i++)
        if (card[i] == CARD_CHOSEN)
            up[n++] = i;
    return n;
}

// Two that don't match, without a shadow of their faces that would give them away.
static bool turnBack(MemoryCard *card, void (*place)(int, int *, int *, int *, int *))
{
    int up[2];
    if (cardsUp(card, up) < 2)
        return false;
    for (int i : up)
    {
        int x, y, w, h;
        place(i, &x, &y, &w, &h);
        pxWipe(x - 1, y - 1, w + 2, h + 2);
        card[i] = CARD_DOWN;
    }
    return true;
}

// ---- Alone ---------------------------------------------------------------------------------------

static MemoryPage alone;
static int tries = 0;
static bool aloneReady = false, newRecord = false;
static unsigned long turnBackAt = 0; // when the two that don't match do; 0: there are none
static unsigned long pairAt = 0;     // when to cheer about a pair just found, and then when to stop
static unsigned long wonAt = 0;      // when to say so; 0: not won

static void newAlone()
{
    deal(alone.face, alone.card, &alone.back);
    alone.found = tries = 0;
    alone.pair = -1;
    aloneReady = true;
}

static void openAlone() // as it was left, or a new one if that was won
{
    turnBack(alone.card, memoryCardPlace);
    alone.pair = -1;
    turnBackAt = pairAt = wonAt = 0;
    if (!aloneReady || alone.found == MEMORY_PAIRS)
        newAlone();
    openBoard(SCR_MEMORY_ALONE);
}

static void aloneTap(int card)
{
    alone.pair = -1, pairAt = 0;
    if (alone.card[card] == CARD_FOUND)
        return;
    const bool wasUp = alone.card[card] == CARD_CHOSEN;
    const bool wipes = turnBack(alone.card, memoryCardPlace); // she needn't wait for it
    turnBackAt = 0;
    int up[2];
    const int n = cardsUp(alone.card, up);
    if (wasUp)
        return;
    alone.card[card] = CARD_CHOSEN;
    if (!wipes) // (that is movement enough)
        turning = card;
    if (!n)
        return;
    tries++;
    if (alone.face[card] != alone.face[up[0]])
    {
        turnBackAt = later(TURN_BACK_MS);
        return;
    }
    alone.card[card] = alone.card[up[0]] = CARD_FOUND;
    alone.pair = alone.face[card];
    alone.cheer = false;
    pairAt = later(PAIR_AFTER_MS);
    if (++alone.found < MEMORY_PAIRS)
        return;
    wonAt = later(WON_AFTER_MS);
    newRecord = record && tries < record;
    if (!record || newRecord)
        record = min(tries, 255), changed = true;
}

static void aloneTarget(int card)
{
    if (wonAt) // it's over: only looked at
        return;
    aloneTap(card);
    drawTurning();
    drawScreen(false);
    // From when it can be seen:
    if (pairAt)
        pairAt = later(PAIR_AFTER_MS);
    if (wonAt)
        wonAt = later(PAIR_AFTER_MS + PAIR_SHOWN_MS);
    if (turnBackAt)
        turnBackAt = later(TURN_BACK_MS);
}

static int endOf = RIVALS; // whose end page it is; RIVALS: alone

static void aloneTick()
{
    if (due(turnBackAt))
    {
        turnBackAt = 0;
        turnBack(alone.card, memoryCardPlace);
        drawScreen(false);
    }
    if (due(pairAt) && (!alone.cheer || !wonAt))
    {
        alone.cheer = !alone.cheer;
        if (alone.cheer)
            audioPlay(PAIR_SOUND, 4, false);
        else
            alone.pair = -1;
        pairAt = alone.cheer ? later(PAIR_SHOWN_MS) : 0;
        drawScreen(false);
    }
    if (due(wonAt))
    {
        wonAt = 0;
        endOf = RIVALS;
        cheer(newRecord ? SOUND_FIRST : SOUND_WON, true);
        goTo(SCR_MEMORY_END, true); // (without shadows of the cards)
        gameLeft(); // saves it already
    }
}

// ---- Against one of them -------------------------------------------------------------------------

// What's going on. Each step but the first goes on to the next by itself after a while.
enum MatchStep : uint8_t
{
    STEP_HERS, // to turn a card
    STEP_HER_PAIR,
    STEP_HER_MISS,
    STEP_MY_TURN,
    STEP_THINKING, // one card is up
    STEP_BOTH_UP,
    STEP_MY_PAIR,
    STEP_MY_MISS,
};
static const uint16_t STEP_MS[] = {0, 1500, 3000, 1000, 1500, 500, 2000, 1500};

// One against each of them, which waits as it was if she leaves it or an alarm interrupts it.
static struct Match
{
    bool on;
    bool sheStarted;
    MatchStep step;
    MemoryEvent event;
    uint8_t text; // which of the event's
    uint8_t pairs[2]; // hers, theirs
    bool herCards;    // those that are up
    uint8_t face[MEMORY_CARDS];
    MemoryCard card[MEMORY_CARDS];
    MemoryPlayer other;
    int first, second; // the cards they've chosen
    uint8_t back;
} matches[RIVALS];
static MemoryRival rival = RIVAL_DAD;
static unsigned long nextAt = 0; // the next step

static bool theyPlay(MatchStep s) { return s >= STEP_MY_TURN; }

static const char *textOf(MemoryEvent event, int n, int *count = nullptr)
{
    static const uint8_t COUNT[RIVALS][MEMORY_EVENTS] = {{1, 3, 2, 2, 2, 2, 3}, {1, 2, 2, 2, 2, 2, 2}};
    if (count)
        *count = COUNT[rival][event];
    int at = rival == RIVAL_DAD ? S_MEMORY_DAD_HER_TURN_1 : S_MEMORY_MOA_HER_TURN_1;
    for (int i = 0; i < event; i++)
        at += COUNT[rival][i];
    return tr((Str)(at + n));
}
static_assert(S_MEMORY_DAD_MISS_3 - S_MEMORY_DAD_HER_TURN_1 == 14 && S_MEMORY_MOA_MISS_2 - S_MEMORY_MOA_HER_TURN_1 == 12,
              "the texts are in the order of the events, as many as COUNT says");

static void enter(Match &m, MatchStep step)
{
    static const MemoryEvent EVENT[] = {HER_TURN, HER_PAIR, HER_MISS, MY_TURN, THINK, THINK, MY_PAIR, MY_MISS};
    static uint8_t last[RIVALS][MEMORY_EVENTS]; // text + 1
    m.step = step;
    if (step == STEP_BOTH_UP)
        return;
    m.event = EVENT[step];
    int count;
    textOf(m.event, 0, &count);
    uint8_t &before = last[rival][m.event];
    m.text = random(count - (before && count > 1)); // not the same twice in a row
    if (before && count > 1 && m.text >= before - 1)
        m.text++;
    before = m.text + 1;
}

static void drawStep()
{
    drawTurning();
    drawScreen(false);
    nextAt = later(STEP_MS[matches[rival].step]); // from when it's seen
}

static void startMatch(bool sheStarts)
{
    Match &m = matches[rival];
    m = {};
    m.on = true;
    m.sheStarted = sheStarts;
    m.first = m.second = -1;
    m.other = memoryPlayer(rival, saved()[rival].room);
    deal(m.face, m.card, &m.back);
    enter(m, sheStarts ? STEP_HERS : STEP_MY_TURN);
}

static void openMatch()
{
    openBoard(SCR_MEMORY_RIVAL);
    nextAt = later(STEP_MS[matches[rival].step]);
}

static bool matchOver(const Match &m) { return m.pairs[0] + m.pairs[1] == MEMORY_PAIRS; }

static MemoryResult matchResult(const Match &m)
{
    return m.pairs[0] > m.pairs[1] ? MEMORY_WON : m.pairs[0] < m.pairs[1] ? MEMORY_LOST : MEMORY_DRAW;
}

static void endMatch()
{
    Match &m = matches[rival];
    const MemoryResult r = matchResult(m);
    m.on = false;
    nextAt = 0;
    memoryAdjust(saved()[rival], rival, r);
    changed = true;
    endOf = rival;
    cheer(r == MEMORY_WON ? SOUND_FIRST : r == MEMORY_DRAW ? SOUND_SECOND : SOUND_THIRD, r != MEMORY_LOST);
    goTo(SCR_MEMORY_END, true); // (without shadows of the cards)
    gameLeft(); // saves it already
}

static void foundPair(Match &m, int a, int b, bool hers)
{
    m.card[a] = m.card[b] = CARD_FOUND;
    m.pairs[!hers]++;
    memoryGone(m.other, a, b);
}

static void pairLeaves(Match &m) // the table
{
    for (int i = 0; i < MEMORY_CARDS; i++)
        if (m.card[i] == CARD_FOUND)
        {
            int x, y, w, h;
            memoryRivalCardPlace(i, &x, &y, &w, &h);
            pxWipe(x, y, w, h);
            m.card[i] = m.herCards ? CARD_HERS : CARD_THEIRS;
        }
}

static void theyTurn(Match &m, int card)
{
    m.card[card] = CARD_CHOSEN;
    m.herCards = false;
    turning = card;
    gameSound(rival == RIVAL_DAD ? SOUND_DAD_STEP : SOUND_MOA_STEP);
}

static void nextStep()
{
    Match &m = matches[rival];
    switch (m.step)
    {
    case STEP_HERS:
        nextAt = 0;
        return;
    case STEP_HER_PAIR:
    case STEP_MY_PAIR:
        if (matchOver(m))
        {
            endMatch();
            return;
        }
        pairLeaves(m);
        enter(m, m.herCards ? STEP_HERS : STEP_MY_TURN); // the same one goes on
        break;
    case STEP_HER_MISS:
        turnBack(m.card, memoryRivalCardPlace);
        enter(m, STEP_MY_TURN);
        break;
    case STEP_MY_TURN:
    {
        uint16_t down = 0;
        for (int i = 0; i < MEMORY_CARDS; i++)
            down |= (m.card[i] == CARD_DOWN) << i;
        MemoryPlayer *const watching[] = {&m.other};
        memoryTurn(m.other, watching, 1, m.face, down, below, &m.first, &m.second);
        Serial.printf("Memory: they take %d and %d\n", m.first, m.second);
        theyTurn(m, m.first);
        enter(m, STEP_THINKING);
        break;
    }
    case STEP_THINKING:
        theyTurn(m, m.second);
        enter(m, STEP_BOTH_UP);
        break;
    case STEP_BOTH_UP:
        if (m.face[m.first] == m.face[m.second])
        {
            foundPair(m, m.first, m.second, false);
            enter(m, STEP_MY_PAIR);
            gameSound(SOUND_OUT);
        }
        else
        {
            enter(m, STEP_MY_MISS);
            gameSound(rival == RIVAL_DAD ? SOUND_DAD_SLIP : SOUND_MOA_SLIP);
        }
        break;
    case STEP_MY_MISS: // the cards stay up until she turns one
        enter(m, STEP_HERS);
        break;
    }
    drawStep();
}

static void matchTarget(int card)
{
    Match &m = matches[rival];
    if (theyPlay(m.step))
        return;
    if (m.step == STEP_HER_MISS || (m.step == STEP_HER_PAIR && (matchOver(m) || m.card[card] != CARD_DOWN)))
    {
        nextStep(); // she needn't wait for it
        return;
    }
    bool wipes = false;
    if (m.step == STEP_HER_PAIR)
    {
        pairLeaves(m);
        enter(m, STEP_HERS);
        wipes = true;
    }
    const bool wasUp = m.card[card] == CARD_CHOSEN;
    if (m.card[card] == CARD_DOWN || wasUp)
        wipes = turnBack(m.card, memoryRivalCardPlace) || wipes; // theirs
    int up[2];
    const int n = cardsUp(m.card, up);
    bool pair = false;
    if (m.card[card] == CARD_DOWN && !wasUp)
    {
        m.card[card] = CARD_CHOSEN;
        m.herCards = true;
        memorySees(m.other, card, below);
        if (!wipes)
            turning = card;
        pair = n && m.face[card] == m.face[up[0]];
        if (pair)
            foundPair(m, up[0], card, true);
        if (n)
            enter(m, pair ? STEP_HER_PAIR : STEP_HER_MISS);
    }
    drawStep();
    if (pair)
        audioPlay(PAIR_SOUND, 4, false);
}

// ---- Their screens -------------------------------------------------------------------------------

bool memoryScreen(ScreenId s)
{
    return s >= SCR_MEMORY && s <= SCR_MEMORY_END;
}

bool memoryWaits()
{
    return screen == SCR_MEMORY_RIVAL && theyPlay(matches[rival].step);
}

void memoryOpen()
{
    goTo(SCR_MEMORY);
}

void drawMemory()
{
    const int spot = pxPressed - T_SPOT_0, pressed = spot >= 0 && spot < MEMORY_CARDS ? spot : -1;
    const Match &m = matches[rival];
    switch (screen)
    {
    case SCR_MEMORY: pageMemoryStart(saved(), record); break;
    case SCR_MEMORY_ALONE:
        alone.pressed = pressed;
        alone.turning = turning;
        pageMemory(alone);
        break;
    case SCR_MEMORY_RIVAL:
        pageMemoryRival({rival, m.event, textOf(m.event, m.text), {m.pairs[0], m.pairs[1]}, !theyPlay(m.step), !theyPlay(m.step),
                         m.herCards, m.face, m.card, pressed, turning, m.back});
        break;
    default:
        if (endOf < RIVALS)
            pageMemoryEnd(rival, m.pairs[0], m.pairs[1]);
        else
        {
            char small[40];
            snprintf(small, sizeof(small), tr(S_MEMORY_TRIES), tries);
            pageWon(SP_GAME_WON_MOA_LAUGH, tr(newRecord ? S_MATHS_NEW_RECORD : S_MEMORY_WON), small, tr(S_GAMES_AGAIN));
        }
        break;
    }
}

void memoryTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    if (id == T_BACK)
        goTo(screen == SCR_MEMORY ? SCR_APPS : SCR_MEMORY);
    else if (screen == SCR_MEMORY_ALONE)
        aloneTarget(spot);
    else if (screen == SCR_MEMORY_RIVAL)
        matchTarget(spot);
    else if (screen == SCR_MEMORY && spot < RIVALS)
    {
        rival = (MemoryRival)spot;
        if (!matches[rival].on)
            startMatch(true);
        openMatch();
    }
    else if (screen == SCR_MEMORY || endOf == RIVALS)
        openAlone();
    else
    {
        startMatch(memorySheStarts(matchResult(matches[rival]), matches[rival].sheStarted));
        openMatch();
    }
}

void memoryTick()
{
    if (screen != SCR_MEMORY_ALONE)
        turnBackAt = pairAt = wonAt = 0;
    if (screen != SCR_MEMORY_RIVAL)
        nextAt = 0;
    if (pxPressed)
        return;
    aloneTick();
    if (due(nextAt))
    {
        lastInteraction = millis();
        nextStep();
    }
}

// ---- Saving --------------------------------------------------------------------------------------

void memoryLoad(Preferences &p)
{
    uint8_t bytes[MEMORY_BYTES];
    const size_t size = p.isKey("memory") ? p.getBytes("memory", bytes, sizeof(bytes)) : 0;
    memoryUnpack(scores, &record, bytes, size);
    scoresReady = true;
}

bool memoryChanged() { return changed; }

void memorySave(Preferences &p)
{
    uint8_t bytes[MEMORY_BYTES];
    memoryPack(saved(), record, bytes);
    p.putBytes("memory", bytes, sizeof(bytes));
    changed = false;
}

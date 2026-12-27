#include "solitaire.h"

#include "solitaire_deals.h"

#include <string.h>

static bool red(int card) { return solSuit(card) % 2 == 0; }

// A move, to take back: from, to, how many cards, whether one was opened under them, and whether it
// went by itself after the one before.
static uint16_t note(int from, int to, int cards, bool opened, bool joined)
{
    return from | to << 4 | cards << 8 | opened << 13 | joined << 14;
}

static void remember(Solitaire &s, uint16_t move)
{
    if (s.moveCount == SOL_UNDO_MAX) // the oldest is forgotten
        memmove(s.moves, s.moves + 1, --s.moveCount * sizeof(*s.moves));
    s.moves[s.moveCount++] = move;
}

void solDeal(Solitaire &s, int deal)
{
    memset(&s, 0, sizeof(s));
    const char *cards = SOLITAIRE_DEALS[deal % SOL_DEALS];
    int left = 52;
    auto next = [&] { char c = cards[--left]; return (uint8_t)(c >= 'a' ? c - 'a' + 26 : c - 'A'); };
    for (int i = 0; i < SOL_PILES; i++)
    {
        for (int k = 0; k <= i; k++)
            s.pile[i].cards[k] = next();
        s.pile[i].count = i + 1;
        s.pile[i].hidden = i;
    }
    s.stockCount = left;
    for (int i = left - 1; i >= 0; i--)
        s.stock[i] = next();
}

bool solTurn(Solitaire &s)
{
    if (s.stockCount)
    {
        s.turned[s.turnedCount++] = s.stock[--s.stockCount];
        remember(s, note(SOL_STOCK, SOL_TURNED, 1, false, false));
        return true;
    }
    if (!s.turnedCount)
        return false;
    while (s.turnedCount)
        s.stock[s.stockCount++] = s.turned[--s.turnedCount];
    remember(s, note(SOL_TURNED, SOL_STOCK, 0, false, false));
    return true;
}

static bool goesUp(const Solitaire &s, int card) { return s.up[solSuit(card)] == solRank(card) - 1; }

static bool fits(int card, const SolPile &p)
{
    if (!p.count)
        return solRank(card) == 13;
    int on = p.cards[p.count - 1];
    return red(on) != red(card) && solRank(on) == solRank(card) + 1;
}

bool solPlace(const Solitaire &s, int from, int card, SolMove *move)
{
    bool turned = from == SOL_TURNED;
    if (turned ? !s.turnedCount : card < s.pile[from].hidden || card >= s.pile[from].count)
        return false;
    int c = turned ? s.turned[s.turnedCount - 1] : s.pile[from].cards[card];
    move->from = from, move->card = card;
    if ((turned || card == s.pile[from].count - 1) && goesUp(s, c))
    {
        move->to = SOL_SUIT + solSuit(c);
        return true;
    }
    for (int empty = 0; empty < 2; empty++)
        for (int k = 1; k <= SOL_PILES; k++)
        {
            int to = ((turned ? SOL_PILES - 1 : from) + k) % SOL_PILES;
            if (to == from || (s.pile[to].count == 0) != (empty == 1) || !fits(c, s.pile[to]))
                continue;
            if (empty && !turned && card == 0) // a king that has a pile already
                continue;
            move->to = to;
            return true;
        }
    return false;
}

static void doMove(Solitaire &s, const SolMove &m, bool joined)
{
    uint8_t cards[SOL_PILE_MAX];
    int n = 1;
    bool opened = false;
    if (m.from == SOL_TURNED)
        cards[0] = s.turned[--s.turnedCount];
    else
    {
        SolPile &p = s.pile[m.from];
        n = p.count - m.card;
        memcpy(cards, p.cards + m.card, n);
        p.count = m.card;
        opened = p.count && p.hidden == p.count;
        p.hidden -= opened;
    }
    if (m.to >= SOL_SUIT)
        s.up[m.to - SOL_SUIT]++;
    else
    {
        SolPile &p = s.pile[m.to];
        memcpy(p.cards + p.count, cards, n);
        p.count += n;
    }
    remember(s, note(m.from, m.to, n, opened, joined));
}

void solDo(Solitaire &s, const SolMove &move)
{
    doMove(s, move, false);
}

bool solTakeDown(Solitaire &s, int suit)
{
    if (!s.up[suit])
        return false;
    int card = suit * 13 + s.up[suit] - 1;
    for (int i = 0; i < SOL_PILES; i++)
        if (s.pile[i].count && fits(card, s.pile[i]))
        {
            s.up[suit]--;
            s.pile[i].cards[s.pile[i].count++] = card;
            remember(s, note(SOL_SUIT + suit, i, 1, false, false));
            return true;
        }
    return false;
}

// The best first: aces and twos up, a hidden card opened, the turned card up, any card up, the turned
// card on a pile, and a whole pile moved, but only if a king waits for the place. Following it wins
// every deal there is.
bool solHint(const Solitaire &s, SolMove *move)
{
    int best = 0;
    auto consider = [&](int score, int from, int card, int to) {
        if (score > best)
            best = score, *move = {(uint8_t)from, (uint8_t)card, (uint8_t)to};
    };
    int turned = s.turnedCount ? s.turned[s.turnedCount - 1] : -1;
    bool kingWaits = turned >= 0 && solRank(turned) == 13;
    for (const SolPile &p : s.pile)
        kingWaits = kingWaits || (p.hidden && solRank(p.cards[p.hidden]) == 13);
    for (int i = 0; i < SOL_PILES; i++)
    {
        const SolPile &p = s.pile[i];
        if (!p.count)
            continue;
        int last = p.count - 1, card = p.cards[last], first = p.cards[p.hidden];
        if (goesUp(s, card))
            consider(solRank(card) < 3 ? 90 : last == p.hidden && p.hidden ? 70 : 40, i, last, SOL_SUIT + solSuit(card));
        for (int to = 0; to < SOL_PILES; to++)
            if (to != i && fits(first, s.pile[to]) && (p.hidden || (solRank(first) < 13 && kingWaits)))
                consider(p.hidden ? 60 + p.hidden : 10, i, p.hidden, to);
    }
    if (turned >= 0)
    {
        if (goesUp(s, turned))
            consider(solRank(turned) < 3 ? 90 : 50, SOL_TURNED, 0, SOL_SUIT + solSuit(turned));
        for (int to = 0; to < SOL_PILES; to++)
            if (fits(turned, s.pile[to]))
                consider(30, SOL_TURNED, 0, to);
    }
    return best;
}

bool solStuck(const Solitaire &s)
{
    SolMove m;
    if (solHint(s, &m))
        return false;
    auto useful = [&](int card) {
        if (goesUp(s, card))
            return true;
        for (const SolPile &p : s.pile)
            if (fits(card, p))
                return true;
        return false;
    };
    for (int i = 0; i < s.stockCount; i++)
        if (useful(s.stock[i]))
            return false;
    for (int i = 0; i < s.turnedCount; i++)
        if (useful(s.turned[i]))
            return false;
    for (int i = 0; i < SOL_PILES; i++)
        for (int k = s.pile[i].hidden; k < s.pile[i].count; k++)
            if (solPlace(s, i, k, &m))
                return false;
    return true;
}

// Takes back one noted move. False if it can't have been one (what was saved is damaged).
static bool takeBack(Solitaire &s, uint16_t move)
{
    int from = move & 15, to = move >> 4 & 15, n = move >> 8 & 31;
    bool opened = move >> 13 & 1;
    if (from == SOL_STOCK) // a card was turned
    {
        if (!s.turnedCount || s.stockCount == SOL_STOCK_MAX)
            return false;
        s.stock[s.stockCount++] = s.turned[--s.turnedCount];
        return true;
    }
    if (to == SOL_STOCK) // all of them were turned over
    {
        if (s.turnedCount || !s.stockCount)
            return false;
        while (s.stockCount)
            s.turned[s.turnedCount++] = s.stock[--s.stockCount];
        return true;
    }
    uint8_t cards[SOL_PILE_MAX];
    if (to < SOL_PILES)
    {
        SolPile &p = s.pile[to];
        if (!n || n > p.count - p.hidden)
            return false;
        p.count -= n;
        memcpy(cards, p.cards + p.count, n);
    }
    else if (to >= SOL_SUIT && to < SOL_SUIT + SOL_SUITS && n == 1 && s.up[to - SOL_SUIT])
        cards[0] = (to - SOL_SUIT) * 13 + --s.up[to - SOL_SUIT];
    else
        return false;
    if (from == SOL_TURNED && n == 1 && s.turnedCount < SOL_STOCK_MAX)
        s.turned[s.turnedCount++] = cards[0];
    else if (from < SOL_PILES)
    {
        SolPile &p = s.pile[from];
        if (p.count + n > SOL_PILE_MAX || (opened && p.count != p.hidden + 1))
            return false;
        p.hidden += opened;
        memcpy(p.cards + p.count, cards, n);
        p.count += n;
    }
    else if (from >= SOL_SUIT && from < SOL_SUIT + SOL_SUITS && cards[0] == (from - SOL_SUIT) * 13 + s.up[from - SOL_SUIT])
        s.up[from - SOL_SUIT]++;
    else
        return false;
    return true;
}

bool solUndo(Solitaire &s)
{
    if (!s.moveCount)
        return false;
    uint16_t move;
    do
    {
        move = s.moves[--s.moveCount];
        if (!takeBack(s, move))
            return false;
    } while (move >> 14 & 1 && s.moveCount); // with those that went by themselves
    return true;
}

bool solWon(const Solitaire &s)
{
    for (uint8_t up : s.up)
        if (up != 13)
            return false;
    return true;
}

bool solOpen(const Solitaire &s)
{
    if (s.stockCount || s.turnedCount)
        return false;
    for (const SolPile &p : s.pile)
        if (p.hidden)
            return false;
    return true;
}

bool solFinish(Solitaire &s)
{
    for (int i = 0; i < SOL_PILES; i++)
    {
        const SolPile &p = s.pile[i];
        if (!p.count || !goesUp(s, p.cards[p.count - 1]))
            continue;
        doMove(s, {(uint8_t)i, (uint8_t)(p.count - 1), (uint8_t)(SOL_SUIT + solSuit(p.cards[p.count - 1]))}, true);
        return true;
    }
    return false;
}

// ---- Saving --------------------------------------------------------------------------------------

static const uint8_t VERSION = 1;

int solPack(const Solitaire &s, uint8_t *out)
{
    uint8_t *p = out;
    *p++ = VERSION;
    for (uint8_t up : s.up)
        *p++ = up;
    for (const SolPile &pile : s.pile)
    {
        *p++ = pile.count, *p++ = pile.hidden;
        memcpy(p, pile.cards, pile.count), p += pile.count;
    }
    *p++ = s.stockCount;
    memcpy(p, s.stock, s.stockCount), p += s.stockCount;
    *p++ = s.turnedCount;
    memcpy(p, s.turned, s.turnedCount), p += s.turnedCount;
    *p++ = s.moveCount;
    for (int i = 0; i < s.moveCount; i++)
        *p++ = s.moves[i], *p++ = s.moves[i] >> 8;
    return p - out;
}

bool solUnpack(Solitaire &s, const uint8_t *in, int size)
{
    Solitaire t = {};
    const uint8_t *p = in, *end = in + size;
    uint64_t seen = 0;
    bool good = true;
    auto byte = [&](int most) -> int {
        if (p < end && *p <= most)
            return *p++;
        good = false;
        return 0;
    };
    auto cards = [&](uint8_t *to, int n) {
        while (n--)
        {
            uint64_t bit = 1ULL << (*to++ = byte(51));
            good = good && !(seen & bit);
            seen |= bit;
        }
    };
    if (byte(255) != VERSION)
        return false;
    for (int i = 0; i < SOL_SUITS; i++)
    {
        t.up[i] = byte(13);
        seen |= ((1ULL << t.up[i]) - 1) << (13 * i);
    }
    for (SolPile &pile : t.pile)
    {
        pile.count = byte(SOL_PILE_MAX), pile.hidden = byte(SOL_PILES - 1);
        good = good && (pile.count ? pile.hidden < pile.count : !pile.hidden);
        cards(pile.cards, pile.count);
    }
    cards(t.stock, t.stockCount = byte(SOL_STOCK_MAX));
    cards(t.turned, t.turnedCount = byte(SOL_STOCK_MAX));
    t.moveCount = byte(SOL_UNDO_MAX);
    for (int i = 0; i < t.moveCount; i++)
    {
        int low = byte(255);
        t.moves[i] = low | byte(255) << 8;
    }
    if (!good || p != end || seen != (1ULL << 52) - 1)
        return false;
    Solitaire back = t; // every move it remembers can be taken back
    while (back.moveCount)
        if (!solUndo(back))
            return false;
    s = t;
    return true;
}

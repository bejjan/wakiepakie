// Host tests for solitaire.cpp: the rules of "Patiens".
//   c++ -std=c++17 -iquote src test/solitaire_test.cpp src/solitaire.cpp -o build/solitaire_test && build/solitaire_test
#include "solitaire.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

// The table, without what can be taken back.
static bool same(const Solitaire &a, const Solitaire &b)
{
    for (int i = 0; i < SOL_PILES; i++)
        if (a.pile[i].count != b.pile[i].count || a.pile[i].hidden != b.pile[i].hidden ||
            memcmp(a.pile[i].cards, b.pile[i].cards, a.pile[i].count))
            return false;
    return a.stockCount == b.stockCount && a.turnedCount == b.turnedCount && !memcmp(a.up, b.up, sizeof(a.up)) &&
           !memcmp(a.stock, b.stock, a.stockCount) && !memcmp(a.turned, b.turned, a.turnedCount);
}

static bool saves(const Solitaire &s)
{
    uint8_t saved[SOL_BYTES];
    int size = solPack(s, saved);
    Solitaire back = {};
    return size <= SOL_BYTES && solUnpack(back, saved, size) && same(s, back) && back.moveCount == s.moveCount;
}

int main()
{
    Solitaire s;
    for (int deal = 0; deal < SOL_DEALS; deal++)
    {
        solDeal(s, deal);
        bool seen[52] = {};
        int cards = 0;
        for (int i = 0; i < SOL_PILES; i++)
        {
            assert(s.pile[i].count == i + 1 && s.pile[i].hidden == i);
            for (int k = 0; k <= i; k++, cards++)
                assert(!seen[s.pile[i].cards[k]]), seen[s.pile[i].cards[k]] = true;
        }
        for (int i = 0; i < s.stockCount; i++, cards++)
            assert(!seen[s.stock[i]]), seen[s.stock[i]] = true;
        assert(cards == 52 && s.stockCount == 24);

        // Doing what the tips say, and turning a card when they say nothing, wins every deal.
        const Solitaire dealt = s;
        int moves = 0;
        while (!solOpen(s))
        {
            SolMove m;
            assert(!solStuck(s));
            if (solHint(s, &m))
                solDo(s, m);
            else
                assert(solTurn(s));
            if (++moves % 10 == 0)
                assert(saves(s));
            assert(moves < 1000);
        }
        Solitaire before = s;
        int own = 0;
        while (solFinish(s))
            own++;
        assert(solWon(s) && saves(s));
        // Those that went by themselves are taken back with the last one she made.
        if (own && moves + own <= SOL_UNDO_MAX)
        {
            assert(solUndo(s) && solUndo(before) && same(s, before));
            while (solUndo(s))
                ;
            assert(same(s, dealt));
        }
    }

    // A card goes up first; then to the next pile to the right that takes it; an empty pile last.
    memset(&s, 0, sizeof(s));
    auto card = [](int suit, int rank) { return (uint8_t)(suit * 13 + rank - 1); };
    auto pile = [&s](int i, std::initializer_list<uint8_t> cards, int hidden = 0) {
        s.pile[i].count = s.pile[i].hidden = 0;
        for (uint8_t c : cards)
            s.pile[i].cards[s.pile[i].count++] = c;
        s.pile[i].hidden = hidden;
    };
    SolMove m;
    pile(0, {card(1, 8)}), pile(2, {card(0, 7)}), pile(4, {card(3, 8)});
    assert(solPlace(s, 2, 0, &m) && m.to == 4);
    s.pile[4].count = 0;
    assert(solPlace(s, 2, 0, &m) && m.to == 0);
    s.up[0] = 6;
    assert(solPlace(s, 2, 0, &m) && m.to == SOL_SUIT);
    solDo(s, m);
    assert(s.up[0] == 7 && !s.pile[2].count);
    assert(solTakeDown(s, 0) && s.pile[0].count == 2 && s.up[0] == 6 && !solTakeDown(s, 0));
    // A king moves to an empty pile, unless it has one already.
    pile(0, {card(0, 5), card(1, 13), card(0, 12)}, 1), pile(1, {card(3, 13)});
    SolMove no;
    assert(!solPlace(s, 1, 0, &no) && !solPlace(s, 0, 0, &no) && solPlace(s, 0, 1, &m) && m.to == 2);
    solDo(s, m);
    assert(s.pile[2].count == 2 && s.pile[0].count == 1 && s.pile[0].hidden == 0);
    assert(solUndo(s) && s.pile[0].count == 3 && s.pile[0].hidden == 1 && !s.pile[2].count);

    // Around the stock, and back.
    solDeal(s, 3);
    const Solitaire dealt = s;
    for (int i = 0; i < 24; i++)
        assert(solTurn(s) && s.turnedCount == i + 1);
    assert(!s.stockCount && solTurn(s) && same(s, dealt));
    for (int i = 0; i < 25; i++)
        assert(solUndo(s));
    assert(same(s, dealt) && !solUndo(s));
    // Only so many moves are remembered: the latest.
    for (int i = 0; i < SOL_UNDO_MAX + 50; i++)
        solTurn(s);
    assert(s.moveCount == SOL_UNDO_MAX && saves(s));

    // What's damaged changes nothing, or else is a whole game that can be taken back to its start.
    uint8_t saved[SOL_BYTES];
    solDeal(s, 7);
    solTurn(s);
    int size = solPack(s, saved);
    for (int i = 0; i < size; i++)
        for (int v = 1; v < 256; v += 7)
        {
            Solitaire t = dealt;
            saved[i] ^= v;
            if (solUnpack(t, saved, size))
            {
                int cards = t.stockCount + t.turnedCount;
                for (const SolPile &p : t.pile)
                    cards += p.count;
                for (uint8_t up : t.up)
                    cards += up;
                assert(cards == 52);
                while (t.moveCount)
                    assert(solUndo(t));
            }
            else
                assert(same(t, dealt));
            saved[i] ^= v;
        }
    Solitaire t = dealt;
    assert(!solUnpack(t, saved, size - 1) && !solUnpack(t, saved, 0) && solUnpack(t, saved, size) && same(t, s));
    printf("solitaire: all tests passed\n");
}

#include "quiz_rules.h"

static const int KNOWS[] = {45, 20, 5}; // %: how often mom knows a question of 1, 2 and 3 stars
static const int STEP = 10, MOST_STEPS = 3, WINS_IN_A_ROW = 2;
static const uint8_t VERSION = 2, FOUR_TOPICS = 1; // the first version had only the first twelve slots

static int countOf(uint16_t bits)
{
    int n = 0;
    for (; bits; bits &= bits - 1)
        n++;
    return n;
}

static int pick(uint16_t bits, Below below)
{
    for (int n = below(countOf(bits)), i = 0;; i++)
        if (bits >> i & 1 && !n--)
            return i;
}

void quizReset(QuizMemory &m)
{
    m = {};
    for (uint8_t &q : m.last)
        q = NO_QUESTION;
}

void quizTopics(QuizMemory &m, uint8_t topic[QUIZ_CATEGORIES], Below below)
{
    uint16_t left = (1 << QUIZ_TOPICS) - 1, taken = 0;
    for (int i = 0; i < QUIZ_CATEGORIES; i++)
    {
        const int t = pick(i < 2 ? left & ~m.topics : left, below);
        taken |= 1 << t, left &= ~(1 << t);
    }
    m.topics = taken;
    for (int t = 0, i = 0; t < QUIZ_TOPICS; t++)
        if (taken >> t & 1)
            topic[i++] = t;
}

int quizPick(QuizMemory &m, int slot, int count, const int8_t *tunes, uint16_t *played, Below below)
{
    uint16_t &asked = m.asked[slot];
    uint16_t silent = 0; // those whose tune hasn't been played
    for (int q = 0; q < count; q++)
        silent |= (tunes[q] < 0 || !(*played >> tunes[q] & 1)) << q;
    uint16_t from = silent & ~asked;
    if (!from)
    {
        asked = 0;
        from = silent;
        if (m.last[slot] < count && from & ~(1 << m.last[slot]))
            from &= ~(1 << m.last[slot]);
        if (!from)
            from = (1u << count) - 1;
    }
    const int q = pick(from, below);
    asked |= 1 << q;
    m.last[slot] = q;
    if (tunes[q] >= 0)
        *played |= 1 << tunes[q];
    return q;
}

void quizShuffle(uint8_t order[QUIZ_ANSWERS], Below below)
{
    for (int i = 0; i < QUIZ_ANSWERS; i++)
        order[i] = i;
    for (int i = QUIZ_ANSWERS - 1; i > 0; i--)
    {
        const int j = below(i + 1);
        const uint8_t t = order[i];
        order[i] = order[j], order[j] = t;
    }
}

int quizMomPicks(uint16_t left, Below below) { return pick(left, below); }

int quizMomAnswers(int stars, int skill, int wrong, Below below)
{
    int knows = KNOWS[stars - 1] + STEP * skill;
    knows = knows < 0 ? 0 : knows > 95 ? 95 : knows;
    if (below(100) < knows)
        return 0;
    return pick(wrong < 0 ? 7 : 7 & ~(1 << wrong), below);
}

void quizAdjust(QuizMemory &m, MemoryResult r)
{
    if (r != MEMORY_WON)
    {
        m.row = 0;
        if (r == MEMORY_LOST && m.skill > -MOST_STEPS)
            m.skill--;
        return;
    }
    if (++m.row < WINS_IN_A_ROW)
        return;
    m.row = 0;
    if (m.skill < MOST_STEPS)
        m.skill++;
}

void quizPack(const QuizMemory &m, uint8_t *out)
{
    *out++ = VERSION;
    for (int i = 0; i < QUIZ_SLOTS; i++)
        *out++ = m.asked[i], *out++ = m.asked[i] >> 8, *out++ = m.last[i];
    *out++ = m.record, *out++ = m.skill + MOST_STEPS, *out++ = m.row, *out++ = m.topics;
}

void quizUnpack(QuizMemory &m, const uint8_t *saved, int size)
{
    quizReset(m);
    const bool all = size == QUIZ_BYTES && *saved == VERSION;
    if (!all && !(size == 1 + 3 * QUIZ_PLACES + 3 && *saved == FOUR_TOPICS))
        return;
    saved++;
    for (int i = 0; i < (all ? QUIZ_SLOTS : QUIZ_PLACES); i++, saved += 3)
        m.asked[i] = saved[0] | saved[1] << 8, m.last[i] = saved[2];
    m.record = saved[0];
    if (saved[1] <= 2 * MOST_STEPS)
        m.skill = saved[1] - MOST_STEPS;
    m.row = saved[2] % WINS_IN_A_ROW;
    if (all && countOf(saved[3]) == QUIZ_CATEGORIES)
        m.topics = saved[3];
}

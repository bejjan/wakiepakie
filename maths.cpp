#include "maths.h"

#include <stdio.h>
#include <string.h>

static const struct
{
    uint16_t points; // for the cup
    uint8_t seconds; // for a question, until there's an average of her own
    uint16_t dad;    // his score in "Blixt" until he has played himself
} LEVELS[MATHS_LEVELS] = {
    {300, 4, 300}, {300, 5, 300}, {300, 5, 300}, {500, 7, 280},  {500, 8, 260},
    {500, 5, 260}, {700, 14, 200}, {700, 9, 220}, {700, 9, 220}, {1000, 10, 220},
};
static const int MOA_SCORE = 40, AVERAGE_OF = 20, AVERAGE_FROM = 10;
static const int DAD_START = 115, DAD_WON = 10, DAD_LOST = -5, DAD_FASTEST = 100, DAD_SLOWEST = 140;

// ---- The questions ------------------------------------------------------------------------------

void mathsAsk(MathsQuestion &q, int level, MathsWay way, Below below)
{
    auto from = [below](int low, int high) { return low + (int)below(high - low + 1); };
    if (level == 10)
    {
        static const uint8_t MIX[] = {4, 5, 7, 8, 9};
        mathsAsk(q, MIX[below(sizeof(MIX))], way, below);
        q.pictures = false;
        return;
    }
    int a = 0, b = 0, n = 0, wrong[4];
    auto likely = [&wrong](int w0, int w1, int w2, int w3) { wrong[0] = w0, wrong[1] = w1, wrong[2] = w2, wrong[3] = w3; };
    q.pictures = false;
    switch (level)
    {
    case 1:
        if (way == WAY_PRACTICE)
        {
            q.sum = SUM_COUNT, n = a = from(3, 10);
            q.pictures = true;
        }
        else // no pictures against the clock
            q.sum = SUM_PLUS, a = from(1, 4), b = from(1, 5 - a), n = a + b;
        likely(n - 1, n + 1, q.pictures ? n - 2 : n + 2, q.pictures ? n + 2 : n - 2);
        break;
    case 2:
        q.sum = SUM_PLUS, a = from(1, 6), b = from(1, 10 - a < 6 ? 10 - a : 6), n = a + b;
        likely(n - 1, n + 1, n + 2, a > b ? a - b : b - a);
        q.pictures = true;
        break;
    case 3:
        q.sum = SUM_MINUS, a = from(3, 10), b = from(1, a - 1), n = a - b;
        likely(n - 1, n + 1, a + b, n + 2);
        q.pictures = true;
        break;
    case 4:
        q.sum = SUM_PLUS, n = from(11, 20), a = from(2, n - 2), b = n - a;
        likely(n - 1, n + 1, n + 2, n - 10);
        break;
    case 5:
        q.sum = SUM_MINUS, a = from(11, 20), b = from(2, a - 2), n = a - b;
        likely(n - 1, n + 1, n + 2, n + 10);
        break;
    case 6:
        q.sum = SUM_TEN, a = from(1, 9), n = b = 10 - a;
        likely(n - 1, n + 1, a, n + 2);
        q.pictures = true;
        break;
    case 7:
        if (below(2))
            q.sum = SUM_PLUS, n = from(30, 100), a = from(11, n - 11), b = n - a;
        else
            q.sum = SUM_MINUS, a = from(30, 100), b = from(11, a - 11), n = a - b;
        likely(n - 10, n + 10, n - 1, n + 1);
        break;
    case 8:
        q.sum = SUM_TIMES, a = from(2, 10), b = from(2, 10), n = a * b;
        likely(n + a, n - a, n + b, a + b);
        q.pictures = a <= 3 && b <= 4;
        break;
    default:
        q.sum = SUM_SHARE, b = from(2, 10), n = from(2, 10), a = b * n;
        likely(n - 1, n + 1, n + 2, b);
        break;
    }
    q.pictures = q.pictures && way == WAY_PRACTICE;
    q.a = a, q.b = b, q.answer = n;
    q.garment = below(3);

    // The answer and three others: the likely mistakes first, no number twice, none below 0 or above 100.
    const int all[] = {wrong[0], wrong[1], wrong[2], wrong[3], n + 3, n - 3, n + 4, n + 5};
    int count = 0;
    q.options[count++] = n;
    for (int w : all)
    {
        bool fits = w >= 0 && w <= 100 && count < MATHS_OPTIONS;
        for (int i = 0; i < count; i++)
            fits = fits && q.options[i] != w;
        if (fits)
            q.options[count++] = w;
    }
    for (int i = count - 1; i > 0; i--)
    {
        const int k = below(i + 1);
        const uint8_t t = q.options[i];
        q.options[i] = q.options[k], q.options[k] = t;
    }
}

void mathsText(const MathsQuestion &q, bool whole, bool solved, char *out, int size)
{
    char last[8] = "?";
    if (solved)
        snprintf(last, sizeof(last), "%d", q.answer);
    static const char *const SIGNS[] = {"", "+", "-", "+", "\u00B7", "/"}; // as they're written in Swedish schools
    if (q.sum == SUM_COUNT)
        out[0] = 0;
    else if (q.sum == SUM_TEN)
        snprintf(out, size, "%d + %s = 10", q.a, last);
    else if (whole)
        snprintf(out, size, "%d %s %d = %s", q.a, SIGNS[q.sum], q.b, last);
    else
        snprintf(out, size, "%d %s %d", q.a, SIGNS[q.sum], q.b);
}

int mathsTimes(int streak)
{
    return streak < 3 ? 1 : streak < 6 ? 2 : 3;
}

int mathsPoints(int streak)
{
    return 10 * mathsTimes(streak);
}

// ---- What's been won ----------------------------------------------------------------------------

void mathsReset(MathsScores &s)
{
    memset(&s, 0, sizeof(s));
    s.chosen = 1;
    s.dad = DAD_START;
}

int mathsNeeds(int level)
{
    return LEVELS[level - 1].points;
}

int mathsCups(const MathsScores &s)
{
    int n = 0;
    while (n < MATHS_LEVELS && s.level[n].points >= LEVELS[n].points)
        n++;
    return n;
}

int mathsTotal(const MathsScores &s)
{
    int sum = 0;
    for (const MathsLevel &l : s.level)
        sum += l.points;
    return sum;
}

int mathsBest(const MathsScores &s, int level, MathsPlayer who)
{
    const MathsLevel &l = s.level[level - 1];
    if (l.played >> who & 1)
        return l.best[who];
    return who == PLAYER_DAD ? LEVELS[level - 1].dad : who == PLAYER_MOA ? MOA_SCORE : 0;
}

bool mathsEarn(MathsScores &s, int level, int points)
{
    uint16_t &sum = s.level[level - 1].points;
    const bool before = sum >= mathsNeeds(level);
    sum = sum + points > UINT16_MAX ? UINT16_MAX : sum + points;
    return !before && sum >= mathsNeeds(level);
}

bool mathsRecord(MathsScores &s, int level, MathsPlayer who, int score)
{
    MathsLevel &l = s.level[level - 1];
    const bool better = score > (l.played >> who & 1 ? l.best[who] : 0);
    if (better || !(l.played >> who & 1)) // (a real one replaces a stand-in even if it's lower)
        l.best[who] = score;
    l.played |= 1 << who;
    return better;
}

void mathsTimed(MathsScores &s, int level, uint32_t ms)
{
    MathsLevel &l = s.level[level - 1];
    const int32_t now = ms > 60000 ? 6000 : ms / 10;
    if (l.timed < AVERAGE_OF)
        l.timed++;
    l.hundredths += (now - l.hundredths) / l.timed;
}

uint32_t mathsPace(const MathsScores &s, int level)
{
    const MathsLevel &l = s.level[level - 1];
    return l.timed < AVERAGE_FROM ? LEVELS[level - 1].seconds * 1000 : l.hundredths * 10;
}

void mathsRaced(MathsScores &s, bool won)
{
    const int dad = s.dad + (won ? DAD_LOST : DAD_WON);
    s.dad = dad < DAD_FASTEST ? DAD_FASTEST : dad > DAD_SLOWEST ? DAD_SLOWEST : dad;
}

uint32_t mathsStep(const MathsScores &s, int level, MathsPlayer who, Below below, uint32_t *usual)
{
    const int percent = who == PLAYER_DAD ? s.dad : who == PLAYER_MOA ? 260 : 100;
    const int spread = who == PLAYER_MOA ? 600 : 400; // thousandths, either way
    const uint32_t average = mathsPace(s, level) * percent / 100;
    if (usual)
        *usual = average;
    return average / 1000 * (1000 - spread + below(2 * spread + 1));
}

// ---- Saving -------------------------------------------------------------------------------------

static const uint8_t VERSION = 1;

void mathsPack(const MathsScores &s, uint8_t *out)
{
    *out++ = VERSION, *out++ = s.chosen, *out++ = s.dad;
    auto two = [&out](uint16_t v) { *out++ = v & 255, *out++ = v >> 8; };
    for (const MathsLevel &l : s.level)
    {
        two(l.points);
        *out++ = l.stars;
        for (uint16_t best : l.best)
            two(best);
        *out++ = l.played;
        two(l.hundredths);
        *out++ = l.timed;
    }
}

bool mathsUnpack(MathsScores &s, const uint8_t *in, int size)
{
    MathsScores r;
    if (size != MATHS_BYTES || *in++ != VERSION)
        return false;
    r.chosen = *in++, r.dad = *in++;
    auto two = [&in]() { in += 2; return (uint16_t)(in[-2] | in[-1] << 8); };
    bool good = r.dad >= DAD_FASTEST && r.dad <= DAD_SLOWEST;
    for (MathsLevel &l : r.level)
    {
        l.points = two();
        l.stars = *in++;
        for (uint16_t &best : l.best)
            best = two();
        l.played = *in++;
        l.hundredths = two();
        l.timed = *in++;
        good = good && l.stars < 1 << WAYS && l.played < 1 << PLAYERS && l.timed <= AVERAGE_OF && l.hundredths <= 6000;
    }
    if (!good || r.chosen < 1 || r.chosen > MATHS_LEVELS || r.chosen > mathsCups(r) + 1)
        return false;
    s = r;
    return true;
}

#include "maths.h"

#include <stdio.h>
#include <string.h>

static const struct
{
    uint16_t points; // for the cup in "Öva"
    uint8_t seconds; // for a question, until there's an average of her own
    uint8_t weight;  // of a sum in "Blixt": about as the seconds, so that the same player gets as far on each level
    uint16_t dad;    // his score there until he has played himself: what someone gets who takes 7 tenths of
                     // the seconds (a little less on the first one), with one wrong in ten
} LEVELS[MATHS_LEVELS] = {
    {300, 4, 2, 450}, {300, 5, 3, 850},  {300, 5, 3, 850}, {500, 7, 4, 900}, {500, 8, 4, 750},
    {500, 5, 3, 850}, {700, 14, 7, 950}, {700, 9, 5, 950}, {700, 9, 5, 950}, {1000, 10, 5, 850},
};
static const int BLITZ_STEPS[BLITZ_MOST] = {0, 6, 12, 20, 30, 42, 56, 72, 90, 110}; // the charge for each
static const int AVERAGE_OF = 20, AVERAGE_FROM = 10;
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

int mathsWorth(int level)
{
    return LEVELS[level - 1].weight * 5;
}

void mathsBlitz(MathsBlitz &b, int level, bool right, uint32_t ms)
{
    if (!b.times)
        b = {}, b.times = 1;
    const int weight = LEVELS[level - 1].weight, before = b.times;
    const uint32_t usual = LEVELS[level - 1].seconds * 1000;
    b.gained = 0;
    b.quick = right && ms <= usual / 2;
    if (right)
    {
        b.charge += b.quick ? 2 * weight : weight;
        if (b.charge > BLITZ_STEPS[BLITZ_MOST - 1])
            b.charge = BLITZ_STEPS[BLITZ_MOST - 1];
        while (b.times < BLITZ_MOST && b.charge >= BLITZ_STEPS[b.times])
            b.times++;
        // In thousandths: how much of the time she had left, and what that makes it worth. It's squared,
        // so that it also tells quick from very quick.
        const int left = ms >= usual ? 0 : 1000 - ms * 1000 / usual, much = 1000 + left * left * 3 / 2000;
        b.gained = (mathsWorth(level) * b.times * much + 2500) / 5000 * 5; // to the nearest 5
        b.points += b.gained;
    }
    else
    {
        b.times = b.times > 1 ? b.times - 1 : 1;
        b.charge = BLITZ_STEPS[b.times - 1];
    }
    b.up = b.times > before;
}

float mathsCharged(const MathsBlitz &b)
{
    if (b.times < 1 || b.times >= BLITZ_MOST)
        return b.times ? 1 : 0;
    const int from = BLITZ_STEPS[b.times - 1];
    return (float)(b.charge - from) / (BLITZ_STEPS[b.times] - from);
}

// ---- What's been won ----------------------------------------------------------------------------

void mathsReset(MathsScores &s)
{
    memset(&s, 0, sizeof(s));
    for (int i = 0; i < WAYS; i++)
        s.chosen[i] = s.open[i] = 1;
    s.dad = DAD_START;
}

int mathsNeeds(int level)
{
    return LEVELS[level - 1].points;
}

bool mathsHas(const MathsScores &s, int level, MathsWay way)
{
    return s.level[level - 1].cups >> way & 1;
}

int mathsCups(const MathsScores &s, MathsWay way)
{
    int n = 0;
    for (int i = 1; i <= MATHS_LEVELS; i++)
        n += mathsHas(s, i, way);
    return n;
}

bool mathsCrowned(const MathsScores &s)
{
    for (const MathsLevel &l : s.level)
        if (l.cups != (1 << WAYS) - 1)
            return false;
    return true;
}

bool mathsWin(MathsScores &s, int level, MathsWay way)
{
    if (mathsHas(s, level, way))
        return false;
    s.level[level - 1].cups |= 1 << way;
    if (s.open[way] == level && level < MATHS_LEVELS)
        s.open[way]++;
    return true;
}

int mathsBest(const MathsScores &s, int level, MathsPlayer who)
{
    const MathsLevel &l = s.level[level - 1];
    if (l.played >> who & 1)
        return l.best[who];
    return who == PLAYER_DAD ? LEVELS[level - 1].dad : who == PLAYER_MOA ? 4 * mathsWorth(level) : 0;
}

bool mathsEarn(MathsScores &s, int level, int points)
{
    uint16_t &sum = s.level[level - 1].points;
    sum = sum + points > UINT16_MAX ? UINT16_MAX : sum + points;
    return sum >= mathsNeeds(level) && mathsWin(s, level, WAY_PRACTICE);
}

bool mathsRecord(MathsScores &s, int level, MathsPlayer who, int score)
{
    MathsLevel &l = s.level[level - 1];
    const bool better = score > (l.played >> who & 1 ? l.best[who] : 0);
    if (who == PLAYER_STAR)
    {
        int moves = better ? l.best[who] : score; // down the list
        for (uint16_t &one : l.next)
            if (moves > one)
            {
                const int was = one;
                one = moves, moves = was;
            }
    }
    if (better || !(l.played >> who & 1)) // (a real one replaces a stand-in even if it's lower)
        l.best[who] = score;
    l.played |= 1 << who;
    return better;
}

int mathsList(const MathsScores &s, int level, int now, MathsRow row[MATHS_LIST])
{
    const MathsLevel &l = s.level[level - 1];
    int count = 0;
    auto add = [&](MathsPlayer who, int score) {
        int at = count;
        while (at && row[at - 1].score < score)
            at--;
        if (score <= 0 || at >= MATHS_LIST)
            return;
        count += count < MATHS_LIST;
        for (int i = count - 1; i > at; i--)
            row[i] = row[i - 1];
        row[at] = {who, score, 0, false};
    };
    add(PLAYER_DAD, mathsBest(s, level, PLAYER_DAD)); // first: she's only past them with more
    add(PLAYER_MOA, mathsBest(s, level, PLAYER_MOA));
    add(PLAYER_STAR, mathsBest(s, level, PLAYER_STAR));
    for (uint16_t one : l.next)
        add(PLAYER_STAR, one);
    int mine = -1; // of the same scores the last one: that's the newest
    for (int i = 0; i < count; i++)
    {
        row[i].place = i + 1;
        if (row[i].who == PLAYER_STAR && row[i].score == now)
            mine = i;
    }
    if (mine >= 0)
        row[mine].now = true;
    else if (now >= 0)
    {
        count += count < MATHS_LIST;
        row[count - 1] = {PLAYER_STAR, now, 0, true};
    }
    return count;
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

// 1 only had her best score, not the next ones. 2 had the same levels open in all three games, with
// points from each of them, and a bit for having done well at one of them once.
static const uint8_t VERSION = 3;
static const int BYTES_1 = 3 + MATHS_LEVELS * 13, BYTES_2 = 3 + MATHS_LEVELS * 21;

void mathsPack(const MathsScores &s, uint8_t *out)
{
    *out++ = VERSION, *out++ = s.dad;
    for (int i = 0; i < WAYS; i++)
        *out++ = s.chosen[i], *out++ = s.open[i];
    auto two = [&out](uint16_t v) { *out++ = v & 255, *out++ = v >> 8; };
    for (const MathsLevel &l : s.level)
    {
        two(l.points);
        *out++ = l.cups;
        for (uint16_t best : l.best)
            two(best);
        for (uint16_t one : l.next)
            two(one);
        *out++ = l.played;
        two(l.hundredths);
        *out++ = l.timed;
    }
}

// What was won before each game had its own levels: they stay open in all of them.
static void bringOver(MathsScores &s, int chosen)
{
    int open = 1;
    while (open < MATHS_LEVELS && s.level[open - 1].points >= mathsNeeds(open))
        open++;
    for (int i = 0; i < WAYS; i++)
        s.chosen[i] = chosen, s.open[i] = open;
    for (int i = 1; i <= MATHS_LEVELS; i++)
    {
        uint8_t &cups = s.level[i - 1].cups;
        cups &= 1 << WAY_BLITZ | 1 << WAY_DUEL; // (the one for "Öva" was for ten out of ten)
        cups |= (s.level[i - 1].points >= mathsNeeds(i)) << WAY_PRACTICE;
        cups |= (mathsBest(s, i, PLAYER_STAR) > mathsBest(s, i, PLAYER_DAD)) << WAY_BLITZ;
    }
}

bool mathsUnpack(MathsScores &s, const uint8_t *in, int size)
{
    MathsScores r;
    const int version = size > 0 ? *in++ : 0;
    if (version < 1 || version > VERSION || size != (version == 1 ? BYTES_1 : version == 2 ? BYTES_2 : MATHS_BYTES))
        return false;
    int chosen = 0; // of the old ones
    if (version < 3)
        chosen = *in++;
    r.dad = *in++;
    for (int i = 0; i < WAYS && version == 3; i++)
        r.chosen[i] = *in++, r.open[i] = *in++;
    auto two = [&in]() { in += 2; return (uint16_t)(in[-2] | in[-1] << 8); };
    bool good = r.dad >= DAD_FASTEST && r.dad <= DAD_SLOWEST;
    for (MathsLevel &l : r.level)
    {
        l.points = two();
        l.cups = *in++;
        for (uint16_t &best : l.best)
            best = two();
        for (uint16_t &one : l.next)
            one = version == 1 ? 0 : two();
        l.played = *in++;
        l.hundredths = two();
        l.timed = *in++;
        good = good && l.cups < 1 << WAYS && l.played < 1 << PLAYERS && l.timed <= AVERAGE_OF && l.hundredths <= 6000;
    }
    if (version < 3)
        bringOver(r, chosen);
    for (int i = 0; i < WAYS; i++)
        good = good && r.open[i] >= 1 && r.open[i] <= MATHS_LEVELS && r.chosen[i] >= 1 && r.chosen[i] <= r.open[i];
    if (!good)
        return false;
    s = r;
    return true;
}

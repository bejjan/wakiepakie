#include "ask.h"

#include <math.h>

static_assert(ASK_ANSWERS <= 64, "a bit for each in AskDeck");
static const uint64_t ALL = ~0ULL >> (64 - ASK_ANSWERS);

AskKind askKind(int answer)
{
    return answer < ASK_YES ? ASK_KIND_YES : answer < ASK_YES + ASK_NO ? ASK_KIND_NO : ASK_KIND_MAYBE;
}

void askShuffle(AskDeck &d)
{
    d = {};
    d.answers = ASK_ANSWERS;
}

bool askGood(const AskDeck &d)
{
    bool good = d.answers == ASK_ANSWERS && d.count <= ASK_NOT_AGAIN && d.place < ASK_NOT_AGAIN && !(d.given & ~ALL);
    for (uint8_t answer : d.last)
        good = good && answer < ASK_ANSWERS;
    return good;
}

int askPick(AskDeck &d, long (*below)(long n))
{
    if (d.given == ALL)
        d.given = 0;
    uint64_t notNow = d.given;
    for (int i = 0; i < d.count; i++) // (from the round before, when a new one has begun)
        notNow |= 1ULL << d.last[i];
    int left = below(ASK_ANSWERS - __builtin_popcountll(notNow)), answer = 0;
    while (notNow >> answer & 1 || left--)
        answer++;
    d.given |= 1ULL << answer;
    d.last[d.place] = answer;
    d.place = (d.place + 1) % ASK_NOT_AGAIN;
    if (d.count < ASK_NOT_AGAIN)
        d.count++;
    return answer;
}

// ---- While she shakes ----------------------------------------------------------------------------

static const uint32_t BOTH_MS = 600;                      // the first two come within this, or it was only moved
static const uint32_t CALM_MS = 700, SHRINK_EVERY_MS = 350;
static const uint32_t STILL_MS = 500;                     // between two questions

static bool past(uint32_t now, uint32_t at)
{
    return (int32_t)(now - at) >= 0;
}

int askStep(const AskBall &b)
{
    return b.begun ? (b.swings + ASK_SWINGS - 1) / ASK_SWINGS : 0;
}

bool askSwing(AskBall &b, uint32_t now, int side)
{
    askCalm(b, now);
    if (b.resting && past(now, b.swungAt + STILL_MS))
        b.resting = false;
    b.swungAt = now;
    if (b.resting || b.swings == ASK_STEPS * ASK_SWINGS)
        return false;
    b.begun = b.swings > 0;
    b.swings++;
    b.side = side;
    b.calmAt = now + (b.begun ? CALM_MS : BOTH_MS);
    return true;
}

void askEmpty(AskBall &b)
{
    b.swings = 0;
    b.begun = false;
    b.resting = true;
}

void askCalm(AskBall &b, uint32_t now)
{
    while (b.swings && b.swings < ASK_STEPS * ASK_SWINGS && past(now, b.calmAt))
    {
        b.swings -= b.swings < ASK_SWINGS ? b.swings : ASK_SWINGS;
        b.calmAt += SHRINK_EVERY_MS;
        if (!b.swings)
            b.begun = false;
    }
}

// ---- Sounds --------------------------------------------------------------------------------------

int askSlide(Step *out, int swing, int side, float speed)
{
    static const uint16_t FROM[ASK_STEPS] = {740, 880, 1047, 1319, 1568, 1976};
    const int step = swing < 1 ? 0 : swing > ASK_STEPS * ASK_SWINGS ? ASK_STEPS - 1 : (swing - 1) / ASK_SWINGS;
    const float most = fminf(fmaxf((speed - 100) / 400, 0), 1);
    const float from = FROM[step], further = from * (0.12f + 0.38f * most);
    for (int i = 0; i < ASK_SLIDE; i++)
        out[side > 0 ? i : ASK_SLIDE - 1 - i] = {(uint16_t)lrintf(from + further * i / (ASK_SLIDE - 1)), 9};
    return ASK_SLIDE;
}

int askRoll(Step *out, int silenceMs)
{
    int n = 0;
    float gap = 120, at = 0;
    out[n++] = {0, (uint16_t)silenceMs};
    while (at < 1200)
    {
        out[n++] = {700, 8};
        out[n++] = {0, (uint16_t)lrintf(gap)};
        at += 8 + gap;
        gap = fmaxf(38, gap * 0.88f);
    }
    return n;
}

const Step *askAnswerSound(int answer, int *count)
{
    // Up for a yes, down for a no and back and forth for the rest, in a few ways each.
    static const Step SOUNDS[][3][6] = {
        {{{1047, 80}, {1319, 80}, {1568, 80}, {2093, 220}},
         {{1568, 70}, {0, 20}, {1568, 70}, {0, 20}, {2093, 260}},
         {{1319, 70}, {1568, 70}, {2093, 70}, {1568, 70}, {2093, 70}, {2637, 200}}},
        {{{880, 170}, {0, 30}, {660, 380}},
         {{988, 110}, {0, 20}, {880, 110}, {0, 20}, {740, 330}},
         {{740, 90}, {0, 40}, {740, 90}, {0, 40}, {660, 300}}},
        {{{988, 90}, {1245, 90}, {988, 90}, {1245, 90}, {1109, 160}},
         {{1047, 120}, {1175, 120}, {1319, 120}, {1245, 220}},
         {{1319, 110}, {988, 110}, {1319, 110}, {988, 110}, {1175, 180}}},
    };
    const Step *s = SOUNDS[askKind(answer)][answer % 3];
    *count = 0;
    while (*count < 6 && s[*count].ms)
        ++*count;
    return s;
}

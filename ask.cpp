#include "ask.h"

#include <math.h>

int askPick(long (*below)(long n))
{
    static int last[ASK_NOT_AGAIN], given = 0, place = 0;
    while (true)
    {
        const int answer = below(ASK_ANSWERS);
        bool again = false;
        for (int i = 0; i < given; i++)
            again = again || last[i] == answer;
        if (again)
            continue;
        last[place] = answer;
        place = (place + 1) % ASK_NOT_AGAIN;
        if (given < ASK_NOT_AGAIN)
            given++;
        return answer;
    }
}

// ---- While she shakes ----------------------------------------------------------------------------

static const uint32_t BOTH_MS = 600;                      // the first two come within this, or it was only moved
static const uint32_t CALM_MS = 700, SHRINK_EVERY_MS = 350;

static bool past(uint32_t now, uint32_t at)
{
    return (int32_t)(now - at) >= 0;
}

int askStep(const AskBall &b)
{
    return b.begun ? (b.swings + ASK_SWINGS - 1) / ASK_SWINGS : 0;
}

void askSwing(AskBall &b, uint32_t now, int side)
{
    askCalm(b, now);
    if (b.swings == ASK_STEPS * ASK_SWINGS)
        return;
    b.begun = b.swings > 0;
    b.swings++;
    b.side = side;
    b.calmAt = now + (b.begun ? CALM_MS : BOTH_MS);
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
    static const Step YES[] = {{1047, 80}, {1319, 80}, {1568, 80}, {2093, 220}};
    static const Step NO[] = {{880, 170}, {0, 30}, {660, 380}};
    static const Step OTHER[] = {{988, 90}, {1245, 90}, {988, 90}, {1245, 90}, {1109, 160}};
    static const Step ZZZ[] = {{1000, 45}, {970, 45}, {940, 45}, {910, 45}, {880, 45}, {850, 45},
                               {820, 45},  {790, 45}, {760, 45}, {730, 45}, {700, 45}, {670, 45}};
    // In the order of the answers in game_pages.cpp: six yes, five no, and the rest.
    if (answer == 18)
        return *count = 12, ZZZ;
    if (answer < 6)
        return *count = 4, YES;
    if (answer < 11)
        return *count = 3, NO;
    return *count = 5, OTHER;
}

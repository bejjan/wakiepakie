#include "lifted.h"

#include <math.h>

void liftedRest(Lifted &l, const float g[3])
{
    for (int i = 0; i < 3; i++)
        l.rest[i] = g[i];
    l.known = true;
}

void liftedJolt(Lifted &l)
{
    if (l.judging)
        return;
    l.judging = true;
    l.looks = l.away = 0;
    l.most = 0;
}

LiftedAnswer liftedLook(Lifted &l, const float g[3])
{
    if (!l.known)
        liftedRest(l, g);
    const float x = g[0] - l.rest[0], y = g[1] - l.rest[1], z = g[2] - l.rest[2];
    const float far = sqrtf(x * x + y * y + z * z);
    l.most = fmaxf(l.most, far);
    l.looks++;
    l.away += far > LIFTED_G;
    if (l.away < LIFTED_AWAY && l.looks < LIFTED_LOOKS)
        return LIFTED_WAIT;
    l.judging = false;
    return l.away >= LIFTED_AWAY ? LIFTED_YES : LIFTED_NO;
}

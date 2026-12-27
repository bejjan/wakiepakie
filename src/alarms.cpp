#include "alarms.h"

#include <stdio.h>

static const int DAY = 24 * 60, WEEK = 7;
static const uint8_t VERSION = 1;

Alarm alarms[ALARMS_MAX];
int alarmCount = 0;

static int timeOf(const Alarm &a)
{
    return a.hour * 60 + a.minute;
}

static bool ringsOn(const Alarm &a, int weekday)
{
    return !a.days || (a.days >> (weekday % WEEK) & 1);
}

int alarmAdd(const Alarm &a)
{
    if (alarmCount >= ALARMS_MAX)
        return -1;
    int i = alarmCount++;
    for (; i > 0 && timeOf(alarms[i - 1]) > timeOf(a); i--)
        alarms[i] = alarms[i - 1];
    alarms[i] = a;
    return i;
}

void alarmRemove(int i)
{
    if (i < 0 || i >= alarmCount)
        return;
    alarmCount--;
    for (; i < alarmCount; i++)
        alarms[i] = alarms[i + 1];
}

int alarmChange(int i, const Alarm &a)
{
    alarmRemove(i);
    return alarmAdd(a);
}

int alarmUntil(const Alarm &a, int weekday, int minuteOfDay)
{
    if (!a.on)
        return -1;
    for (int d = 0; d <= WEEK; d++)
    {
        int until = d * DAY + timeOf(a) - minuteOfDay;
        if (until > 0 && ringsOn(a, weekday + d))
            return until;
    }
    return -1;
}

int alarmNext(int weekday, int minuteOfDay, int *until)
{
    int best = -1, bestUntil = 0;
    for (int i = 0; i < alarmCount; i++)
    {
        int u = alarmUntil(alarms[i], weekday, minuteOfDay);
        if (u > 0 && (best < 0 || u < bestUntil))
            best = i, bestUntil = u;
    }
    if (until)
        *until = bestUntil;
    return best;
}

static int lookedAt = -1;

int alarmsLookedAt()
{
    return lookedAt;
}

bool alarmsLook(int weekday, int minuteOfDay, bool *changed)
{
    static const int CATCH_UP = 10; // minutes; more than that is the clock being set
    *changed = false;
    if (minuteOfDay == lookedAt)
        return false;
    int minutes = (minuteOfDay - lookedAt + DAY) % DAY;
    if (lookedAt >= 0 && minutes > DAY - CATCH_UP)
        return false; // set back a little (the time server does): these have been looked at
    if (lookedAt < 0 || minutes > CATCH_UP)
        minutes = 1;
    lookedAt = minuteOfDay;
    bool due = false;
    for (int ago = 0; ago < minutes; ago++)
    {
        int at = (minuteOfDay - ago + DAY) % DAY, day = weekday + (at > minuteOfDay ? WEEK - 1 : 0);
        for (int i = 0; i < alarmCount; i++)
        {
            Alarm &a = alarms[i];
            if (!a.on || timeOf(a) != at || !ringsOn(a, day))
                continue;
            due = true;
            if (!a.days)
                a.on = false, *changed = true;
        }
    }
    return due;
}

int alarmInNight(int start, int end, int weekday, int minuteOfDay)
{
    int length = (end - start + DAY) % DAY;
    // Which night: from the middle of one day to the middle of the next.
    int noon = (end + (DAY - length) / 2) % DAY;
    int now = (minuteOfDay - noon + DAY) % DAY; // minutes since then
    int best = -1, bestAt = 0;
    for (int i = 0; i < alarmCount; i++)
    {
        const Alarm &a = alarms[i];
        int at = (timeOf(a) - start + DAY) % DAY; // minutes into the night
        if (!a.on || at == 0 || at >= length || (best >= 0 && at >= bestAt))
            continue;
        int until = (timeOf(a) - noon + DAY) % DAY - now; // from now; negative: earlier this night
        int day = (minuteOfDay + until + DAY) / DAY - 1;  // -1 yesterday, 0 today, 1 tomorrow
        if (a.days ? !ringsOn(a, weekday + day + WEEK) : until < 0)
            continue;
        best = timeOf(a), bestAt = at;
    }
    return best;
}

int alarmsPack(uint8_t *out)
{
    int n = 0;
    out[n++] = VERSION;
    for (int i = 0; i < alarmCount; i++)
    {
        const Alarm &a = alarms[i];
        out[n++] = a.hour, out[n++] = a.minute, out[n++] = a.days, out[n++] = a.on;
    }
    return n;
}

bool alarmsUnpack(const uint8_t *in, int size)
{
    if (size < 1 || size > ALARMS_BYTES || (size - 1) % 4 || in[0] != VERSION)
        return false;
    alarmCount = 0;
    for (int n = 1; n < size; n += 4)
        alarmAdd({(uint8_t)(in[n] % 24), (uint8_t)(in[n + 1] % 60), (uint8_t)(in[n + 2] & EVERY_DAY),
                  (uint8_t)(in[n + 3] != 0)});
    return true;
}

int stepTime(int value, bool up, int step, int count)
{
    int next = up ? (value / step + 1) * step : (value + step - 1) / step * step - step;
    return next >= count ? 0 : next < 0 ? (count - 1) / step * step : next;
}

void alarmDaysText(uint8_t days, const char *const *names, const char *every, const char *once, char *out, int size)
{
    days &= EVERY_DAY;
    if (!days || days == EVERY_DAY)
    {
        snprintf(out, size, "%s", days ? every : once);
        return;
    }
    out[0] = 0;
    for (int i = 0, n = 0; i < WEEK && n < size; i++)
    {
        if (!(days >> i & 1))
            continue;
        int last = i;
        while (last + 1 < WEEK && days >> (last + 1) & 1)
            last++;
        const char *comma = n ? ", " : "";
        if (last - i >= 2) // three in a row, or more
            n += snprintf(out + n, size - n, "%s%s\u2013%s", comma, names[i], names[last]), i = last;
        else
            n += snprintf(out + n, size - n, "%s%s", comma, names[i]);
    }
}

#include "maths_game.h"

#include "cheer.h"
#include "games.h"
#include "maths_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "touch_catch.h"

static const long BLITZ_MS = 60000;
static const unsigned long RIGHT_MS = 800;       // a right answer is seen this long in "Öva"...
static const unsigned long RIGHT_QUICK_MS = 400; // ...and against the clock
static const unsigned long WRONG_MS = 1500;      // there, the right one is shown instead
static const unsigned long BAR_EVERY_MS = 2000, COUNT_MS = 1000, FINISH_MS = 900;
static const int DUEL_FIRST = 50, DUEL_SECOND = 20;

static MathsScores scores;
static bool changed = false, scoresReady = false;
static MathsPlayer player = PLAYER_STAR;
static MathsQuestion question;

// The round. It stays as it is if an alarm interrupts it, until she's back.
static struct Round
{
    bool on;
    MathsWay way;
    int level = 1;
    int points, streak, asked;     // asked: answered, too
    uint8_t done[MATHS_QUESTIONS]; // "Öva": 1 for right at once
    int right;                     // all of them, or in "Öva" at once
    uint8_t tried;                 // this question's wrong ones
    int lit, gained;               // the right one is lit up; -1: not answered
    int wrong;                     // the one she just took; -1: it was right
    bool correct;                  // she was
    long left;                     // of the time in "Blixt"
    uint32_t onQuestion;           // ms
    struct Racer                   // the two others in "Duell"
    {
        MathsPlayer who;
        int right;
        long left; // ms to the next one
        bool slow, stuck; // slow: this one takes longer than usual
        uint32_t usual, spent;
    } racer[2];
    MathsPlayer home[PLAYERS]; // in order
    uint32_t homeAt[PLAYERS];  // and when: ms from the start
    int homeCount;
    uint32_t raced; // ms
} rounds;

static unsigned long nextAt = 0;   // when what's lit goes on to the next question; 0: nothing is
static unsigned long finishAt = 0; // "Duell" is over, and is only looked at
static unsigned long countAt = 0;  // the next number
static int count = 0;
static unsigned long barAt = 0;
static unsigned long tickedAt = 0; // the clock goes while its screen is up
static int cupWon = 0;             // to tell her about: its level
static MathsPodiumPage podium = {"", {}};
static bool moved = false;         // one of the others, but it isn't drawn yet

static long below(long n) { return random(n); }

static unsigned long later(unsigned long ms) { return max(1UL, millis() + ms); }

static bool due(unsigned long at) { return at && (long)(millis() - at) >= 0; }

static MathsScores &saved()
{
    if (!scoresReady)
        mathsReset(scores);
    scoresReady = true;
    return scores;
}

bool mathsScreen(ScreenId s)
{
    return s >= SCR_MATHS && s <= SCR_MATHS_PRIZES;
}

bool mathsWaits()
{
    return (nextAt || finishAt) && (screen == SCR_MATHS_PRACTICE || screen == SCR_MATHS_BLITZ || screen == SCR_MATHS_DUEL);
}

// ---- The screens --------------------------------------------------------------------------------

static float cupFill(int level)
{
    return (float)scores.level[level - 1].points / mathsNeeds(level);
}

static MathsAnswers answers()
{
    return {&question, rounds.tried, rounds.lit, rounds.wrong};
}

void drawMaths(bool full)
{
    MathsScores &s = saved();
    if (!pxBeginPlain())
        return;
    const Round &r = rounds;
    switch (screen)
    {
    case SCR_MATHS:
        pageMathsStart({player, s.chosen, s.level[s.chosen - 1].stars, cupFill(s.chosen), s.chosen <= mathsCups(s),
                        mathsBest(s, s.chosen, player)});
        break;
    case SCR_MATHS_PRACTICE:
    {
        MathsPracticePage p = {answers(), {}, r.asked, r.points, r.gained};
        memcpy(p.done, r.done, sizeof(p.done));
        pageMathsPractice(p);
        break;
    }
    case SCR_MATHS_READY:
        if (count < 3)
            pxCounting(); // no full refresh in the middle of it
        pageMathsReady(max(count, 1), r.way == WAY_DUEL);
        break;
    case SCR_MATHS_BLITZ:
        pxCounting();
        pageMathsBlitz({answers(), (float)r.left / BLITZ_MS, r.points, mathsTimes(r.streak + (r.lit < 0))});
        break;
    case SCR_MATHS_DUEL:
    {
        pxCounting();
        MathsDuelPage p = {answers(), {{player, r.right, r.wrong >= 0}}};
        for (int i = 0; i < 2; i++)
            p.lane[i + 1] = {r.racer[i].who, r.racer[i].right, r.racer[i].stuck};
        pageMathsDuel(p);
        break;
    }
    case SCR_MATHS_END:
        if (r.way == WAY_PRACTICE)
            pageMathsResult(player, r.right, r.points, player == PLAYER_STAR ? cupFill(r.level) : -1);
        else
            pageMathsPodium(podium);
        break;
    case SCR_MATHS_LEVEL: pageMathsLevel(cupWon, cupWon < MATHS_LEVELS ? cupWon + 1 : 0); break;
    default: pageMathsPrizes(s); break;
    }
    pxShow(full);
}

// ---- A round ------------------------------------------------------------------------------------

static void earn(int points)
{
    rounds.points += points;
    if (player != PLAYER_STAR)
        return;
    changed = true;
    if (mathsEarn(saved(), rounds.level, points))
        cupWon = rounds.level;
}

static void winStar()
{
    if (player == PLAYER_STAR)
        scores.level[rounds.level - 1].stars |= 1 << rounds.way, changed = true;
}

static void ask()
{
    const MathsQuestion before = question;
    for (int i = 0; i < 8; i++) // not the same one twice in a row
    {
        mathsAsk(question, rounds.level, rounds.way, below);
        if (question.sum != before.sum || question.a != before.a || question.b != before.b)
            break;
    }
    rounds.tried = 0, rounds.lit = rounds.wrong = -1, rounds.gained = 0;
    rounds.onQuestion = 0;
    nextAt = 0;
    int right = 0;
    while (right < MATHS_OPTIONS - 1 && question.options[right] != question.answer)
        right++;
    Serial.printf("Matte: the right answer is number %d\n", right + 1); // (for testing)
}

static void startRacer(Round::Racer &r)
{
    const uint32_t ms = mathsStep(saved(), rounds.level, r.who, below, &r.usual);
    r.left += ms;
    r.slow = ms > r.usual * 6 / 5;
    r.stuck = false, r.spent = 0;
}

static void goToRound()
{
    nextAt = finishAt = tickedAt = 0;
    moved = false;
    if (rounds.way == WAY_PRACTICE)
    {
        goTo(SCR_MATHS_PRACTICE);
        return;
    }
    count = 3;
    goTo(SCR_MATHS_READY);
    countAt = later(COUNT_MS); // from when it's seen
}

static void startRound(MathsWay way)
{
    rounds = {};
    rounds.on = true;
    rounds.way = way;
    rounds.level = saved().chosen;
    rounds.left = BLITZ_MS;
    int others = 0;
    for (int i = 0; i < PLAYERS; i++)
        if (i != player)
        {
            rounds.racer[others].who = (MathsPlayer)i;
            startRacer(rounds.racer[others++]);
        }
    ask();
    goToRound();
}

static void onPodium(int i, MathsPlayer who, int score)
{
    podium.place[i].who = who;
    podium.place[i].score = score;
}

// The podium's order: by score, and with the same score the one who plays is first.
static void sortPodium()
{
    for (int i = 1; i < PLAYERS; i++)
        for (int k = i; k > 0 && (podium.place[k].score > podium.place[k - 1].score ||
                                  (podium.place[k].score == podium.place[k - 1].score && podium.place[k].who == player)); k--)
            std::swap(podium.place[k], podium.place[k - 1]);
}

static int placeOf(MathsPlayer who) // from 0
{
    int i = 0;
    while (i < PLAYERS - 1 && podium.place[i].who != who)
        i++;
    return i;
}

static void cheerFor(int place, bool record)
{
    cheer(!place || record ? SOUND_FIRST : place == 1 ? SOUND_SECOND : SOUND_THIRD, !place || record);
}

static const char *shoutFor(int place, bool record)
{
    return tr(record ? S_MATHS_NEW_RECORD : place == 0 ? S_MATHS_YOU_WIN : place == 1 ? S_MATHS_SO_CLOSE : S_MATHS_WELL_PLAYED);
}

// She's home, or one of the others is.
static void cameHome(MathsPlayer who)
{
    rounds.homeAt[rounds.homeCount] = rounds.raced;
    rounds.home[rounds.homeCount++] = who;
}

static void endRound()
{
    Round &r = rounds;
    MathsScores &s = saved();
    r.on = false;
    nextAt = finishAt = 0;
    if (r.way == WAY_PRACTICE)
    {
        if (r.right == MATHS_QUESTIONS)
            winStar();
        cheer(r.right == MATHS_QUESTIONS ? SOUND_FIRST : r.right >= MATHS_QUESTIONS / 2 ? SOUND_SECOND : SOUND_THIRD,
              r.right == MATHS_QUESTIONS);
    }
    else if (r.way == WAY_BLITZ)
    {
        if (r.points > mathsBest(s, r.level, PLAYER_DAD))
            winStar();
        const bool record = mathsRecord(s, r.level, player, r.points);
        changed = true;
        for (int i = 0; i < PLAYERS; i++)
            onPodium(i, (MathsPlayer)i, mathsBest(s, r.level, (MathsPlayer)i));
        sortPodium();
        for (auto &p : podium.place)
            snprintf(p.text, sizeof(p.text), "%d", p.score);
        const int place = placeOf(player);
        podium.shout = shoutFor(place, record);
        cheerFor(place, record);
    }
    else
    {
        onPodium(0, player, r.right);
        for (int i = 0; i < 2; i++)
            onPodium(i + 1, r.racer[i].who, r.racer[i].right);
        sortPodium();
        // It's a race: those who came home did it in this order and in that time, and the others had so far to go.
        for (int i = 0; i < PLAYERS; i++)
        {
            auto &p = podium.place[i];
            const int tenths = i < r.homeCount ? (r.homeAt[i] + 50) / 100 : 0;
            if (i < r.homeCount)
                p.who = r.home[i], p.score = MATHS_QUESTIONS;
            if (i >= r.homeCount)
                snprintf(p.text, sizeof(p.text), tr(S_MATHS_STEPS_LEFT), MATHS_QUESTIONS - p.score);
            else if (tenths < 1000)
                snprintf(p.text, sizeof(p.text), tr(S_MATHS_TIME), tenths / 10, tenths % 10);
            else
                snprintf(p.text, sizeof(p.text), "%d s", tenths / 10);
        }
        const int place = placeOf(player);
        podium.shout = shoutFor(place, false);
        cheerFor(place, false);
        if (place < 2)
            earn(place ? DUEL_SECOND : DUEL_FIRST);
        if (!place)
            winStar();
        if (player == PLAYER_STAR)
            mathsRaced(s, !place), changed = true;
    }
    goTo(SCR_MATHS_END);
    gameLeft(); // saves it already
}

// Out of a round: to the start again, but first the cup if she has won one.
static void leaveRound()
{
    rounds.on = false;
    nextAt = finishAt = countAt = 0;
    player = PLAYER_STAR;
    if (cupWon)
        cheer(SOUND_FIRST, true);
    goTo(cupWon ? SCR_MATHS_LEVEL : SCR_MATHS);
}

static void answered(int option)
{
    Round &r = rounds;
    if (nextAt || finishAt || option < 0 || option >= MATHS_OPTIONS)
        return;
    const bool timed = r.way != WAY_PRACTICE;
    r.correct = question.options[option] == question.answer;
    if (!r.correct)
    {
        r.streak = 0;
        r.tried |= 1 << option;
        r.wrong = option;
        gameSound(SOUND_WRONG);
        if (!timed)
        {
            drawScreen(false); // she tries again
            return;
        }
        r.tried = 0;
    }
    else
        r.wrong = -1;
    for (int i = 0; i < MATHS_OPTIONS; i++)
        if (question.options[i] == question.answer)
            r.lit = i;
    if (r.correct && !r.tried)
    {
        r.right++;
        r.gained = mathsPoints(++r.streak);
        earn(r.gained);
    }
    if (r.correct && r.way == WAY_DUEL)
        gameSound(SOUND_GALLOP, r.right);
    else if (r.correct)
        gameSound(SOUND_RIGHT, max(r.streak, 1));
    if (!timed)
        r.done[r.asked] = !r.tried;
    r.asked++;
    if (r.way == WAY_DUEL && r.right == MATHS_QUESTIONS)
        cameHome(player);
    drawScreen(false);
    nextAt = later(!timed ? RIGHT_MS : r.correct ? RIGHT_QUICK_MS : WRONG_MS); // from when it's seen
}

static bool roundOver() // the last question has been answered, or both of the others are home
{
    const Round &r = rounds;
    return r.way == WAY_PRACTICE ? r.asked == MATHS_QUESTIONS :
           r.way == WAY_BLITZ ? r.lit >= 0 && r.left <= 0 : r.right == MATHS_QUESTIONS || r.homeCount == 2;
}

static void nextQuestion()
{
    Round &r = rounds;
    if (player == PLAYER_STAR && r.way != WAY_PRACTICE && r.correct) // until the next one can be answered
        mathsTimed(saved(), r.level, r.onQuestion), changed = true;
    if (roundOver())
    {
        endRound();
        return;
    }
    ask();
    drawScreen(false);
    dropCaughtTaps(); // they were meant for the one before
    barAt = later(BAR_EVERY_MS);
}

// ---- Taps and time ------------------------------------------------------------------------------

void mathsOpen()
{
    saved();
    if (rounds.on)
    {
        // The question starts over, or it's the next one if this one had been answered.
        if (roundOver())
        {
            endRound();
            return;
        }
        if (rounds.lit >= 0)
            ask();
        rounds.onQuestion = 0;
        goToRound();
        return;
    }
    player = PLAYER_STAR;
    goTo(cupWon ? SCR_MATHS_LEVEL : SCR_MATHS, true);
}

void mathsTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    MathsScores &s = saved();
    switch (screen)
    {
    case SCR_MATHS:
        if (id == T_BACK)
            goTo(SCR_APPS);
        else if (spot == SPOT_LEVEL)
            goTo(SCR_MATHS_PRIZES);
        else if (spot >= SPOT_WAY)
            startRound((MathsWay)(spot - SPOT_WAY));
        else
        {
            player = (MathsPlayer)(spot - SPOT_PLAYER);
            drawScreen(false);
        }
        break;
    case SCR_MATHS_PRIZES:
        // She goes there first; a second tap, or the button, plays it.
        if (id != T_BACK && spot < MATHS_LEVELS && spot <= mathsCups(s) && spot + 1 != s.chosen)
        {
            s.chosen = spot + 1, changed = true;
            drawScreen(false);
        }
        else
            goTo(SCR_MATHS);
        break;
    case SCR_MATHS_END:
        if (id == T_BACK || cupWon)
            leaveRound();
        else
            startRound(rounds.way);
        break;
    case SCR_MATHS_LEVEL:
    {
        if (cupWon < MATHS_LEVELS)
            s.chosen = cupWon + 1, changed = true;
        cupWon = 0;
        goTo(SCR_MATHS_PRIZES); // where the way ahead is open now
        break;
    }
    default:
        if (id == T_BACK)
            leaveRound();
        else
            answered(spot);
        break;
    }
}

// The two others, in the time that has passed. True: one of them moved, or is stuck.
static bool race(unsigned long passed)
{
    Round &r = rounds;
    bool moved = false;
    for (Round::Racer &o : r.racer)
    {
        if (o.right == MATHS_QUESTIONS)
            continue;
        o.left -= passed, o.spent += passed;
        if (o.left <= 0)
        {
            moved = true;
            gameSoundSoftly(o.who == PLAYER_DAD ? SOUND_DAD_STEP : SOUND_MOA_STEP);
            if (++o.right == MATHS_QUESTIONS)
            {
                o.stuck = false;
                cameHome(o.who);
            }
            else
                startRacer(o);
        }
        else if (o.slow && !o.stuck && o.spent > o.usual) // a wrong one: they stand still for a while
        {
            moved = o.stuck = true;
            gameSoundSoftly(o.who == PLAYER_DAD ? SOUND_DAD_SLIP : SOUND_MOA_SLIP);
        }
    }
    return moved;
}

void mathsTick()
{
    const bool going = screen == SCR_MATHS_BLITZ || screen == SCR_MATHS_DUEL;
    const unsigned long now = millis(), passed = going && tickedAt ? now - tickedAt : 0;
    tickedAt = going ? max(1UL, now) : 0;
    if (screen == SCR_MATHS_READY)
    {
        if (!due(countAt))
            return;
        lastInteraction = millis();
        if (--count)
        {
            drawScreen(false);
            countAt = later(COUNT_MS - 300); // (an update of the panel takes the rest)
        }
        else
        {
            countAt = 0;
            goTo(rounds.way == WAY_BLITZ ? SCR_MATHS_BLITZ : SCR_MATHS_DUEL);
            barAt = later(BAR_EVERY_MS);
        }
        return;
    }
    if (!going && screen != SCR_MATHS_PRACTICE)
        return;

    Round &r = rounds;
    r.onQuestion += passed;
    r.left -= r.way == WAY_BLITZ ? passed : 0;
    r.raced += r.way == WAY_DUEL ? passed : 0;
    if (screen == SCR_MATHS_DUEL && !finishAt && r.right < MATHS_QUESTIONS)
    {
        moved = race(passed) || moved;
        if (r.homeCount == 2)
            finishAt = later(FINISH_MS), nextAt = 0;
    }
    if (pxPressed) // one update at a time
        return;
    if (moved)
    {
        moved = false;
        drawScreen(false);
    }
    else if (due(finishAt))
        endRound();
    else if (due(nextAt))
        nextQuestion();
    else if (screen == SCR_MATHS_BLITZ && due(barAt) && !nextAt && r.left > -(long)BAR_EVERY_MS)
    {
        barAt = later(BAR_EVERY_MS);
        drawScreen(false);
    }
}

// ---- Saving --------------------------------------------------------------------------------------

void mathsLoad(Preferences &p)
{
    uint8_t in[MATHS_BYTES];
    saved();
    if (p.isKey("maths") && p.getBytesLength("maths") == MATHS_BYTES)
        mathsUnpack(scores, in, p.getBytes("maths", in, sizeof(in)));
}

bool mathsChanged()
{
    return changed;
}

void mathsSave(Preferences &p)
{
    uint8_t out[MATHS_BYTES];
    mathsPack(scores, out);
    p.putBytes("maths", out, sizeof(out));
    changed = false;
}

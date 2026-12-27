#include "maths_game.h"

#include "cheer.h"
#include "games.h"
#include "level_map.h"
#include "maths_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "touch_catch.h"

static const long BLITZ_MS = 60000;
static const unsigned long RIGHT_MS = 800;       // a right answer is seen this long in "Öva"...
static const unsigned long RIGHT_QUICK_MS = 400; // ...and against the clock
static const unsigned long WRONG_MS = 1500;      // there, the right one is shown instead...
static const unsigned long WRONG_QUICK_MS = 800; // ...but in "Blixt" it mustn't stop her
static const unsigned long BAR_EVERY_MS = 2000, WORD_MS = 400, FINISH_MS = 900;

static MathsScores scores;
static bool changed = false, scoresReady = false;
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
    int ticks;                     // still to be heard before it's up
    MathsBlitz blitz;              // and her points
    int record;                    // hers there before this round
    bool past;                     // the last answer went past it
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
static unsigned long countAt = 0;  // the next picture of "ready, steady, go"
static int count = 0;              // which one it is, from 0
static unsigned long barAt = 0;
static unsigned long tickedAt = 0; // the clock goes while its screen is up
static int cupWon = 0, opened = 0;  // to tell her about: its level, and the one it opened
static MathsWay game = WAY_PRACTICE; // the one whose map is open
static enum Prize : uint8_t { PRIZE_CUP, PRIZE_ALL_TEN, PRIZE_CROWN } prize = PRIZE_CUP; // on SCR_MATHS_LEVEL
static int looksAt = 0;             // a locked level there; 0: she's at the chosen one
static MathsPodiumPage podium = {"", {}}; // after "Duell"
static MathsListPage list = {"", 1, 0, {}, false}; // after "Blixt"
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
    return s >= SCR_MATHS && s <= SCR_MATHS_MAP;
}

bool mathsWaits()
{
    return (nextAt || finishAt) && (screen == SCR_MATHS_PRACTICE || screen == SCR_MATHS_BLITZ || screen == SCR_MATHS_DUEL);
}

// ---- The screens --------------------------------------------------------------------------------

// How many more times it ticks: once a second for the last ten, and twice for the last three.
static int ticksIn(long left)
{
    return left <= 0 ? 0 : left <= 3000 ? (left + 499) / 500 : 6 + (left - 3000 + 999) / 1000;
}

static void tick()
{
    const int n = ticksIn(rounds.left);
    if (n >= rounds.ticks)
        return;
    rounds.ticks = n;
    if (n)
        gameSoundSoftly(n % 2 ? SOUND_TICK : SOUND_TOCK);
    else if (rounds.lit < 0) // she can still answer this one
        gameSoundSoftly(SOUND_TIME);
}

static int levelAt() // on the map
{
    return looksAt ? looksAt : saved().chosen[game];
}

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
    {
        int cups[WAYS];
        for (int i = 0; i < WAYS; i++)
            cups[i] = mathsCups(s, (MathsWay)i);
        pageMathsStart(cups);
        break;
    }
    case SCR_MATHS_PRACTICE:
    {
        MathsPracticePage p = {answers(), {}, r.asked, r.points, r.gained};
        memcpy(p.done, r.done, sizeof(p.done));
        pageMathsPractice(p);
        break;
    }
    case SCR_MATHS_READY:
        if (count)
            pxCounting(); // no full refresh in the middle of it
        if (count % 2 == 0)
            pxMoreSoon(); // the word grows
        pageMathsReady(min(count, READY_PICTURES - 1));
        break;
    case SCR_MATHS_BLITZ:
        pxCounting();
        if (r.lit >= 0) // the next one comes at once
            pxMoreSoon();
        pageMathsBlitz({answers(), (float)r.left / BLITZ_MS, &r.blitz, r.past});
        break;
    case SCR_MATHS_DUEL:
    {
        pxCounting();
        MathsDuelPage p = {answers(), {{PLAYER_STAR, r.right, r.wrong >= 0}}, mathsCrowned(s)};
        for (int i = 0; i < 2; i++)
            p.lane[i + 1] = {r.racer[i].who, r.racer[i].right, r.racer[i].stuck};
        pageMathsDuel(p);
        break;
    }
    case SCR_MATHS_END:
        if (r.way == WAY_PRACTICE)
            pageMathsResult(r.right, r.points, cupFill(r.level), mathsCrowned(s));
        else if (r.way == WAY_BLITZ)
        {
            list.crown = mathsCrowned(s);
            pageMathsList(list);
        }
        else
            pageMathsPodium(podium);
        break;
    case SCR_MATHS_LEVEL:
        if (prize == PRIZE_CUP)
            pageMathsLevel(cupWon, opened);
        else if (prize == PRIZE_ALL_TEN)
            pageMathsAllTen(game);
        else
            pageMathsCrown();
        break;
    default: pageMathsMap(s, game, levelAt()); break;
    }
    pxShow(full);
}

// ---- A round ------------------------------------------------------------------------------------

// The cup for this level, if she didn't have it: for so many points in "Öva", or for this round.
static void won(int points = 0)
{
    MathsScores &s = saved();
    const int open = s.open[rounds.way];
    changed = true;
    if (points ? mathsEarn(s, rounds.level, points) : mathsWin(s, rounds.level, rounds.way))
        cupWon = rounds.level, opened = s.open[rounds.way] > open ? s.open[rounds.way] : 0;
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
    count = 0;
    readySound(0);
    goTo(SCR_MATHS_READY);
    countAt = later(0);
}

static void startRound(MathsWay way)
{
    rounds = {};
    rounds.on = true;
    rounds.way = game = way;
    rounds.level = saved().chosen[way];
    rounds.left = BLITZ_MS;
    rounds.ticks = ticksIn(10000) + 1;
    rounds.record = mathsBest(saved(), rounds.level, PLAYER_STAR);
    static const MathsPlayer OTHERS[] = {PLAYER_DAD, PLAYER_MOA};
    for (int i = 0; i < 2; i++)
    {
        rounds.racer[i].who = OTHERS[i];
        startRacer(rounds.racer[i]);
    }
    ask();
    goToRound();
}

static void onPodium(int i, MathsPlayer who, int score)
{
    podium.place[i].who = who;
    podium.place[i].score = score;
}

// The podium's order: by score, and with the same score she is first.
static void sortPodium()
{
    for (int i = 1; i < PLAYERS; i++)
        for (int k = i; k > 0 && (podium.place[k].score > podium.place[k - 1].score ||
                                  (podium.place[k].score == podium.place[k - 1].score && podium.place[k].who == PLAYER_STAR)); k--)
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
        cheer(r.right == MATHS_QUESTIONS ? SOUND_FIRST : r.right >= MATHS_QUESTIONS / 2 ? SOUND_SECOND : SOUND_THIRD,
              r.right == MATHS_QUESTIONS);
    }
    else if (r.way == WAY_BLITZ)
    {
        const int points = r.blitz.points;
        if (points > mathsBest(s, r.level, PLAYER_DAD))
            won();
        const bool record = mathsRecord(s, r.level, PLAYER_STAR, points);
        changed = true;
        list.level = r.level;
        list.count = mathsList(s, r.level, points, list.row);
        int place = 0; // among her own, from 0
        for (int i = 0; !list.row[i].now; i++)
            place += list.row[i].who == PLAYER_STAR;
        place = record ? 0 : max(place, 1);
        list.shout = shoutFor(place, record);
        cheerFor(place, record);
    }
    else
    {
        onPodium(0, PLAYER_STAR, r.right);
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
        const int place = placeOf(PLAYER_STAR);
        podium.shout = shoutFor(place, false);
        cheerFor(place, false);
        if (!place)
            won();
        mathsRaced(s, !place), changed = true;
    }
    goTo(SCR_MATHS_END);
    gameLeft(); // saves it already
}

// The highscore list of the level she's at, from the map.
static void showList()
{
    rounds.way = WAY_BLITZ;
    list.shout = tr(S_MATHS_LIST);
    list.level = levelAt();
    list.count = mathsList(saved(), list.level, -1, list.row);
    goTo(SCR_MATHS_END);
}

static void showPrize(Prize p)
{
    prize = p;
    cheer(p == PRIZE_CUP ? SOUND_FIRST : SOUND_FANFARE, true);
    goTo(SCR_MATHS_LEVEL);
}

// For the cup she has just won.
static void showCup()
{
    showPrize(mathsCups(saved(), game) == MATHS_LEVELS ? PRIZE_ALL_TEN : PRIZE_CUP);
}

// Out of a round: to the map again, but first the cup if she has won one.
static void leaveRound()
{
    rounds.on = false;
    nextAt = finishAt = countAt = 0;
    if (cupWon)
        showCup();
    else
        goTo(SCR_MATHS_MAP);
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
        gameSound(r.way == WAY_BLITZ ? SOUND_OOPS : SOUND_WRONG);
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
        r.points += r.gained;
        if (!timed)
            won(r.gained);
    }
    if (r.way == WAY_BLITZ)
    {
        const int before = r.blitz.points;
        mathsBlitz(r.blitz, r.level, r.correct, r.onQuestion);
        r.past = r.record && before <= r.record && r.blitz.points > r.record;
        if (r.correct)
            blitzSound(r.right, r.blitz.times, r.blitz.quick, r.blitz.up || r.past);
    }
    else if (r.correct && r.way == WAY_DUEL)
        gameSound(SOUND_GALLOP, r.right);
    else if (r.correct)
        gameSound(SOUND_RIGHT, max(r.streak, 1));
    if (!timed)
        r.done[r.asked] = !r.tried;
    r.asked++;
    if (r.way == WAY_DUEL && r.right == MATHS_QUESTIONS)
        cameHome(PLAYER_STAR);
    drawScreen(false);
    nextAt = later(!timed ? RIGHT_MS : r.correct ? RIGHT_QUICK_MS : r.way == WAY_BLITZ ? WRONG_QUICK_MS : WRONG_MS); // from when it's seen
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
    if (r.way != WAY_PRACTICE && r.correct) // until the next one can be answered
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
    if (cupWon)
        showCup();
    else
        goTo(SCR_MATHS);
}

void mathsTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    MathsScores &s = saved();
    switch (screen)
    {
    case SCR_MATHS:
        if (id == T_BACK)
            goTo(SCR_GAMES);
        else if (spot == SPOT_CROWN) // to see it again
            showPrize(PRIZE_CROWN);
        else
        {
            game = (MathsWay)spot, looksAt = 0;
            goTo(SCR_MATHS_MAP);
        }
        break;
    case SCR_MATHS_MAP:
        if (id == T_BACK)
            goTo(SCR_MATHS);
        else if (spot == SPOT_MAP_LIST)
            showList();
        else if (spot == SPOT_MAP_CUP) // the same
            showPrize(PRIZE_ALL_TEN);
        // She goes there first; a second tap, or the button, plays it. A locked one is only looked at.
        else if (spot < MATHS_LEVELS && spot + 1 != levelAt())
        {
            looksAt = spot < s.open[game] ? 0 : spot + 1;
            if (!looksAt)
                s.chosen[game] = spot + 1, changed = true;
            drawScreen(false);
        }
        else if (!looksAt)
            startRound(game);
        break;
    case SCR_MATHS_END:
        leaveRound();
        break;
    case SCR_MATHS_LEVEL:
        if (cupWon && prize == PRIZE_ALL_TEN && mathsCrowned(s)) // it was the very last one
        {
            showPrize(PRIZE_CROWN);
            break;
        }
        if (cupWon && cupWon < s.open[game])
            s.chosen[game] = cupWon + 1, changed = true;
        // To the map, where the way ahead is open now; or she looked at the crown from the start.
        goTo(prize == PRIZE_CROWN && !cupWon ? SCR_MATHS : SCR_MATHS_MAP);
        cupWon = 0;
        break;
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
        if (++count < READY_PICTURES)
        {
            const bool grown = count % 2;
            if (!grown)
                readySound(count / 2);
            drawScreen(false); // (0.3 s)
            countAt = later(grown ? WORD_MS : 0);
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
    if (r.way == WAY_BLITZ)
        tick();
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
    if (p.isKey("maths") && p.getBytesLength("maths") <= sizeof(in))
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

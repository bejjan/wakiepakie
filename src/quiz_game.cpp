#include "quiz_game.h"

#include "cheer.h"
#include "game_pages.h"
#include "games.h"
#include "memory_pages.h"
#include "pixel_panel.h"
#include "quiz_questions.h"
#include "rtttl.h"
#include "screens.h"

static const unsigned long CHANCE_MS = 2500; // "Nu får du chansen!", and then the question again
static const unsigned long TUNE_AFTER_MS = 500;

static QuizMemory memory;
static bool memoryReady = false, changed = false;

static QuizMemory &saved()
{
    if (!memoryReady)
        quizReset(memory);
    memoryReady = true;
    return memory;
}

static unsigned long later(unsigned long ms) { return max(1UL, millis() + ms); }

static bool due(unsigned long at) { return at && (long)(millis() - at) >= 0; }

static long below(long n) { return random(n); }

// ---- The game ------------------------------------------------------------------------------------

// What's going on. Mom's go on to the next by themselves after a while.
enum QuizStep : uint8_t
{
    STEP_PICKS, // she (or the cat) picks a place, or answers
    STEP_ANSWERS,
    STEP_CHANCE, // the same, after the other one was wrong
    STEP_MOM_LOOKS,
    STEP_MOM_PRESSES,
    STEP_MOM_THINKS,
    STEP_MOM_ANSWERED,
};
static const uint16_t STEP_MS[] = {0, 0, CHANCE_MS, 1200, 600, 2000, 1200};

// The one that's going on waits as it was, until another way to play or another level is chosen. 0 is the star, 1 the other.
static struct
{
    bool on;
    QuizWay way;
    QuizLevel level;
    bool sheStarted;
    uint8_t turn; // whose place it is
    uint8_t stars[2];
    uint8_t topic[QUIZ_CATEGORIES];
    uint8_t place[QUIZ_PLACES]; // QuizPlayer
    struct
    {
        bool open; // it's this question, however often she goes back to the board
        uint8_t question, order[QUIZ_ANSWERS];
    } ask[QUIZ_PLACES];
    int8_t at;            // the place whose question is up, -1: none
    int8_t wrong, chosen; // in it, on the screen; -1: none
    uint16_t played;      // the tunes
    QuizAnswerPage answer; // the latest
} game;
static QuizStep step = STEP_PICKS;
static unsigned long nextAt = 0; // the next step
static int8_t momPicks = -1;
static const char *line = nullptr; // what dad says about a question; nullptr: the question
static QuizLook look = LOOKS_HAPPY;
static MemoryResult lastResult[QUIZ_WAYS];
static bool lastStarted[QUIZ_WAYS], playedBefore[QUIZ_WAYS], newRecord = false;

static QuizPlayer playerOf(int i)
{
    return !i ? PLAYS_STAR : game.way == QUIZ_MOM ? PLAYS_MOM : game.way == QUIZ_TWO ? PLAYS_CAT : PLAYS_NOBODY;
}

static int answers() { return game.wrong < 0 ? game.turn : !game.turn; } // who does, 0 or 1

static bool isMom(int i) { return i && game.way == QUIZ_MOM; }

static uint16_t placesLeft()
{
    uint16_t left = 0;
    for (int i = 0; i < QUIZ_PLACES; i++)
        left |= (game.place[i] == NOT_PLAYED) << i;
    return left;
}

static int starsAt(int place) { return quizStars(game.level, place); }

static int slotAt(int place) { return quizSlot(game.level, game.topic[place % QUIZ_CATEGORIES], starsAt(place)); }

static const QuizQuestion &questionAt(int place) { return QUIZ_QUESTIONS[QUIZ_FIRST[slotAt(place)] + game.ask[place].question]; }

// One of a few, but not the same twice in a row.
static int another(int count, int8_t *last)
{
    int n = random(count - (*last >= 0 && count > 1));
    if (*last >= 0 && count > 1 && n >= *last)
        n++;
    return *last = n;
}

static void newGame(QuizWay way)
{
    game = {};
    game.on = true;
    game.way = way;
    game.level = saved().level;
    game.at = game.wrong = game.chosen = -1;
    game.sheStarted = way == QUIZ_ALONE || !playedBefore[way] || memorySheStarts(lastResult[way], lastStarted[way]);
    game.turn = !game.sheStarted;
    for (uint8_t &p : game.place)
        p = NOT_PLAYED;
    quizTopics(saved(), game.topic, below);
    changed = true;
    Serial.printf("Quiz: level %d, topics %d%d%d%d\n", game.level, game.topic[0], game.topic[1], game.topic[2], game.topic[3]); // (for testing)
}

static void enter(QuizStep s)
{
    step = s;
    nextAt = STEP_MS[s] ? later(STEP_MS[s]) : 0;
}

static void drawStep()
{
    drawScreen(false);
    if (nextAt)
        nextAt = later(STEP_MS[step]); // from when it's seen
}

// ---- The tunes -----------------------------------------------------------------------------------

static Step melody[64];
static int melodySteps = 0, melodyNotes = 0; // melodyNotes: how many of the drawn ones are black
static unsigned long melodyAt = 0, melodyFrom = 0, melodyMs = 0; // when it starts; since when it plays, 0: it doesn't

static void melodyStop()
{
    if (melodyFrom)
        audioStop();
    melodyAt = melodyFrom = 0;
    melodyNotes = 0;
}

static int melodyHere()
{
    return screen == SCR_QUIZ_ASK && game.at >= 0 ? questionAt(game.at).text[language].tune : -1;
}

static void melodyPlay()
{
    melodyAt = 0;
    const int which = melodyHere();
    if (which < 0)
        return;
    melodySteps = parseRtttl(QUIZ_TUNES[which], melody, sizeof(melody) / sizeof(*melody), nullptr);
    if (melodySteps <= 0)
        return;
    melodyMs = 1;
    for (int i = 0; i < melodySteps; i++)
        melodyMs += melody[i].ms;
    audioPlay(melody, melodySteps, false);
    melodyFrom = max(1UL, millis());
}

static void melodyTick()
{
    if (due(melodyAt))
        melodyPlay();
    if (!melodyFrom)
        return;
    lastInteraction = millis();
    const unsigned long since = millis() - melodyFrom;
    const int notes = min((unsigned long)QUIZ_NOTES, since * QUIZ_NOTES / melodyMs + 1);
    if (since >= melodyMs)
        melodyFrom = 0;
    if (notes != melodyNotes && !pxPressed)
    {
        melodyNotes = notes;
        drawScreen(false);
    }
}

// ---- Going on ------------------------------------------------------------------------------------

static void endGame()
{
    const QuizWay way = game.way;
    const MemoryResult r = game.stars[0] > game.stars[1] ? MEMORY_WON : game.stars[0] < game.stars[1] ? MEMORY_LOST : MEMORY_DRAW;
    QuizMemory::Played &p = saved().at[game.level];
    game.on = false;
    lastResult[way] = r, lastStarted[way] = game.sheStarted, playedBefore[way] = true;
    if (way == QUIZ_ALONE)
    {
        newRecord = p.record && game.stars[0] > p.record;
        p.record = max(p.record, game.stars[0]);
        cheer(newRecord ? SOUND_FIRST : SOUND_WON, true);
    }
    else
    {
        if (way == QUIZ_MOM)
            quizAdjust(p, r);
        const bool sad = way == QUIZ_MOM && r == MEMORY_LOST;
        cheer(sad ? SOUND_THIRD : r == MEMORY_DRAW ? SOUND_SECOND : SOUND_FIRST, !sad);
    }
    changed = true;
    goTo(SCR_QUIZ_END, true); // (without shadows of the board)
    gameLeft(); // saves it already
}

static void toBoard(bool first = false)
{
    if (!placesLeft())
    {
        endGame();
        return;
    }
    momPicks = -1;
    enter(isMom(game.at < 0 ? game.turn : answers()) ? STEP_MOM_LOOKS : STEP_PICKS);
    goTo(SCR_QUIZ_BOARD, first); // it's mostly black: with a full refresh when she comes from a white page
    if (nextAt)
        nextAt = later(STEP_MS[step]);
}

static QuizLook lookFor(const QuizQuestion &q)
{
    return q.pictures ? LOOKS_NEUTRAL : q.text[language].tune >= 0 ? LOOKS_HAPPY : LOOKS_THINKING;
}

// Somebody is to answer the question that's up. chance: the other one was wrong.
static void askNow(bool chance)
{
    static const Str CHANCE[] = {S_QUIZ_CHANCE_STAR, S_QUIZ_CHANCE_MOM, S_QUIZ_CHANCE_CAT};
    const int who = answers();
    const QuizQuestion &q = questionAt(game.at);
    const bool hasTune = q.text[language].tune >= 0;
    game.chosen = -1;
    line = !chance ? nullptr : tr(!who && game.way == QUIZ_MOM ? S_QUIZ_CHANCE_HER : CHANCE[playerOf(who)]);
    look = chance ? LOOKS_LAUGHING : lookFor(q);
    enter(isMom(who) ? STEP_MOM_THINKS : chance ? STEP_CHANCE : STEP_ANSWERS);
    if (hasTune)
        melodyAt = later(TUNE_AFTER_MS);
}

static void openPlace(int place)
{
    auto &a = game.ask[place];
    if (!a.open)
    {
        const int slot = slotAt(place), first = QUIZ_FIRST[slot], count = QUIZ_FIRST[slot + 1] - first;
        int8_t tunes[QUIZ_MOST];
        for (int i = 0; i < count; i++)
            tunes[i] = QUIZ_QUESTIONS[first + i].text[language].tune;
        uint16_t taken = 0; // (on the easy level all three in a column are from the same ones)
        for (int i = 0; i < QUIZ_PLACES; i++)
            if (game.ask[i].open && slotAt(i) == slot)
                taken |= 1 << game.ask[i].question;
        a.question = quizPick(saved(), slot, count, tunes, &game.played, below, taken);
        quizShuffle(a.order, below);
        a.open = changed = true;
    }
    if (place != game.at)
        game.wrong = -1;
    game.at = place;
    Serial.printf("Quiz: place %d, question %d, %s, answers %d%d%d\n", place, a.question,
                  questionAt(place).text[language].right, a.order[0], a.order[1], a.order[2]); // (for testing)
    melodyStop();
    askNow(false);
    pxZoom(quizBoxX(place), quizBoxY(place), QUIZ_BOX_W, QUIZ_BOX_H);
    goTo(SCR_QUIZ_ASK);
    if (melodyAt)
        melodyAt = later(TUNE_AFTER_MS); // from when it's seen
    if (nextAt)
        nextAt = later(STEP_MS[step]);
}

// It's over with this one: the right answer, and something to learn. who: got the stars, 0, 1 or -1.
static void showAnswer(int who)
{
    static const QuizLook RIGHT_LOOK[] = {LOOKS_SHOCKED, LOOKS_EXCITED, LOOKS_SURPRISED}, MOM_LOOK[] = {LOOKS_LAUGHING, LOOKS_EXCITED};
    static int8_t lastRight = -1, lastMom = -1;
    const int place = game.at;
    const QuizPlayer player = who < 0 ? PLAYS_NOBODY : playerOf(who);
    QuizAnswerPage &a = game.answer;
    a = {&questionAt(place), game.way == QUIZ_ALONE ? PLAYS_NOBODY : player, nullptr, LOOKS_HAPPY};
    if (player == PLAYS_MOM)
    {
        const int n = another(2, &lastMom);
        a.title = tr((Str)(S_QUIZ_MOM_RIGHT_1 + n)), a.look = MOM_LOOK[n];
    }
    else if (who >= 0)
    {
        const int n = another(3, &lastRight);
        a.title = tr((Str)(S_QUIZ_RIGHT_1 + n)), a.look = RIGHT_LOOK[n];
    }
    else if (game.way == QUIZ_ALONE)
        a.title = tr(S_QUIZ_ALONE_WRONG);
    else
        a.title = tr(S_QUIZ_NOBODY), a.look = LOOKS_SUSPICIOUS;
    if (who >= 0)
        game.stars[who] += starsAt(place);
    game.place[place] = player;
    game.at = game.wrong = game.chosen = -1;
    if (game.way != QUIZ_ALONE)
        game.turn = !game.turn;
    enter(STEP_PICKS);
    goTo(SCR_QUIZ_ANSWER);
}

static void answered(int where)
{
    const int who = answers();
    const bool right = !game.ask[game.at].order[where];
    melodyStop();
    if (right)
        gameSound(SOUND_RIGHT, 2 * starsAt(game.at));
    else
        gameSound(SOUND_DAD_SLIP);
    if (right || game.wrong >= 0 || game.way == QUIZ_ALONE)
    {
        showAnswer(right ? who : -1);
        return;
    }
    game.wrong = where;
    askNow(true);
    drawStep();
}

static void nextStep()
{
    static int8_t lastSays = -1;
    static const QuizLook SAYS_LOOK[] = {LOOKS_SUSPICIOUS, LOOKS_THINKING};
    switch (step)
    {
    case STEP_CHANCE: // she needs to see the question, too
        line = nullptr, look = lookFor(questionAt(game.at));
        enter(STEP_ANSWERS);
        break;
    case STEP_MOM_LOOKS:
        momPicks = game.at >= 0 ? game.at : quizMomPicks(placesLeft(), below);
        gameSound(SOUND_MOA_STEP);
        enter(STEP_MOM_PRESSES);
        break;
    case STEP_MOM_PRESSES:
        openPlace(momPicks);
        return;
    case STEP_MOM_THINKS:
    {
        const auto &a = game.ask[game.at];
        const int answer = quizMomAnswers(starsAt(game.at), saved().at[game.level].skill, game.wrong < 0 ? -1 : a.order[game.wrong], below);
        for (int i = 0; i < QUIZ_ANSWERS; i++)
            if (a.order[i] == answer)
                game.chosen = i;
        const int n = another(2, &lastSays);
        line = tr((Str)(S_QUIZ_MOM_SAYS_1 + n)), look = SAYS_LOOK[n];
        melodyStop();
        gameSound(SOUND_MOA_STEP);
        enter(STEP_MOM_ANSWERED);
        break;
    }
    case STEP_MOM_ANSWERED:
        answered(game.chosen);
        return;
    default:
        nextAt = 0;
        return;
    }
    drawStep();
}

// ---- Its screens ---------------------------------------------------------------------------------

bool quizScreen(ScreenId s) { return s >= SCR_QUIZ && s <= SCR_QUIZ_END; }

bool quizWaits()
{
    return (screen == SCR_QUIZ_BOARD || screen == SCR_QUIZ_ASK) && step >= STEP_MOM_LOOKS;
}

void quizOpen() { goTo(SCR_QUIZ); }

void drawQuiz()
{
    switch (screen)
    {
    case SCR_QUIZ: pageQuizStart(saved().level, saved().at[saved().level].record); break;
    case SCR_QUIZ_BOARD:
        pageQuizBoard({playerOf(1), playerOf(game.at < 0 ? game.turn : answers()), {game.stars[0], game.stars[1]}, game.level, game.topic, game.place,
                       !quizWaits(), step == STEP_MOM_PRESSES ? momPicks : -1});
        break;
    case SCR_QUIZ_ASK:
        pageQuizAsk({&questionAt(game.at), game.way == QUIZ_ALONE ? PLAYS_NOBODY : playerOf(answers()), game.ask[game.at].order, game.wrong, game.chosen, line, look,
                     melodyNotes, !quizWaits()});
        break;
    case SCR_QUIZ_ANSWER: pageQuizAnswer(game.answer); break;
    default:
        if (game.way == QUIZ_MOM)
            pageMemoryEnd(RIVAL_MOA, game.stars[0], game.stars[1]);
        else if (game.way == QUIZ_TWO)
            pageTwoEnd(game.stars[0], game.stars[1]);
        else
        {
            char small[40];
            int all = 0;
            for (int i = 0; i < QUIZ_PLACES; i++)
                all += starsAt(i);
            snprintf(small, sizeof(small), tr(S_QUIZ_STARS), game.stars[0], all);
            pageWon(newRecord ? SP_GAME_WON_DAD_EXCITED : SP_GAME_WON_DAD_LAUGH, tr(newRecord ? S_MATHS_NEW_RECORD : S_QUIZ_DONE), small);
        }
        break;
    }
}

void quizTarget(uint8_t id)
{
    const int spot = id - T_SPOT_0;
    switch (screen)
    {
    case SCR_QUIZ:
        if (id == T_BACK)
            goTo(SCR_GAMES);
        else if (spot >= 0 && spot < QUIZ_WAYS)
        {
            if (!game.on || game.way != spot || game.level != saved().level)
                newGame((QuizWay)spot);
            toBoard(true);
        }
        else if (spot >= SPOT_QUIZ_LEVEL && spot < SPOT_QUIZ_LEVEL + QUIZ_LEVELS)
        {
            if (saved().level != spot - SPOT_QUIZ_LEVEL)
                saved().level = (QuizLevel)(spot - SPOT_QUIZ_LEVEL), changed = true;
            drawScreen(false);
        }
        break;
    case SCR_QUIZ_BOARD:
        if (id == T_BACK)
            goTo(SCR_QUIZ);
        else if (spot >= 0 && spot < QUIZ_PLACES && !quizWaits())
            openPlace(game.wrong >= 0 ? game.at : spot); // somebody's second try can't be left for another one
        break;
    case SCR_QUIZ_ASK:
        if (id == T_BACK)
        {
            melodyStop();
            toBoard();
        }
        else if (spot == SPOT_QUIZ_PLAY)
        {
            if (step != STEP_MOM_ANSWERED)
                melodyStop(), melodyPlay();
            drawScreen(false);
        }
        else if (spot >= 0 && spot < QUIZ_ANSWERS && !quizWaits() && spot != game.wrong)
            answered(spot);
        break;
    case SCR_QUIZ_ANSWER: toBoard(); break; // or to the end
    default: goTo(SCR_QUIZ); break;
    }
}

void quizTick()
{
    if (screen != SCR_QUIZ_BOARD && screen != SCR_QUIZ_ASK)
    {
        nextAt = melodyAt = 0;
        return;
    }
    if (screen == SCR_QUIZ_ASK)
        melodyTick();
    if (pxPressed || !due(nextAt))
        return;
    lastInteraction = millis();
    nextStep();
}

void quizLeft() { melodyStop(); }

// ---- Saving --------------------------------------------------------------------------------------

void quizLoad(Preferences &p)
{
    uint8_t bytes[QUIZ_BYTES];
    const size_t size = p.isKey("quiz") ? p.getBytes("quiz", bytes, sizeof(bytes)) : 0;
    quizUnpack(memory, bytes, size);
    memoryReady = true;
}

bool quizChanged() { return changed; }

void quizSave(Preferences &p)
{
    uint8_t bytes[QUIZ_BYTES];
    quizPack(saved(), bytes);
    p.putBytes("quiz", bytes, sizeof(bytes));
    changed = false;
}

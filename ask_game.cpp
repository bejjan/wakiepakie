#include "ask_game.h"

#include "ask.h"
#include "game_pages.h"
#include "pixel_panel.h"
#include "screens.h"
#include "shake.h"

#include <mutex>

static const unsigned long THINK_MS = 1500;
static const unsigned long TURN_MS = 250; // between two pictures, at least (an update of the panel takes about as long)
static const int ROLL_AFTER_MS = 200;     // from the last swing
static const unsigned long SHAKEN_ONLY_MS = 10 * 60000UL; // without a tap for this long, it may be shaking in a bag: that doesn't keep it open
static const unsigned long AGAIN_MS = 3000; // from the answer until he asks her to shake again

static AskDeck deck;
static bool deckReady = false, deckChanged = false;
static int answer = ASK_WAITING, turn = 0;
static unsigned long answerAt = 0; // 0: he isn't thinking
static unsigned long turnAt = 0;
static unsigned long againAt = 0;  // 0: he has asked, or there's no answer
static bool again = false;         // his bubble, with the answer
static bool onlyBubble = false;    // it's all that changes
static int shownStep = 0, shownSide = 0; // of the ball

// The swings come from the sensor's task, and so do their sounds: the screen can take 0.3 s to change,
// and they shouldn't wait for it.
static std::mutex ballLock;
static AskBall ball = {};
static bool asking = false; // the swings count
static bool answered = false; // there's an answer on the screen
static Step slides[2][ASK_SLIDE], lastSound[ASK_SLIDE + ASK_ROLL_MAX]; // (one plays while the next is written)
static int slideAt = 0;

static unsigned long later(unsigned long ms) { return max(1UL, millis() + ms); }

static bool due(unsigned long at) { return at && (long)(millis() - at) >= 0; }

static void swung(int side, float speed)
{
    std::lock_guard<std::mutex> hold(ballLock);
    const int full = ASK_STEPS * ASK_SWINGS;
    if (!asking || !askSwing(ball, millis(), side))
        return;
    Serial.printf("Swing %d of %d: %s, %.0f degrees/s\n", ball.swings, full, side < 0 ? "left" : "right", speed);
    if (answered && !ball.begun) // the clock was only moved: he isn't interrupted
        return;
    slideAt = !slideAt;
    const bool last = ball.swings == full;
    Step *s = last ? lastSound : slides[slideAt];
    int n = askSlide(s, ball.swings, side, speed);
    if (last)
        n += askRoll(s + n, ROLL_AFTER_MS - ASK_SLIDE * s[0].ms);
    audioPlay(s, n, false);
}

static void hush() // only what's from here
{
    for (const Step *s : {slides[0], slides[1], lastSound})
        if (audioPosition(s, nullptr, nullptr))
            audioStop();
}

static AskBall ballNow()
{
    std::lock_guard<std::mutex> hold(ballLock);
    askCalm(ball, millis());
    return ball;
}

static void ballFor(bool anAnswer) // that's on the screen now, or the question
{
    std::lock_guard<std::mutex> hold(ballLock);
    if (anAnswer)
        askEmpty(ball);
    else
        ball = {};
    asking = true, answered = anAnswer;
}

void askOpen()
{
    answer = ASK_WAITING, answerAt = againAt = 0;
    shownStep = 0;
    again = false;
    ballFor(false);
    hush();
}

void askLeft()
{
    swingsWatch(nullptr); // (when this returns, none is on its way)
    askOpen();
}

bool askBusy()
{
    return screen == SCR_ASK && (shownStep || answerAt);
}

void drawAsk()
{
    if (askBusy() || onlyBubble)
        pxCounting(); // no full refresh in the middle of it
    if (shownStep)
        pageAskShaking(shownStep, shownSide, turn);
    else
        pageAsk(answer, turn, again);
}

void askTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        goTo(SCR_APPS);
        return;
    }
    askOpen(); // the ball, with an answer in it: back to the question
    drawScreen(false);
}

void askTick()
{
    if (screen != SCR_ASK)
        return;
    swingsWatch(swung);
    if (pxPressed) // one update at a time
        return;
    if (answerAt)
    {
        if (!due(answerAt) && !due(turnAt))
            return;
        const bool now = due(answerAt);
        if (now)
        {
            answerAt = 0;
            if (!deckReady)
                askShuffle(deck);
            deckReady = deckChanged = true;
            answer = askPick(deck, [](long n) -> long { return random(n); });
            again = false;
        }
        else
        {
            turn++;
            turnAt = later(TURN_MS);
            pxMoreSoon();
        }
        drawScreen(false);
        if (now)
        {
            int count;
            const Step *sound = askAnswerSound(answer, &count);
            audioPlay(sound, count, false);
            ballFor(true);
            againAt = later(AGAIN_MS); // from when it's seen
        }
        return;
    }

    // What's true right now: swings that came during the last update aren't drawn one by one.
    const AskBall b = ballNow();
    const int step = askStep(b);
    const bool filled = step == ASK_STEPS && shownStep == ASK_STEPS;
    if (due(againAt) || (againAt && step)) // if she stops halfway the answer comes back, with his bubble
    {
        againAt = 0;
        again = true;
        if (!step)
        {
            onlyBubble = true;
            drawScreen(false);
            onlyBubble = false;
            return;
        }
    }
    if (!filled && step == shownStep && (!step || b.side == shownSide))
        return;
    if (step && !due(turnAt) && shownStep)
        return;
    if (millis() - touchedAt < SHAKEN_ONLY_MS)
        lastInteraction = millis();
    shownStep = step, shownSide = b.side;
    turn++;
    turnAt = later(TURN_MS);
    if (filled)
    {
        shownStep = 0;
        answer = ASK_THINKING;
        again = false; // he has been asked
        answerAt = later(THINK_MS);
    }
    if (step)
        pxMoreSoon();
    drawScreen(false);
}

// ---- Saving --------------------------------------------------------------------------------------

void askLoad(Preferences &p)
{
    AskDeck saved;
    deckReady = p.isKey("asked") && p.getBytesLength("asked") == sizeof(saved) &&
                p.getBytes("asked", &saved, sizeof(saved)) == sizeof(saved) && askGood(saved);
    if (deckReady)
        deck = saved;
}

bool askChanged()
{
    return deckChanged;
}

void askSave(Preferences &p)
{
    p.putBytes("asked", &deck, sizeof(deck));
    deckChanged = false;
}

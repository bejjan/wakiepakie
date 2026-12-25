// The papers she draws on in "Rita" (design Update 109): lines and filled shapes, each also mirrored, the
// pen while the finger moves, and how a paper is saved. The recipe is the design's tools/magi_rules.py,
// step by step. No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stdint.h>

typedef float real; // (the design's papers come out the same as with doubles, in every cell)

const int PAPER_N = 150; // cells each way, with its black edge: 1..148 can be drawn on

enum Fill : uint8_t
{
    FILL_BLACK,
    FILL_CHECKED, // the patterns follow the paper, so two strokes meet without a seam
    FILL_DOTTED,
    FILL_WHITE,
    FILLS,              // to choose from
    FILL_ERASE = FILLS, // as if nothing had been drawn there: the help lines are back
};

struct Paper
{
    uint8_t black[PAPER_N][(PAPER_N + 7) / 8];
    uint8_t touched[PAPER_N][(PAPER_N + 7) / 8]; // drawn on, if only with white: no help lines there
    uint16_t strokes; // made on it so far. The wand draws by that number: undo, and the same line comes out the same
};
inline bool paperBit(const uint8_t row[], int x) { return row[x / 8] >> (x % 8) & 1; }
bool paperBlank(const Paper &p); // nothing black on it
void paperPut(Paper &p, int x, int y, bool black);

struct Spot
{
    real x, y; // the middle of cell (x, y) is (x + 0.5, y + 0.5)
};

// Draws on a paper; everything as many times as the mirror says.
class Ink
{
public:
    Ink(Paper &paper, int copies); // 1, or 2 (left and right), or 4, 10 or 16 around the middle
    // Through the points, with round ends.
    void line(const Spot *p, int n, real width, Fill fill, bool closed = false);
    // Filled, and then a black line around it (outline 0: none).
    void shape(const Spot *p, int n, Fill fill, real outline);

private:
    Spot copy(Spot s, int i) const;
    void add(Spot a, Spot b, real r);
    void put(Fill fill);
    Paper &paper;
    int copies;
    real c[16], s[16];
};

// The dotted help lines of the mirror, one dot at a time; false: there are no more. n: 0, 1, 2...
bool helpDot(int copies, int n, int *x, int *y);

// The pen, the eraser and the thin line of the wand, while the finger moves. The touch points' corners are
// cut, so the last bit of the line changes when the next point comes. What stays is drawn on the paper.
struct Pen
{
    int points;    // of this stroke
    Spot last[2];  // the last one last
    real width;
    Fill fill;
};
void penStart(Pen &pen, real width, Fill fill);
void penMove(Pen &pen, Ink &ink, Spot to); // on the paper to keep
void penTail(const Pen &pen, Ink &ink);    // from there to the finger, on a copy of it (or, at the end, on it)

// Cuts each corner of the line, three times: n points in, the number out returned. out has room for 8 * n.
int smoothLine(const Spot *in, int n, Spot *out);

// ---- Saving ----------------------------------------------------------------------------------------
// Each cell is guessed from those before it, and only what the guess didn't say takes room: a drawing is
// 0.5 - 1.5 kB instead of the 5.5 of the two pictures.
const int PAPER_BYTES = 6000;                               // at most (that's noise)
int paperPack(const Paper &p, uint8_t *out);                // returns how many; 0: more than that, or no memory
bool paperUnpack(Paper &p, const uint8_t *saved, int size); // false: that's no paper, and p is a new one

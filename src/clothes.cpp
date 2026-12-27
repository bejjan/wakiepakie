#include "clothes.h"

static const PxWear NO = WEAR_COUNT;

// From the top, the first row that fits. below: it feels colder than this. In snow it's the second
// row at the latest. Rain doesn't change the two coldest.
static const struct
{
    int below;
    PxWear dry[CLOTHES_MAX], wet[CLOTHES_MAX];
} ROWS[] = {
    {-9, {WEAR_MOSSA, WEAR_HALSDUK, WEAR_VANTAR, WEAR_OVERALL}, {WEAR_MOSSA, WEAR_HALSDUK, WEAR_VANTAR, WEAR_OVERALL}},
    {3, {WEAR_MOSSA, WEAR_VANTAR, WEAR_OVERALL, WEAR_KANGOR}, {WEAR_MOSSA, WEAR_VANTAR, WEAR_OVERALL, WEAR_KANGOR}},
    {10, {WEAR_MOSSA, WEAR_TROJA, WEAR_JACKA, WEAR_SKOR}, {WEAR_MOSSA, WEAR_TROJA, WEAR_REGNJACKA, WEAR_STOVLAR}},
    {17, {WEAR_TROJA, WEAR_JACKA, WEAR_SKOR, NO}, {WEAR_TROJA, WEAR_REGNJACKA, WEAR_STOVLAR, NO}},
    {21, {WEAR_T_SHIRT, WEAR_TROJA, WEAR_SKOR, NO}, {WEAR_T_SHIRT, WEAR_REGNJACKA, WEAR_STOVLAR, NO}},
    {1000, {WEAR_T_SHIRT, WEAR_SHORTS, WEAR_KEPS, WEAR_SKOR}, {WEAR_T_SHIRT, WEAR_SHORTS, WEAR_REGNJACKA, WEAR_STOVLAR}},
};
static const int SNOW_ROW = 1, LAST_ROW = sizeof(ROWS) / sizeof(ROWS[0]) - 1;

int clothesFor(const Outside &o, PxWear out[CLOTHES_MAX])
{
    int row = 0;
    while (row < LAST_ROW && o.coldest >= ROWS[row].below && !(o.snow && row == SNOW_ROW))
        row++;
    int n = 0;
    for (PxWear w : o.rain ? ROWS[row].wet : ROWS[row].dry)
        if (w != NO)
            out[n++] = w;
    if (row == LAST_ROW && !o.rain && o.sun)
        out[n - 1] = WEAR_SOLGLASOGON; // instead of the shoes
    return n;
}

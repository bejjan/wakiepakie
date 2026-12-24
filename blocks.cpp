#include "blocks.h"

#include <string.h>

// The six rows of each level, a letter for each block and A for the smiling one. After it, the fewest
// moves it takes: they get harder. From the design (its gen_spel.mjs).
static const char *const LEVELS[] = {
    "..C..." "..C.F." "..AAF." "......" "DD...B" "..EE.B", // 2
    ".DD..." "...EEE" ".AA.F." "...BF." "..CBGG" "HHCB..", // 3
    "E....." "EFF.DC" "E.AADC" "....DB" ".....B" ".....B", // 3
    "HBB..." "H.C.FF" "AAC.G." "IIC.G." "JJ.EEE" "DD....", // 4
    "BB.CC." "...DF." ".AADF." ".I.E.H" ".I.E.H" "GG.E.H", // 4
    "......" "...BF." "AA.BF." "....F." "DD...." ".CCEE.", // 5
    "E.DGGG" "E.D..F" "E.AA.F" "J..II." "J...CH" "..BBCH", // 5
    "HLL.II" "HGG.B." "HDAABF" ".D...F" ".CCCKK" ".EEEJJ", // 6
    "...GEE" "...G.I" "AA.C.I" "..BCDF" "..B.DF" "HHH..F", // 6
    "JJCKK." "..CID." "GAAID." "GBB..." "G..FEE" "HH.F..", // 7
    "D.EEF." "D...F." "AAI.F." "BCIH.." "BCGH.." "BCG.JJ", // 7
    "HH.EE." "J..FBI" "JAAFBI" "D...BI" "DCGGG." ".C....", // 8
    ".B..D." ".B..D." ".AA.D." ".EEHII" "G.CH.." "G.C.FF", // 8
    ".K.G.." ".K.GDC" "BAA.DC" "B.EFD." "I.EFHH" "I.JJ..", // 9
    "FCCC.." "F..LEE" "FAAL.K" ".IIHJK" "G..HJB" "G..DDB", // 9
    "..CCG." "E...GI" "EBAA.I" "EB.D.I" ".HHDJJ" ".FF...", // 10
    "L..HH." "L.BEDJ" "AABEDJ" ".GGFFC" "III..C" "...KKK", // 10
    "....B." "....B." "AAD.BG" "CED..G" "CEFHH." "..F...", // 11
    ".IIIEE" "...HH." "AAFB.." "..FB.G" "JJDDDG" ".CC...", // 11
    "DDIH.K" "..IH.K" "CAAHEF" "CGGGEF" "..B.E." "..B.JJ", // 12
    "F.BBB." "F.ID.H" "AAIDKH" "....KG" ".CCCKG" ".EE.JJ", // 12
    "G.HHH." "G.I.F." "AAI.FJ" ".E..DJ" ".ECCD." "BBB...", // 13
    "FFKKD." "..IID." "JAA.D." "J.BB.." ".CHEEE" ".CHGG.", // 14
    "ELLL.." "EFFFHD" ".AAGHD" "JC.G.D" "JC.II." "KK.BBB", // 15
};

int blocksLevels()
{
    return sizeof(LEVELS) / sizeof(*LEVELS);
}

void blocksStart(Blocks &b, int level)
{
    const char *map = LEVELS[level % blocksLevels()];
    memset(&b, 0, sizeof(b));
    for (int i = 0; i < BLOCKS_SIDE * BLOCKS_SIDE; i++)
    {
        if (map[i] == '.')
            continue;
        int n = map[i] - 'A';
        Block &k = b.block[n];
        if (!k.length++)
            k.x = i % BLOCKS_SIDE, k.y = i / BLOCKS_SIDE;
        else
            k.across = i / BLOCKS_SIDE == k.y;
        if (n >= b.count)
            b.count = n + 1;
    }
}

int blockAt(const Blocks &b, int x, int y)
{
    for (int i = 0; i < b.count; i++)
    {
        const Block &k = b.block[i];
        int along = k.across ? x - k.x : y - k.y;
        if ((k.across ? y == k.y : x == k.x) && along >= 0 && along < k.length)
            return i;
    }
    return -1;
}

void blockReach(const Blocks &b, int block, int *first, int *last)
{
    const Block &k = b.block[block];
    const int end = BLOCKS_SIDE + (block == 0);
    auto empty = [&](int along) {
        return along >= 0 && along < end && blockAt(b, k.across ? along : k.x, k.across ? k.y : along) < 0;
    };
    *first = k.across ? k.x : k.y;
    *last = *first + k.length - 1;
    while (empty(*first - 1))
        --*first;
    while (empty(*last + 1))
        ++*last;
}

bool blockSlide(Blocks &b, int block, int x, int y)
{
    Block &k = b.block[block];
    uint8_t &at = k.across ? k.x : k.y;
    int first, last, to = k.across ? x : y;
    blockReach(b, block, &first, &last);
    if ((k.across ? y != k.y : x != k.x) || to < first || to > last || (to >= at && to < at + k.length))
        return false;
    if (b.slidCount == BLOCKS_UNDO_MAX) // the oldest is forgotten
        memmove(b.slid, b.slid + 1, --b.slidCount * sizeof(*b.slid));
    b.slid[b.slidCount++] = {(uint8_t)block, at};
    at = to < at ? to : to - k.length + 1;
    return true;
}

bool blocksUndo(Blocks &b)
{
    if (!b.slidCount)
        return false;
    Blocks::Slid was = b.slid[--b.slidCount];
    Block &k = b.block[was.block];
    (k.across ? k.x : k.y) = was.from;
    return true;
}

bool blocksWayOut(const Blocks &b)
{
    int first, last;
    blockReach(b, 0, &first, &last);
    return last == BLOCKS_SIDE;
}

bool blocksSolved(const Blocks &b)
{
    return b.block[0].x + b.block[0].length > BLOCKS_SIDE;
}

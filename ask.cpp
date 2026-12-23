#include "ask.h"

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

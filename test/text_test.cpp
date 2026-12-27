// Host test for the text helpers:
//   c++ -std=c++17 -iquote src test/text_test.cpp src/text.cpp -o build/text_test && build/text_test
#include "text.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main()
{
    // Capitalising the first letter, ASCII and Latin-1.
    char word[16];
    strcpy(word, "lördag");
    capitalizeFirst(word);
    assert(strcmp(word, "Lördag") == 0);
    strcpy(word, "åska");
    capitalizeFirst(word);
    assert(strcmp(word, "Åska") == 0);
    strcpy(word, "öl");
    capitalizeFirst(word);
    assert(strcmp(word, "Öl") == 0);
    strcpy(word, "28 nov");
    capitalizeFirst(word);
    assert(strcmp(word, "28 nov") == 0);
    word[0] = 0;
    capitalizeFirst(word); // empty is fine

    printf("text tests passed\n");
}

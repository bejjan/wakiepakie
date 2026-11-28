// Host test for the UTF-8 -> Latin-1 conversion:
//   c++ -std=c++17 -I. test/text_test.cpp text.cpp -o build/text_test && build/text_test
#include "text.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static char out[64];

static void check(const char *in, const char *expected)
{
    utf8ToLatin1(in, out, sizeof(out));
    if (strcmp(out, expected) != 0)
    {
        printf("FAIL: \"%s\"\n", in);
        assert(false);
    }
}

int main()
{
    check("Plain ASCII 09:30", "Plain ASCII 09:30");
    // å ä ö Å Ä Ö é are single Latin-1 bytes.
    check("Lördag 28 nov", "L\xF6rdag 28 nov");
    check("PÅ / AV", "P\xC5 / AV");
    check("åäöÅÄÖé", "\xE5\xE4\xF6\xC5\xC4\xD6\xE9");
    // Typographic stand-ins and unknowns.
    check("a – b — c", "a - b - c");
    check("“hej” ’x’", "\"hej\" 'x'");
    check("vänta…", "v\xE4nta...");
    check("snö ☃ 🎉", "sn\xF6 ? ?");
    // Malformed input never swallows the next character.
    check("a\xC3", "a?");
    check("a\xC3z", "a?z");
    check("\xA4x", "?x");

    // Output is bounded and always terminated.
    char small[4];
    size_t n = utf8ToLatin1("Gryningsljus", small, sizeof(small));
    assert(n == 3 && strcmp(small, "Gry") == 0);
    n = utf8ToLatin1("vänta…", small, sizeof(small));
    assert(n == 3 && small[3] == 0);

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

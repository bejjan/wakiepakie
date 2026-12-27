// Host test for the name days:
//   c++ -std=c++17 -iquote src test/name_days_test.cpp src/name_days.cpp src/text.cpp -o build/name_days_test && build/name_days_test
#include "name_days.h"
#include <assert.h>
#include <stdio.h>

static int day(const char *name)
{
    uint8_t m = 0, d = 0;
    assert(nameDayOf(name, &m, &d) == (m != 0));
    return m * 100 + d;
}

int main()
{
    // The first and last of each month that has one: all the days before it are there.
    assert(day("Svea") == 102 && day("Ivar") == 131 && day("Max") == 201 && day("Maria") == 228);
    assert(day("Albin") == 301 && day("Noa") == 331 && day("Harald") == 401 && day("Mariana") == 430);
    assert(day("Valborg") == 501 && day("Pernilla") == 531 && day("Gun") == 601 && day("Leif") == 630);
    assert(day("Aron") == 701 && day("Helena") == 731 && day("Per") == 801 && day("Arvid") == 831);
    assert(day("Samuel") == 901 && day("Helge") == 930 && day("Ragnar") == 1001 && day("Edit") == 1031);
    assert(day("Tobias") == 1102 && day("Anders") == 1130 && day("Oskar") == 1201 && day("Sylvester") == 1231);
    // New from 2027.
    assert(day("Eira") == 124 && day("Mio") == 605 && day("Vilgot") == 730 && day("Zackarias") == 1219);
    // The word that has one, with a small letter too; nothing but whole names.
    assert(day("farmor Åsa") == day("åsa") && day("Åsa") && day("Eva-Lena") == 0);
    assert(day("Sve") == 0 && day("Sveaa") == 0 && day("") == 0 && day("  ") == 0 && day("|") == 0 && day("Svea|Alfred") == 0);
    assert(day("Someone with far too long a word, abcdefghijklmnopqrstuvwxyz") == 0);
    puts("name day tests passed");
}

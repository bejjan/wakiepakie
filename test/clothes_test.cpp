// Host test for what to wear:
//   c++ -std=c++17 -iquote src test/clothes_test.cpp src/clothes.cpp -o build/clothes_test && build/clothes_test
#include "clothes.h"
#include <assert.h>
#include <stdio.h>
#include <string>

static const char *const NAMES[WEAR_COUNT] = {"halsduk", "jacka", "kängor", "keps", "mössa", "overall", "regnjacka",
                                              "shorts", "skor", "solglasögon", "stövlar", "t-shirt", "tröja", "vantar"};

static std::string wear(int coldest, const char *weather = "")
{
    std::string w = weather, s;
    PxWear out[CLOTHES_MAX];
    int n = clothesFor({coldest, w == "snow", w == "rain", w == "sun"}, out);
    for (int i = 0; i < n; i++)
        s += (i ? " " : "") + std::string(NAMES[out[i]]);
    return s;
}

int main()
{
    const std::string COLDEST = "mössa halsduk vantar overall", COLD = "mössa vantar overall kängor";
    assert(wear(-25) == COLDEST && wear(-10) == COLDEST && wear(-10, "snow") == COLDEST && wear(-10, "rain") == COLDEST);
    assert(wear(-9) == COLD && wear(2) == COLD && wear(2, "rain") == COLD && wear(6, "snow") == COLD);
    assert(wear(3) == "mössa tröja jacka skor" && wear(9) == wear(3));
    assert(wear(3, "rain") == "mössa tröja regnjacka stövlar");
    assert(wear(10) == "tröja jacka skor" && wear(16, "sun") == wear(10));
    assert(wear(16, "rain") == "tröja regnjacka stövlar");
    assert(wear(17) == "t-shirt tröja skor" && wear(20) == wear(17));
    assert(wear(20, "rain") == "t-shirt regnjacka stövlar");
    assert(wear(21, "sun") == "t-shirt shorts keps solglasögon");
    assert(wear(30) == "t-shirt shorts keps skor");
    assert(wear(21, "rain") == "t-shirt shorts regnjacka stövlar");
    puts("clothes tests passed");
}

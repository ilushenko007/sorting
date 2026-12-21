#include "ArrayInput.h"

#include <doctest.h>

#include <limits>
#include <ostream>

using namespace std;

TEST_CASE("Array input accepts signed integers, spaces and newlines")
{
    const auto parsed = parseArray("\t-2147483648 +2147483647\r\n0 -3 0 ");
    const vector<int> expected{numeric_limits<int>::min(), numeric_limits<int>::max(), 0, -3, 0};
    REQUIRE(parsed.has_value());
    CHECK(*parsed == expected);
}

TEST_CASE("Array input accepts one or twenty numbers")
{
    const auto single = parseArray("42");
    REQUIRE(single.has_value());
    CHECK(*single == vector<int>{42});

    const auto maximum = parseArray("1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20");
    REQUIRE(maximum.has_value());
    CHECK(maximum->size() == 20);
}

TEST_CASE("Array input rejects missing, malformed and out of range values")
{
    for (const string_view invalid : {"", " \t", "7 three 1", "3.5", "1,2", "+-1", "+", "2147483648", "-2147483649"}) {
        CAPTURE(invalid);
        CHECK_FALSE(parseArray(invalid).has_value());
    }
    CHECK_FALSE(parseArray("1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21").has_value());
}

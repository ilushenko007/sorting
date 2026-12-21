#include "TracePlayer.h"

#include <doctest.h>

using namespace std;

struct TracePlayerTests {
    TracePlayer player;
    const vector<Step> history{
        {{3, 1}, Operation::Start},
        {{3, 1}, Operation::Compare, 0, 0, 1},
        {{1, 3}, Operation::Finish, 2},
    };
};

TEST_CASE_FIXTURE(TracePlayerTests, "Seeking in an empty history is safe")
{
    player.seek(20);
    CHECK(player.current() == nullptr);
    CHECK(player.index() == 0);
    CHECK(player.size() == 0);
}

TEST_CASE_FIXTURE(TracePlayerTests, "Trace player can move forward and back")
{
    player.load(history);
    REQUIRE(player.current() != nullptr);
    CHECK(player.size() == history.size());
    CHECK(player.current()->numbers == history[0].numbers);

    player.seek(1);
    REQUIRE(player.current() != nullptr);
    CHECK(player.index() == 1);
    CHECK(player.current()->operation == Operation::Compare);
    CHECK(player.current()->secondIndex == 1);

    player.seek(0);
    REQUIRE(player.current() != nullptr);
    CHECK(player.index() == 0);
    CHECK(player.current()->operation == Operation::Start);
}

TEST_CASE_FIXTURE(TracePlayerTests, "Out of range seeking stops at the result and reloading resets the index")
{
    player.load(history);
    player.seek(100);
    REQUIRE(player.current() != nullptr);
    CHECK(player.index() == 2);
    CHECK(player.current()->operation == Operation::Finish);
    CHECK(player.current()->numbers == history[2].numbers);

    player.load(history);
    REQUIRE(player.current() != nullptr);
    CHECK(player.index() == 0);
    CHECK(player.current()->operation == Operation::Start);

    player.load({});
    CHECK(player.current() == nullptr);
    CHECK(player.size() == 0);
}

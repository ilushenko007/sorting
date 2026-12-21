#include "SortingAlgorithms.h"

#include <doctest.h>

#include <algorithm>
#include <limits>
#include <vector>

using namespace std;

struct SortingAlgorithmsTests {
    const vector<int> example{7, 3, 5, 1};
    const vector<int> sortedExample{1, 3, 5, 7};

    static void checkHistory(const vector<int>& input, const vector<Step>& history)
    {
        auto expected = input;
        sort(expected.begin(), expected.end());

        REQUIRE(history.size() >= 2);
        CHECK(history.front().operation == Operation::Start);
        CHECK(history.front().numbers == input);
        CHECK(history.back().operation == Operation::Finish);
        CHECK(history.back().numbers == expected);
        CHECK(history.back().sortedCount == input.size());
    }
};

TEST_CASE_FIXTURE(SortingAlgorithmsTests, "Selection sort records six comparisons and one swap")
{
    const auto history = SortingAlgorithms::selectionSort(example);
    checkHistory(example, history);
    CHECK(history.back().numbers == sortedExample);
    CHECK(ranges::count(history, Operation::Compare, &Step::operation) == 6);
    CHECK(ranges::count(history, Operation::Swap, &Step::operation) == 1);
}

TEST_CASE_FIXTURE(SortingAlgorithmsTests, "Insertion sort records the key, hole and first insertion")
{
    const auto history = SortingAlgorithms::insertionSort(example);
    checkHistory(example, history);
    CHECK(ranges::count(history, Operation::Shift, &Step::operation) == 5);

    REQUIRE(history.size() >= 5);
    CHECK(history[1].operation == Operation::SaveKey);
    CHECK(history[1].key == 3);
    CHECK(history[1].holeIndex == 1);
    CHECK(history[3].operation == Operation::Shift);
    CHECK(history[3].key == 3);
    CHECK(history[3].holeIndex == 0);
    CHECK(history[3].numbers[1] == 7);

    const vector<int> afterFirstInsertion{3, 7, 5, 1};
    CHECK(history[4].operation == Operation::Insert);
    CHECK(history[4].numbers == afterFirstInsertion);
    CHECK_FALSE(history[4].key.has_value());
    CHECK_FALSE(history[4].holeIndex.has_value());
}

TEST_CASE_FIXTURE(SortingAlgorithmsTests, "Both algorithms handle boundary and duplicate values")
{
    using Limits = numeric_limits<int>;
    const vector<vector<int>> inputs{
        {}, {42}, {4, 4, 4}, {-1, 0, -1}, {7, 5, 3, 1}, {Limits::max(), Limits::min()},
        {20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1},
    };

    for (const auto& input : inputs) {
        CAPTURE(input.size());
        checkHistory(input, SortingAlgorithms::selectionSort(input));
        checkHistory(input, SortingAlgorithms::insertionSort(input));
    }
}

TEST_CASE_FIXTURE(SortingAlgorithmsTests, "Sorted input needs no swaps or shifts")
{
    const auto selection = SortingAlgorithms::selectionSort(sortedExample);
    const auto insertion = SortingAlgorithms::insertionSort(sortedExample);
    CHECK(ranges::count(selection, Operation::Compare, &Step::operation) == 6);
    CHECK(ranges::count(selection, Operation::Swap, &Step::operation) == 0);
    CHECK(ranges::count(insertion, Operation::Compare, &Step::operation) == 3);
    CHECK(ranges::count(insertion, Operation::Shift, &Step::operation) == 0);
    REQUIRE_FALSE(insertion.empty());
    CHECK(insertion.back().numbers == sortedExample);
}

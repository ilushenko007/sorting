#include "QuizSession.h"

#include <doctest.h>

#include <ostream>

using namespace std;

struct QuizSessionTests {
    QuizSession session;
    const vector<Question> bank{
        {.id = "first", .topics = {"selection", "comparison"}, .level = 1, .answers = {"6"}},
        {.id = "second", .type = QuestionType::Multiple, .topics = {"insertion"}, .level = 2,
         .options = {"a", "b", "c", "d", "e"}, .correctChoices = {1, 3}},
        {.id = "third", .topics = {"insertion", "comparison"}, .level = 3, .answers = {"5"}},
    };
};

TEST_CASE_FIXTURE(QuizSessionTests, "Session selects by topics and maximum difficulty")
{
    const QuizSettings settings{.count = 1, .topics = {"insertion", "missing"}, .maximumLevel = 2,
                                .mode = QuizMode::Control};
    REQUIRE(session.start(bank, settings).has_value());
    REQUIRE(session.current());
    CHECK(session.current()->id == "second");
    CHECK(session.mode() == QuizMode::Control);
    CHECK(session.result().maximumPoints == 2);
    CHECK_FALSE(session.start(bank, {.count=2, .topics={"insertion"}, .maximumLevel=2}).has_value());
    REQUIRE(session.current());
    CHECK(session.current()->id == "second");
}

TEST_CASE_FIXTURE(QuizSessionTests, "Session accepts both answer types and computes weighted results")
{
    REQUIRE(session.start(bank, {.count = 3}).has_value());
    CHECK(session.result().unanswered == 3);
    CHECK(session.submit(" 6 ") == true);
    REQUIRE(session.current());
    CHECK(session.current()->id == "second");
    CHECK(session.submit(vector<size_t>{3, 1}) == true);
    CHECK(session.submit("4") == false);
    CHECK(session.current() == nullptr);
    CHECK_FALSE(session.submit("5").has_value());

    const auto result = session.result();
    CHECK(result.correct == 2);
    CHECK(result.incorrect == 1);
    CHECK(result.unanswered == 0);
    CHECK(result.points == 3);
    CHECK(result.maximumPoints == 6);
    CHECK(result.percentage() == doctest::Approx(50.0));
}

TEST_CASE_FIXTURE(QuizSessionTests, "An empty response does not advance and restarting resets results")
{
    REQUIRE(session.start(bank, {.count = 1}).has_value());
    CHECK_FALSE(session.submit(" \t").has_value());
    CHECK_FALSE(session.submit(vector<size_t>{1}).has_value());
    CHECK(session.result().unanswered == 1);
    CHECK(session.submit("6") == true);
    REQUIRE(session.start(bank, {.count = 2}).has_value());
    CHECK(session.result().correct == 0);
    CHECK(session.result().points == 0);
    CHECK(session.result().unanswered == 2);
}

TEST_CASE_FIXTURE(QuizSessionTests, "A deadline rejects a late answer and counts unanswered questions")
{
    using namespace chrono_literals;
    const QuizSession::Clock::time_point start{};
    REQUIRE(session.start(bank, {.count = 3, .timeLimit = 5s}, start).has_value());
    const auto remaining = session.timeLeft(start + 4500ms);
    REQUIRE(remaining.has_value());
    CHECK(remaining->count() == 1);
    CHECK(session.submit("6", start + 1s) == true);
    CHECK_FALSE(session.submit(vector<size_t>{1, 3}, start + 5s).has_value());
    CHECK(session.endReason() == QuizEnd::Timeout);
    CHECK(session.result().unanswered == 2);
    CHECK(session.result().points == 1);
    CHECK(session.result().maximumPoints == 6);
}

TEST_CASE_FIXTURE(QuizSessionTests, "A wrong answer can reach the limit without deducting unanswered points")
{
    REQUIRE(session.start(bank, {.count = 3, .errorLimit = 1}).has_value());
    CHECK(session.submit("wrong") == false);
    CHECK(session.endReason() == QuizEnd::ErrorLimit);
    CHECK(session.current() == nullptr);
    CHECK(session.result().incorrect == 1);
    CHECK(session.result().unanswered == 2);
}

TEST_CASE_FIXTURE(QuizSessionTests, "The wrong answer fraction must exceed rather than equal its limit")
{
    const auto now = QuizSession::Clock::now();
    auto extended = bank;
    extended.push_back({.id = "fourth", .topics = {"selection"}, .answers = {"a"}});
    REQUIRE(session.start(extended, {.count = 4, .wrongFraction = 0.5}, now).has_value());
    CHECK(session.submit("6", now) == true);
    CHECK(session.submit(vector<size_t>{2}, now) == false);
    CHECK_FALSE(session.endReason().has_value());
    CHECK(session.submit("wrong", now) == false);
    CHECK(session.endReason() == QuizEnd::WrongFraction);
    CHECK(session.result().unanswered == 1);
}

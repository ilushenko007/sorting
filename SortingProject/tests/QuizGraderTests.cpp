#include "QuizGrader.h"

#include <doctest.h>

using namespace std;

struct QuizGraderTests {
    Question open;
    Question multiple;

    QuizGraderTests()
    {
        open.answers = {"6", "six"};
        multiple.type = QuestionType::Multiple;
        multiple.correctChoices = {1, 3};
    }
};

TEST_CASE_FIXTURE(QuizGraderTests, "Open answers match an accepted string after trimming")
{
    CHECK(QuizGrader::isCorrect(open, " 6\t"));
    CHECK(QuizGrader::isCorrect(open, "six"));
    CHECK_FALSE(QuizGrader::isCorrect(open, "7"));
    CHECK_FALSE(QuizGrader::isCorrect(open, "SIX"));
    CHECK_FALSE(QuizGrader::isCorrect(open, " \t "));
    CHECK_FALSE(QuizGrader::isCorrect(multiple, "6"));
}

TEST_CASE_FIXTURE(QuizGraderTests, "Multiple choice requires the entire set in any order")
{
    CHECK(QuizGrader::isCorrect(multiple, vector<size_t>{1, 3}));
    CHECK(QuizGrader::isCorrect(multiple, vector<size_t>{3, 1}));
    CHECK_FALSE(QuizGrader::isCorrect(multiple, vector<size_t>{1}));
    CHECK_FALSE(QuizGrader::isCorrect(multiple, vector<size_t>{1, 3, 4}));
    CHECK_FALSE(QuizGrader::isCorrect(multiple, vector<size_t>{1, 1}));
    CHECK_FALSE(QuizGrader::isCorrect(open, vector<size_t>{1, 3}));
}

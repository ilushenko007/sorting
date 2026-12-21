#include "QuizGrader.h"

#include <algorithm>

using namespace std;

bool QuizGrader::isCorrect(const Question& question, string_view answer)
{
    constexpr string_view whitespace = " \t\r\n";
    const auto first = answer.find_first_not_of(whitespace);
    if (question.type != QuestionType::Open || first == string_view::npos) {
        return false;
    }
    const auto trimmed = answer.substr(first, answer.find_last_not_of(whitespace) - first + 1);
    return ranges::find(question.answers, trimmed) != question.answers.end();
}

bool QuizGrader::isCorrect(const Question& question, const vector<size_t>& choices)
{
    return question.type == QuestionType::Multiple && ranges::is_permutation(choices, question.correctChoices);
}

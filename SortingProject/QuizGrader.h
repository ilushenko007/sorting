#pragma once

#include "QuestionBank.h"

class QuizGrader {
public:
    static bool isCorrect(const Question& question, std::string_view answer);
    static bool isCorrect(const Question& question, const std::vector<std::size_t>& choices);
};

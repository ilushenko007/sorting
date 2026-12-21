#pragma once

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

enum class QuestionType { Open, Multiple };

struct Question {
    std::string id;
    QuestionType type = QuestionType::Open;
    std::vector<std::string> topics;
    int level = 1;
    std::string text;
    std::string hint;
    std::vector<std::string> answers;
    std::vector<std::string> options;
    // Номера вариантов начинаются с 1, как и в текстовом банке.
    std::vector<std::size_t> correctChoices;
};

class QuestionBank {
public:
    static constexpr std::size_t minOptions = 5;
    static constexpr std::size_t maxOptions = 9;

    static std::expected<std::vector<Question>, std::string> parse(std::string_view text);
};

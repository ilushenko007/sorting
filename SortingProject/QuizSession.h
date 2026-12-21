#pragma once

#include "QuestionBank.h"

#include <chrono>
#include <optional>

enum class QuizMode { Training, Control };
enum class QuizEnd { AllAnswered, Timeout, ErrorLimit, WrongFraction };

struct QuizSettings {
    std::size_t count = 5;
    std::vector<std::string> topics;
    int maximumLevel = 3;
    QuizMode mode = QuizMode::Training;
    std::optional<std::chrono::seconds> timeLimit = std::nullopt;
    std::optional<std::size_t> errorLimit = std::nullopt;
    std::optional<double> wrongFraction = std::nullopt;
};

struct QuizResult {
    std::size_t correct = 0;
    std::size_t incorrect = 0;
    std::size_t unanswered = 0;
    std::size_t points = 0;
    std::size_t maximumPoints = 0;

    double percentage() const;
};

class QuizSession {
public:
    using Clock = std::chrono::steady_clock;

    std::expected<void, std::string> start(const std::vector<Question>& bank, const QuizSettings& settings,
                                           Clock::time_point now = Clock::now());
    const Question* current() const;
    QuizMode mode() const;
    QuizResult result() const;
    std::optional<QuizEnd> endReason() const;
    std::optional<std::chrono::seconds> timeLeft(Clock::time_point now = Clock::now()) const;
    void updateTime(Clock::time_point now = Clock::now());
    std::optional<bool> submit(std::string_view answer, Clock::time_point now = Clock::now());
    std::optional<bool> submit(const std::vector<std::size_t>& choices,
                               Clock::time_point now = Clock::now());

private:
    bool recordAnswer(bool correct);
    void checkAnswerLimits();

    std::vector<Question> questions_;
    std::size_t position_ = 0;
    QuizMode mode_ = QuizMode::Training;
    QuizResult result_;
    std::optional<QuizEnd> endReason_;
    std::optional<Clock::time_point> deadline_;
    std::optional<std::size_t> errorLimit_;
    std::optional<double> wrongFraction_;
};

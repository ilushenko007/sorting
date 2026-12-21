#include "QuizSession.h"

#include "QuizGrader.h"

#include <algorithm>
#include <format>
#include <utility>

using namespace std;

namespace {

bool matches(const Question& question, const QuizSettings& settings)
{
    if (question.level > settings.maximumLevel) {
        return false;
    }
    return settings.topics.empty() || ranges::any_of(question.topics, [&](const string& topic) {
        return ranges::find(settings.topics, topic) != settings.topics.end();
    });
}

} // namespace

double QuizResult::percentage() const
{
    if (maximumPoints == 0) {
        return 0;
    }
    return 100.0 * static_cast<double>(points) / static_cast<double>(maximumPoints);
}

expected<void, string> QuizSession::start(const vector<Question>& bank, const QuizSettings& settings,
                                         Clock::time_point now)
{
    if (settings.count == 0 || settings.maximumLevel < 1 || settings.maximumLevel > 3) {
        return unexpected("Проверьте количество вопросов и уровень сложности.");
    }
    if ((settings.timeLimit && *settings.timeLimit <= chrono::seconds::zero())
        || (settings.errorLimit && *settings.errorLimit == 0)
        || (settings.wrongFraction && !(*settings.wrongFraction > 0 && *settings.wrongFraction < 1))) {
        return unexpected("Проверьте настройки завершения теста.");
    }

    vector<Question> selected;
    size_t maximumPoints = 0;
    for (const Question& question : bank) {
        if (matches(question, settings)) {
            selected.push_back(question);
            maximumPoints += static_cast<size_t>(question.level);
        }
        if (selected.size() == settings.count) {
            break;
        }
    }
    if (selected.size() != settings.count) {
        return unexpected(format("По этим настройкам доступно вопросов — {}.", selected.size()));
    }

    questions_ = move(selected);
    position_ = 0;
    mode_ = settings.mode;
    result_ = {.unanswered = questions_.size(), .maximumPoints = maximumPoints};
    endReason_.reset();
    deadline_ = settings.timeLimit ? optional{now + *settings.timeLimit} : nullopt;
    errorLimit_ = settings.errorLimit;
    wrongFraction_ = settings.wrongFraction;
    return {};
}

const Question* QuizSession::current() const
{
    return !endReason_ && position_ < questions_.size() ? &questions_[position_] : nullptr;
}

QuizMode QuizSession::mode() const
{
    return mode_;
}

QuizResult QuizSession::result() const
{
    return result_;
}

optional<QuizEnd> QuizSession::endReason() const
{
    return endReason_;
}

optional<chrono::seconds> QuizSession::timeLeft(Clock::time_point now) const
{
    if (!deadline_ || !current()) {
        return nullopt;
    }
    return max(chrono::seconds::zero(), chrono::ceil<chrono::seconds>(*deadline_ - now));
}

void QuizSession::updateTime(Clock::time_point now)
{
    if (current() && deadline_ && now >= *deadline_) {
        endReason_ = QuizEnd::Timeout;
    }
}

optional<bool> QuizSession::submit(string_view answer, Clock::time_point now)
{
    updateTime(now);
    const auto* question = current();
    if (!question || question->type != QuestionType::Open || answer.find_first_not_of(" \t\r\n") == string_view::npos) {
        return nullopt;
    }
    return recordAnswer(QuizGrader::isCorrect(*question, answer));
}

optional<bool> QuizSession::submit(const vector<size_t>& choices, Clock::time_point now)
{
    updateTime(now);
    const auto* question = current();
    if (!question || question->type != QuestionType::Multiple || choices.empty()) {
        return nullopt;
    }
    return recordAnswer(QuizGrader::isCorrect(*question, choices));
}

bool QuizSession::recordAnswer(bool correct)
{
    if (correct) {
        ++result_.correct;
        result_.points += static_cast<size_t>(questions_[position_].level);
    } else {
        ++result_.incorrect;
    }
    ++position_;
    --result_.unanswered;
    checkAnswerLimits();
    return correct;
}

void QuizSession::checkAnswerLimits()
{
    if (result_.unanswered == 0) {
        endReason_ = QuizEnd::AllAnswered;
    } else if (errorLimit_ && result_.incorrect >= *errorLimit_) {
        endReason_ = QuizEnd::ErrorLimit;
    } else if (wrongFraction_
               && static_cast<double>(result_.incorrect) / static_cast<double>(position_) > *wrongFraction_) {
        endReason_ = QuizEnd::WrongFraction;
    }
}

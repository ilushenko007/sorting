#pragma once

#include "QuizSession.h"

#include <filesystem>

class QuizResults {
public:
    static std::expected<void, std::string> append(const std::filesystem::path& path, QuizMode mode,
        const QuizResult& result, std::chrono::system_clock::time_point completedAt);
};

#pragma once

#include "QuestionBank.h"

#include <filesystem>

namespace QuizBankFile {

inline constexpr std::string_view demoPassword = "sorting-demo";

std::expected<std::vector<Question>, std::string> loadEncrypted(const std::filesystem::path& path, std::string_view password);
std::expected<void, std::string> encryptFile(const std::filesystem::path& source,
                                            const std::filesystem::path& destination, std::string_view password);
std::expected<void, std::string> decryptFile(const std::filesystem::path& source,
                                            const std::filesystem::path& destination, std::string_view password);

} // namespace QuizBankFile

#pragma once

#include <expected>
#include <string>
#include <string_view>

namespace BankCipher {

std::expected<std::string, std::string> encrypt(std::string_view text, std::string_view password);
std::expected<std::string, std::string> decrypt(std::string_view bank, std::string_view password);

} // namespace BankCipher

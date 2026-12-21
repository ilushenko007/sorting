#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <vector>

std::expected<std::vector<int>, std::string> parseArray(std::string_view text);

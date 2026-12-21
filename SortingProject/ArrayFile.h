#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <vector>

std::expected<std::string, std::string> loadArrayText(const std::filesystem::path& path);
std::expected<void, std::string> saveArrayText(const std::filesystem::path& path,
                                              const std::vector<int>& numbers);

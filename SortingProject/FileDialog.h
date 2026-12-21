#pragma once

#include <FL/Fl_Native_File_Chooser.H>

#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

// Путь при выборе файла, пустое значение при отмене, ошибка при сбое диалога.
inline std::expected<std::optional<std::filesystem::path>, const char*>
showFileDialog(Fl_Native_File_Chooser& dialog)
{
    const int result = dialog.show();
    if (result < 0) {
        return std::unexpected("Не удалось открыть диалог выбора файла.");
    }
    if (result != 0) {
        return std::nullopt;
    }

    const std::string_view filename = dialog.filename();
    return std::filesystem::path(std::u8string(filename.begin(), filename.end()));
}

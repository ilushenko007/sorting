#include "QuizResults.h"

#include <ctime>
#include <format>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

using namespace std;

namespace {

constexpr string_view header = "date_time\tmode\tcorrect\twrong\tunanswered\tscore\tmax_score\tpercent";

expected<string, string> resultLine(QuizMode mode, const QuizResult& result,
                                    chrono::system_clock::time_point completedAt)
{
    const time_t stamp = chrono::system_clock::to_time_t(completedAt);
    tm local{};
    if (localtime_s(&local, &stamp) != 0) {
        return unexpected("Не удалось записать дату тестирования.");
    }
    ostringstream date;
    date << put_time(&local, "%Y-%m-%dT%H:%M:%S");
    return format("{}\t{}\t{}\t{}\t{}\t{}\t{}\t{:.1f}\n", date.str(),
                  mode == QuizMode::Training ? "learning" : "control", result.correct, result.incorrect,
                  result.unanswered, result.points, result.maximumPoints, result.percentage());
}

expected<string, string> readPreviousResults(const filesystem::path& path)
{
    error_code error;
    const bool exists = filesystem::exists(path, error);
    if (error || (exists && !filesystem::is_regular_file(path, error))) {
        return unexpected("Не удалось открыть журнал результатов.");
    }
    if (!exists) {
        return format("{}\n", header);
    }

    ifstream input(path, ios::binary);
    if (!input) {
        return unexpected("Не удалось прочитать предыдущие результаты.");
    }
    string text;
    char buffer[1024];
    while (input) {
        input.read(buffer, sizeof(buffer));
        text.append(buffer, static_cast<size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        return unexpected("Не удалось прочитать предыдущие результаты.");
    }
    if (text.empty()) {
        return format("{}\n", header);
    }
    string_view firstLine = string_view(text).substr(0, text.find('\n'));
    if (firstLine.ends_with('\r')) {
        firstLine.remove_suffix(1);
    }
    if (firstLine != header) {
        return unexpected("Выбранный файл имеет другой формат. Укажите новый файл TSV.");
    }
    if (text.back() != '\n') {
        text += '\n';
    }
    return text;
}

} // namespace

expected<void, string> QuizResults::append(const filesystem::path& path, QuizMode mode,
    const QuizResult& result, chrono::system_clock::time_point completedAt)
{
    if (path.empty()) {
        return unexpected("Папка результатов недоступна.");
    }
    const auto row = resultLine(mode, result, completedAt);
    if (!row) {
        return unexpected(row.error());
    }

    error_code error;
    if (path.has_parent_path()) {
        filesystem::create_directories(path.parent_path(), error);
    }
    if (error) {
        return unexpected("Не удалось создать папку результатов.");
    }

    // Временный файл создаётся первым, чтобы два запуска не перезаписывали журнал одновременно.
    auto temporary = path;
    temporary += ".tmp";
    ofstream output(temporary, ios::binary | ios::noreplace);
    if (!output) {
        return unexpected("Не удалось подготовить файл для сохранения результата.");
    }

    const auto previous = readPreviousResults(path);
    if (previous) {
        output << *previous << *row;
    }
    output.close();
    if (previous && output) {
        filesystem::rename(temporary, path, error);
        if (!error) {
            return {};
        }
    }
    filesystem::remove(temporary, error);
    if (!previous) {
        return unexpected(previous.error());
    }
    return unexpected("Не удалось записать журнал результатов.");
}

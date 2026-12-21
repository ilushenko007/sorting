#include "ArrayFile.h"

#include "ArrayInput.h"

#include <fstream>
#include <string_view>
#include <system_error>

using namespace std;

namespace {

string formatArray(const vector<int>& numbers)
{
    string text;
    for (int number : numbers) {
        if (!text.empty()) {
            text += ' ';
        }
        text += to_string(number);
    }
    return text;
}

} // namespace

expected<string, string> loadArrayText(const filesystem::path& path)
{
    ifstream input(path, ios::binary);
    if (!input) {
        return unexpected("Не удалось открыть файл массива.");
    }

    string text;
    char buffer[512];
    while (input) {
        input.read(buffer, sizeof(buffer));
        text.append(buffer, static_cast<size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        return unexpected("Не удалось прочитать файл массива.");
    }

    string_view body = text;
    constexpr string_view utf8Bom = "\xEF\xBB\xBF";
    if (body.starts_with(utf8Bom)) {
        body.remove_prefix(utf8Bom.size());
    }
    const auto numbers = parseArray(body);
    if (!numbers) {
        return unexpected("Ошибка в файле массива. " + numbers.error());
    }
    return formatArray(*numbers);
}

expected<void, string> saveArrayText(const filesystem::path& path, const vector<int>& numbers)
{
    // Заменяем основной файл только после успешной записи всех чисел.
    auto temporary = path;
    temporary += ".tmp";
    ofstream output(temporary, ios::binary | ios::noreplace);
    if (!output) {
        return unexpected("Не удалось создать временный файл рядом с результатом.");
    }
    output << formatArray(numbers) << '\n';
    output.close();

    error_code error;
    if (output) {
        filesystem::rename(temporary, path, error);
        if (!error) {
            return {};
        }
    }
    filesystem::remove(temporary, error);
    return unexpected("Не удалось сохранить результат. Проверьте доступ к файлу.");
}

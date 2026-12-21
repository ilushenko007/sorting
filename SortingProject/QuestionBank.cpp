#include "QuestionBank.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <map>
#include <optional>
#include <sstream>
#include <utility>

using namespace std;

namespace {

using Fields = map<string, string, less<>>;

string_view trim(string_view value)
{
    constexpr string_view whitespace = " \t\r\n";
    const auto first = value.find_first_not_of(whitespace);
    return first == string_view::npos ? string_view{} : value.substr(first, value.find_last_not_of(whitespace) - first + 1);
}

string_view get(const Fields& fields, string_view name)
{
    const auto found = fields.find(name);
    return found == fields.end() ? string_view{} : trim(found->second);
}

optional<int> readInteger(string_view value)
{
    if (value.empty()) {
        return nullopt;
    }
    int result = 0;
    const auto* end = value.data() + value.size();
    const auto [last, error] = from_chars(value.data(), end, result);
    return error == errc{} && last == end ? optional<int>{result} : nullopt;
}

vector<string> splitOnComma(string_view text)
{
    vector<string> values;
    for (;;) {
        const auto comma = text.find(',');
        const auto value = trim(text.substr(0, comma));
        if (value.empty()) {
            return {};
        }
        values.emplace_back(value);
        if (comma == string_view::npos) {
            return values;
        }
        text.remove_prefix(comma + 1);
    }
}

expected<string, string> decodeText(string_view value)
{
    string decoded;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\') {
            decoded += value[i];
            continue;
        }
        if (++i == value.size() || (value[i] != 'n' && value[i] != '\\')) {
            return unexpected("В тексте допустимы только последовательности \\n и \\\\.");
        }
        decoded += value[i] == 'n' ? '\n' : '\\';
    }
    return decoded;
}

expected<vector<string>, string> readNumberedFields(const Fields& fields, string_view prefix)
{
    vector<string> values;
    for (size_t number = 1; ; ++number) {
        const auto field = fields.find(format("{}{}", prefix, number));
        if (field == fields.end()) {
            return values;
        }
        auto text = decodeText(trim(field->second));
        if (!text || trim(*text).empty()) {
            return unexpected(format("Поле {} пустое или содержит неверную запись текста.", field->first));
        }
        values.push_back(move(*text));
    }
}

expected<vector<size_t>, string> readChoices(string_view text, size_t optionCount)
{
    vector<size_t> choices;
    for (const auto& value : splitOnComma(text)) {
        const auto number = readInteger(value);
        if (!number || *number < 1 || static_cast<size_t>(*number) > optionCount) {
            return unexpected("Поле correct содержит номер вне списка вариантов.");
        }
        const auto index = static_cast<size_t>(*number);
        if (ranges::find(choices, index) != choices.end()) {
            return unexpected("Поле correct содержит повторяющийся номер.");
        }
        choices.push_back(index);
    }
    if (choices.size() < 2) {
        return unexpected("Для множественного выбора нужно указать несколько правильных вариантов.");
    }
    return choices;
}

expected<void, string> readAnswers(Question& question, const Fields& fields, string_view type)
{
    const size_t commonFields = fields.contains("hint") ? 6 : 5;
    if (type == "open") {
        auto answers = readNumberedFields(fields, "answer");
        if (!answers) return unexpected(answers.error());
        if (answers->empty() || fields.size() != commonFields + answers->size()) {
            return unexpected("Для открытого вопроса укажите answer1, answer2 и далее по порядку.");
        }
        question.answers = move(*answers);
        return {};
    }
    if (type != "multiple") {
        return unexpected("Поле type должно быть open или multiple.");
    }
    auto options = readNumberedFields(fields, "option");
    if (!options) return unexpected(options.error());
    if (options->size() < QuestionBank::minOptions || options->size() > QuestionBank::maxOptions
        || fields.size() != commonFields + options->size() + 1) {
        return unexpected(format("Укажите от {} до {} вариантов option1, option2 и далее, а также поле correct.",
                                 QuestionBank::minOptions, QuestionBank::maxOptions));
    }
    auto choices = readChoices(get(fields, "correct"), options->size());
    if (!choices) return unexpected(choices.error());
    question.type = QuestionType::Multiple;
    question.options = move(*options);
    question.correctChoices = move(*choices);
    return {};
}

expected<Question, string> readQuestion(const Fields& fields)
{
    Question question;
    question.id = get(fields, "id");
    question.topics = splitOnComma(get(fields, "topics"));
    const auto level = readInteger(get(fields, "level"));
    if (question.id.empty() || question.topics.empty() || !level || *level < 1 || *level > 3) {
        return unexpected("Заполните id, темы topics и уровень level от 1 до 3.");
    }
    question.level = *level;
    auto text = decodeText(get(fields, "text"));
    auto hint = decodeText(get(fields, "hint"));
    if (!text || trim(*text).empty() || !hint) {
        return unexpected("Заполните поле text и проверьте запись переводов строк в text и hint.");
    }
    question.text = move(*text);
    question.hint = move(*hint);
    const auto result = readAnswers(question, fields, get(fields, "type"));
    if (!result) {
        return unexpected(result.error());
    }
    return question;
}

expected<void, string> appendQuestion(vector<Question>& questions, const Fields& fields, size_t startLine)
{
    auto question = readQuestion(fields);
    if (!question) {
        return unexpected(format("Вопрос со строки {}. {}", startLine, question.error()));
    }
    if (ranges::find(questions, question->id, &Question::id) != questions.end()) {
        return unexpected(format("Строка {}. Повторяется идентификатор {}.", startLine, question->id));
    }
    questions.push_back(move(*question));
    return {};
}

} // namespace

expected<vector<Question>, string> QuestionBank::parse(string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF")) {
        text.remove_prefix(3);
    }
    istringstream input{string(text)};
    vector<Question> questions;
    Fields fields;
    size_t startLine = 0;
    size_t lineNumber = 0;
    for (string line; getline(input, line);) {
        ++lineNumber;
        const auto entry = trim(line);
        if (entry.empty()) continue;
        if (entry == "[question]") {
            if (startLine != 0) {
                const auto added = appendQuestion(questions, fields, startLine);
                if (!added) return unexpected(added.error());
                fields.clear();
            }
            startLine = lineNumber;
            continue;
        }
        const auto equals = entry.find('=');
        if (startLine == 0 || equals == string_view::npos || trim(entry.substr(0, equals)).empty()) {
            return unexpected(format("Строка {}. После [question] ожидается поле имя=значение.", lineNumber));
        }
        if (!fields.try_emplace(string(trim(entry.substr(0, equals))), entry.substr(equals + 1)).second) {
            return unexpected(format("Строка {}. Поле вопроса указано дважды.", lineNumber));
        }
    }
    if (startLine == 0) return unexpected("Банк не содержит вопросов.");
    const auto added = appendQuestion(questions, fields, startLine);
    if (!added) return unexpected(added.error());
    return questions;
}


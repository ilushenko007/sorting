#include "QuizBankFile.h"

#include "BankCipher.h"

#include <fstream>
#include <system_error>

using namespace std;

namespace {

expected<string, string> readBankBytes(const filesystem::path& path)
{
    ifstream input(path, ios::binary);
    if (!input) {
        return unexpected("Не удалось открыть файл банка вопросов.");
    }
    string bytes;
    char buffer[4096];
    while (input) {
        input.read(buffer, sizeof(buffer));
        bytes.append(buffer, static_cast<size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        return unexpected("Не удалось прочитать файл банка вопросов.");
    }
    return bytes;
}

expected<void, string> saveBankBytes(const filesystem::path& source, const filesystem::path& destination,
                                     string_view bytes)
{
    error_code error;
    if (filesystem::equivalent(source, destination, error)) {
        return unexpected("Выберите отдельный файл для сохранения.");
    }
    auto temporary = destination;
    temporary += ".tmp";
    ofstream output(temporary, ios::binary | ios::noreplace);
    if (!output) {
        return unexpected("Не удалось создать временный файл банка вопросов.");
    }
    output.write(bytes.data(), static_cast<streamsize>(bytes.size()));
    output.close();
    if (output) {
        filesystem::rename(temporary, destination, error);
        if (!error) {
            return {};
        }
    }
    filesystem::remove(temporary, error);
    return unexpected("Не удалось сохранить файл банка вопросов.");
}

expected<string, string> readEncryptedText(const filesystem::path& path, string_view password)
{
    const auto bytes = readBankBytes(path);
    if (!bytes) {
        return unexpected(bytes.error());
    }
    return BankCipher::decrypt(*bytes, password);
}

} // namespace

expected<vector<Question>, string> QuizBankFile::loadEncrypted(const filesystem::path& path, string_view password)
{
    const auto text = readEncryptedText(path, password);
    if (!text) {
        return unexpected(text.error());
    }
    return QuestionBank::parse(*text);
}

expected<void, string> QuizBankFile::encryptFile(const filesystem::path& source, const filesystem::path& destination,
                                                string_view password)
{
    const auto text = readBankBytes(source);
    if (!text) {
        return unexpected(text.error());
    }
    const auto questions = QuestionBank::parse(*text);
    if (!questions) {
        return unexpected(questions.error());
    }
    const auto encrypted = BankCipher::encrypt(*text, password);
    if (!encrypted) {
        return unexpected(encrypted.error());
    }
    return saveBankBytes(source, destination, *encrypted);
}

expected<void, string> QuizBankFile::decryptFile(const filesystem::path& source, const filesystem::path& destination,
                                                string_view password)
{
    const auto text = readEncryptedText(source, password);
    if (!text) {
        return unexpected(text.error());
    }
    const auto questions = QuestionBank::parse(*text);
    if (!questions) {
        return unexpected(questions.error());
    }
    return saveBankBytes(source, destination, *text);
}

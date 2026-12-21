#include "BankCipher.h"
#include "QuizBankFile.h"

#include <doctest.h>

#include <chrono>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace std;

namespace {

constexpr string_view questionText =
    "\xEF\xBB\xBF[question]\r\nid=example\r\ntype=open\r\ntopics=selection\r\n"
    "level=1\r\ntext=Сколько сравнений?\r\nanswer1=6\r\n";

string fileBytes(const filesystem::path& path)
{
    ifstream input(path, ios::binary);
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>{});
}

struct BankFiles {
    const filesystem::path folder = filesystem::temp_directory_path()
        / ("sorting-bank-tests-" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    const filesystem::path source = folder / L"вопросы.txt";
    const filesystem::path bank = folder / L"вопросы.bank";
    const filesystem::path output = folder / L"расшифровано.txt";

    BankFiles()
    {
        if (!filesystem::create_directory(folder)) {
            throw runtime_error("Could not create an isolated question bank directory");
        }
    }

    ~BankFiles()
    {
        error_code ignored;
        filesystem::remove(source, ignored);
        filesystem::remove(bank, ignored);
        filesystem::remove(output, ignored);
        filesystem::remove(folder, ignored);
    }
};

} // namespace

TEST_CASE("A bank is randomized and rejects a wrong password or modified ciphertext")
{
    REQUIRE_FALSE(BankCipher::encrypt("", "test").has_value());
    REQUIRE_FALSE(BankCipher::encrypt(questionText, "").has_value());
    REQUIRE_FALSE(BankCipher::decrypt(questionText, "test").has_value());
    const auto first = BankCipher::encrypt(questionText, "пароль для банка");
    const auto second = BankCipher::encrypt(questionText, "пароль для банка");
    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(*first != *second);
    constexpr string_view textHeader = "SORTING-BANK-2\n";
    REQUIRE(first->starts_with(textHeader));
    REQUIRE(first->ends_with('\n'));
    const auto digits = string_view(*first).substr(textHeader.size(), first->size() - textHeader.size() - 1);
    CHECK(digits.find_first_not_of("0123456789abcdef") == string_view::npos);
    const auto decrypted = BankCipher::decrypt(*first, "пароль для банка");
    REQUIRE(decrypted.has_value());
    CHECK(*decrypted == questionText);
    CHECK_FALSE(BankCipher::decrypt(*first, "неверный пароль").has_value());
    CHECK_FALSE(BankCipher::decrypt(string_view(*first).substr(0, 20), "пароль для банка").has_value());
    auto modified = *first;
    modified[modified.size() - 2] = modified[modified.size() - 2] == '0' ? '1' : '0';
    CHECK_FALSE(BankCipher::decrypt(modified, "пароль для банка").has_value());
    modified[textHeader.size()] = 'Z';
    CHECK_FALSE(BankCipher::decrypt(modified, "пароль для банка").has_value());

    const auto windowsText = "\xEF\xBB\xBF" "SORTING-BANK-2\r\n" + string(digits) + "\r\n";
    const auto decryptedWindowsText = BankCipher::decrypt(windowsText, "пароль для банка");
    REQUIRE(decryptedWindowsText.has_value());
    CHECK(*decryptedWindowsText == questionText);
}

TEST_CASE("A bank saved in the original binary format can still be opened")
{
    constexpr char originalBank[] =
        "SORTING-BANK-1\n"
        "\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f"
        "\x10\x11\x12\x13\x14\x15\x16\x17\x18\x19\x1a\x1b"
        "\x04\xf3\xbc\x2b\x13\xf6\xa2\xf9\xc7\x02\x25\x4a\x7d\x56\x0e\x62"
        "\x07\xcd\xa7\x12\x02\xd1\x3a\x8c\x46\xd4\x88";
    const auto text = BankCipher::decrypt(string_view(originalBank, sizeof(originalBank) - 1), "test-v1");
    REQUIRE(text.has_value());
    CHECK(*text == "Legacy file");
}

TEST_CASE_FIXTURE(BankFiles, "A text bank can be encrypted, loaded and exported byte for byte")
{
    ofstream(source, ios::binary) << questionText;
    REQUIRE(QuizBankFile::encryptFile(source, bank, "password").has_value());
    const auto contents = fileBytes(bank);
    REQUIRE_FALSE(contents.empty());
    CHECK_FALSE(contents.contains("[question]"));
    CHECK_FALSE(contents.contains("Сколько сравнений?"));
    const auto questions = QuizBankFile::loadEncrypted(bank, "password");
    REQUIRE(questions.has_value());
    REQUIRE(questions->size() == 1);
    CHECK(questions->front().text == "Сколько сравнений?");
    ofstream(output, ios::binary) << "previous content";
    CHECK_FALSE(QuizBankFile::decryptFile(bank, output, "wrong").has_value());
    CHECK(fileBytes(output) == "previous content");
    REQUIRE(QuizBankFile::decryptFile(bank, output, "password").has_value());
    CHECK(fileBytes(output) == questionText);
    CHECK_FALSE(QuizBankFile::decryptFile(bank, bank, "password").has_value());
    CHECK(fileBytes(bank) == contents);
}

TEST_CASE_FIXTURE(BankFiles, "Invalid question data leaves files untouched")
{
    ofstream(source, ios::binary) << "unfinished question";
    CHECK_FALSE(QuizBankFile::encryptFile(source, bank, "password").has_value());
    CHECK_FALSE(filesystem::exists(bank));
    const auto encrypted = BankCipher::encrypt("unfinished question", "password");
    REQUIRE(encrypted.has_value());
    ofstream(bank, ios::binary) << *encrypted;
    CHECK_FALSE(QuizBankFile::loadEncrypted(bank, "password").has_value());
    CHECK_FALSE(QuizBankFile::decryptFile(bank, output, "password").has_value());
    CHECK_FALSE(filesystem::exists(output));
}

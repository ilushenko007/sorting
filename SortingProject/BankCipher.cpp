#include "BankCipher.h"

#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <cctype>
#include <cstring>
#include <limits>
#include <utility>

using namespace std;

namespace {

constexpr string_view legacyHeader = "SORTING-BANK-1\n";
constexpr string_view textVersion = "SORTING-BANK-2";
constexpr string_view hexDigits = "0123456789abcdef";
constexpr ULONGLONG keyIterations = 600'000;

struct BankFields {
    array<UCHAR, 16> salt{};
    array<UCHAR, 12> nonce{};
    array<UCHAR, 16> tag{};
};

struct AlgorithmHandle {
    AlgorithmHandle() = default;
    AlgorithmHandle(const AlgorithmHandle&) = delete;
    AlgorithmHandle& operator=(const AlgorithmHandle&) = delete;

    BCRYPT_ALG_HANDLE value = nullptr;

    ~AlgorithmHandle()
    {
        if (value) BCryptCloseAlgorithmProvider(value, 0);
    }
};

struct KeyHandle {
    KeyHandle() = default;
    KeyHandle(const KeyHandle&) = delete;
    KeyHandle& operator=(const KeyHandle&) = delete;

    BCRYPT_KEY_HANDLE value = nullptr;

    ~KeyHandle()
    {
        if (value) BCryptDestroyKey(value);
    }
};

PUCHAR inputBytes(string_view text)
{
    // Интерфейс CNG принимает указатель без const даже для входных буферов.
    return reinterpret_cast<PUCHAR>(const_cast<char*>(text.data()));
}

bool createKey(string_view password, BankFields& fields, BCRYPT_ALG_HANDLE aes, KeyHandle& key)
{
    AlgorithmHandle hmac;
    if (BCryptOpenAlgorithmProvider(&hmac.value, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0) {
        return false;
    }
    array<UCHAR, 32> keyBytes{};
    const auto derived = BCryptDeriveKeyPBKDF2(
        hmac.value, inputBytes(password), static_cast<ULONG>(password.size()),
        fields.salt.data(), static_cast<ULONG>(fields.salt.size()), keyIterations,
        keyBytes.data(), static_cast<ULONG>(keyBytes.size()), 0);
    const bool created = derived >= 0 && BCryptGenerateSymmetricKey(
        aes, &key.value, nullptr, 0, keyBytes.data(), static_cast<ULONG>(keyBytes.size()), 0) >= 0;
    SecureZeroMemory(keyBytes.data(), keyBytes.size());
    return created;
}

expected<string, string> transform(string_view input, string_view password, BankFields& fields, bool encrypting)
{
    if (password.empty()) {
        return unexpected("Введите пароль банка вопросов.");
    }
    if (input.size() > numeric_limits<ULONG>::max() || password.size() > numeric_limits<ULONG>::max()) {
        return unexpected("Размер банка вопросов или пароля превышает допустимый.");
    }
    AlgorithmHandle aes;
    wchar_t gcm[] = BCRYPT_CHAIN_MODE_GCM;
    if (BCryptOpenAlgorithmProvider(&aes.value, BCRYPT_AES_ALGORITHM, nullptr, 0) < 0
        || BCryptSetProperty(aes.value, BCRYPT_CHAINING_MODE, reinterpret_cast<PUCHAR>(gcm), sizeof(gcm), 0) < 0) {
        return unexpected("Не удалось запустить шифрование Windows.");
    }
    KeyHandle key;
    if (!createKey(password, fields, aes.value, key)) {
        return unexpected("Не удалось создать ключ банка вопросов.");
    }

    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO auth;
    BCRYPT_INIT_AUTH_MODE_INFO(auth);
    auth.pbNonce = fields.nonce.data();
    auth.cbNonce = static_cast<ULONG>(fields.nonce.size());
    auth.pbTag = fields.tag.data();
    auth.cbTag = static_cast<ULONG>(fields.tag.size());

    string output(input.size(), '\0');
    const auto size = static_cast<ULONG>(input.size());
    const auto operation = encrypting ? BCryptEncrypt : BCryptDecrypt;
    ULONG written = 0;
    const auto status = operation(key.value, inputBytes(input), size, &auth, nullptr, 0,
                                  reinterpret_cast<PUCHAR>(output.data()), size, &written, 0);
    if (status < 0 || written != size) {
        return unexpected(encrypting ? "Не удалось зашифровать банк вопросов."
                                     : "Пароль неверен или файл банка повреждён.");
    }
    return output;
}

template<size_t Size>
void readField(string_view& bank, array<UCHAR, Size>& field)
{
    memcpy(field.data(), bank.data(), Size);
    bank.remove_prefix(Size);
}

void appendHex(string& bank, string_view bytes)
{
    for (unsigned char byte : bytes) {
        bank += hexDigits[byte >> 4];
        bank += hexDigits[byte & 0x0F];
    }
}

expected<string, string> readHex(string_view text)
{
    if (text.empty() || text.size() % 2 != 0) {
        return unexpected("Файл содержит неполные данные банка.");
    }
    string bytes;
    bytes.reserve(text.size() / 2);
    for (size_t i = 0; i < text.size(); i += 2) {
        const auto high = hexDigits.find(static_cast<char>(tolower(static_cast<unsigned char>(text[i]))));
        const auto low = hexDigits.find(static_cast<char>(tolower(static_cast<unsigned char>(text[i + 1]))));
        if (high == string_view::npos || low == string_view::npos) {
            return unexpected("В файле банка есть символы вне шестнадцатеричного формата.");
        }
        bytes += static_cast<char>((high << 4) | low);
    }
    return bytes;
}

} // namespace

expected<string, string> BankCipher::encrypt(string_view text, string_view password)
{
    if (text.empty()) {
        return unexpected("Банк вопросов пуст.");
    }
    BankFields fields;
    if (BCryptGenRandom(nullptr, fields.salt.data(), static_cast<ULONG>(fields.salt.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0
        || BCryptGenRandom(nullptr, fields.nonce.data(), static_cast<ULONG>(fields.nonce.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) {
        return unexpected("Не удалось получить случайные данные для шифрования.");
    }
    const auto encrypted = transform(text, password, fields, true);
    if (!encrypted) {
        return unexpected(encrypted.error());
    }
    string bank(textVersion);
    bank += '\n';
    appendHex(bank, {reinterpret_cast<const char*>(fields.salt.data()), fields.salt.size()});
    appendHex(bank, {reinterpret_cast<const char*>(fields.nonce.data()), fields.nonce.size()});
    appendHex(bank, {reinterpret_cast<const char*>(fields.tag.data()), fields.tag.size()});
    appendHex(bank, *encrypted);
    bank += '\n';
    return bank;
}

expected<string, string> BankCipher::decrypt(string_view bank, string_view password)
{
    string decodedBytes;
    if (bank.starts_with(legacyHeader)) {
        // Ранее сохранённые банки содержат эти же поля в двоичном виде.
        bank.remove_prefix(legacyHeader.size());
    } else {
        if (bank.starts_with("\xEF\xBB\xBF")) {
            bank.remove_prefix(3);
        }
        const auto lineEnd = bank.find('\n');
        auto version = bank.substr(0, lineEnd);
        if (version.ends_with('\r')) version.remove_suffix(1);
        if (lineEnd == string_view::npos || version != textVersion) {
            return unexpected("Файл не соответствует формату зашифрованного банка.");
        }
        bank.remove_prefix(lineEnd + 1);
        if (bank.ends_with('\n')) bank.remove_suffix(1);
        if (bank.ends_with('\r')) bank.remove_suffix(1);
        auto decoded = readHex(bank);
        if (!decoded) {
            return unexpected(decoded.error());
        }
        decodedBytes = move(*decoded);
        bank = decodedBytes;
    }
    BankFields fields;
    const size_t fieldsSize = fields.salt.size() + fields.nonce.size() + fields.tag.size();
    if (bank.size() <= fieldsSize) {
        return unexpected("Файл содержит неполные данные банка.");
    }
    readField(bank, fields.salt);
    readField(bank, fields.nonce);
    readField(bank, fields.tag);
    return transform(bank, password, fields, false);
}

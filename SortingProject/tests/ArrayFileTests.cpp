#include "ArrayFile.h"

#include <doctest.h>

#include <chrono>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <system_error>

using namespace std;

struct ArrayFileTests {
    const filesystem::path folder = filesystem::temp_directory_path()
        / ("sorting-project-tests-" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    const filesystem::path input = folder / L"вход.txt";
    const filesystem::path result = folder / L"итог.txt";
    const filesystem::path temporary = folder / L"итог.txt.tmp";

    ArrayFileTests()
    {
        if (!filesystem::create_directory(folder)) {
            throw runtime_error("Could not create an isolated test directory");
        }
    }

    ~ArrayFileTests()
    {
        error_code ignored;
        filesystem::remove(input, ignored);
        filesystem::remove(result, ignored);
        filesystem::remove(temporary, ignored);
        filesystem::remove(folder, ignored);
    }

    static void writeText(const filesystem::path& path, string_view value)
    {
        ofstream output(path, ios::binary);
        output << value;
        output.close();
        REQUIRE(output.good());
    }
};

TEST_CASE_FIXTURE(ArrayFileTests, "File reader handles a UTF-8 BOM, multiline values and Cyrillic filenames")
{
    writeText(input, "\xEF\xBB\xBF" "7\r\n-3\t5  1\r\n");
    const auto values = loadArrayText(input);
    REQUIRE(values.has_value());
    CHECK(*values == "7 -3 5 1");
}

TEST_CASE_FIXTURE(ArrayFileTests, "File reader rejects missing, empty and invalid arrays")
{
    CHECK_FALSE(loadArrayText(input).has_value());
    writeText(input, "");
    CHECK_FALSE(loadArrayText(input).has_value());
    writeText(input, "7 wrong 1");
    CHECK_FALSE(loadArrayText(input).has_value());
}

TEST_CASE_FIXTURE(ArrayFileTests, "Saving creates or replaces a single line of text")
{
    REQUIRE(saveArrayText(result, {1, 2, 3}).has_value());
    const auto firstSave = loadArrayText(result);
    REQUIRE(firstSave.has_value());
    CHECK(*firstSave == "1 2 3");
    REQUIRE(saveArrayText(result, {-3, 1, 5, 7}).has_value());
    CHECK_FALSE(filesystem::exists(temporary));

    ifstream saved(result, ios::binary);
    string text;
    REQUIRE(static_cast<bool>(getline(saved, text)));
    CHECK(text == "-3 1 5 7");
    CHECK_FALSE(saved.eof());
    CHECK(saved.get() == char_traits<char>::eof());
}

TEST_CASE_FIXTURE(ArrayFileTests, "A failed save preserves the existing file")
{
    writeText(result, "1 2 3\n");
    writeText(temporary, "42\n");
    CHECK_FALSE(saveArrayText(result, {6, 8}).has_value());

    const auto previous = loadArrayText(result);
    const auto existingTemporary = loadArrayText(temporary);
    REQUIRE(previous.has_value());
    REQUIRE(existingTemporary.has_value());
    CHECK(*previous == "1 2 3");
    CHECK(*existingTemporary == "42");
}

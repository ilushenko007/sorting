#include "QuizResults.h"

#include <doctest.h>

#include <fstream>
#include <stdexcept>
#include <system_error>

using namespace std;

struct QuizResultsTests {
    const filesystem::path folder = filesystem::temp_directory_path()
        / ("sorting-quiz-tests-" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    const filesystem::path journal = folder / L"результаты.tsv";
    const filesystem::path temporary = folder / L"результаты.tsv.tmp";
    const QuizResult result{.correct = 1, .incorrect = 1, .unanswered = 2, .points = 1, .maximumPoints = 8};

    QuizResultsTests()
    {
        if (!filesystem::create_directory(folder)) {
            throw runtime_error("Could not create an isolated quiz output directory");
        }
    }

    ~QuizResultsTests()
    {
        error_code ignored;
        filesystem::remove(journal, ignored);
        filesystem::remove(temporary, ignored);
        filesystem::remove(folder, ignored);
    }
};

TEST_CASE_FIXTURE(QuizResultsTests, "A results journal writes one header and preserves previous attempts")
{
    const auto now = chrono::system_clock::now();
    REQUIRE(QuizResults::append(journal, QuizMode::Training, result, now).has_value());
    REQUIRE(QuizResults::append(journal, QuizMode::Control, result, now).has_value());
    CHECK_FALSE(filesystem::exists(temporary));
    ifstream input(journal, ios::binary);
    string header, learning, control, extra;
    REQUIRE(static_cast<bool>(getline(input, header)));
    REQUIRE(static_cast<bool>(getline(input, learning)));
    REQUIRE(static_cast<bool>(getline(input, control)));
    CHECK(header == "date_time\tmode\tcorrect\twrong\tunanswered\tscore\tmax_score\tpercent");
    CHECK(learning.ends_with("\tlearning\t1\t1\t2\t1\t8\t12.5"));
    CHECK(control.ends_with("\tcontrol\t1\t1\t2\t1\t8\t12.5"));
    CHECK_FALSE(static_cast<bool>(getline(input, extra)));
}

TEST_CASE_FIXTURE(QuizResultsTests, "Other file formats stay intact when writing the results fails")
{
    ofstream output(journal, ios::binary);
    output << "original contents\n";
    output.close();
    REQUIRE(output.good());
    CHECK_FALSE(QuizResults::append(journal, QuizMode::Control, result, chrono::system_clock::now()).has_value());
    CHECK_FALSE(filesystem::exists(temporary));
    ifstream input(journal, ios::binary);
    string line;
    REQUIRE(static_cast<bool>(getline(input, line)));
    CHECK(line == "original contents");
}

#include "QuestionBank.h"

#include <doctest.h>

#include <ostream>

using namespace std;

struct QuestionBankTests {
    const string open = "[question]\n"
                        "id=selection-01\n"
                        "type=open\n"
                        "topics=selection, comparison\n"
                        "level=1\n"
                        "text=Value of key?\\nint key = 6;\n"
                        "answer1=6\n"
                        "answer2=six\n"
                        "hint=Read the assignment.\n";
    const string multiple = "[question]\n"
                            "id=insertion-01\n"
                            "type=multiple\n"
                            "topics=insertion\n"
                            "level=2\n"
                            "text=Which operations occur?\n"
                            "option1=Save the key\noption2=Shift right\noption3=Swap\n"
                            "option4=Reverse\noption5=Delete\n"
                            "correct=1, 2\n";

    static string replaceField(string text, string_view from, string_view to)
    {
        const auto first = text.find(from);
        REQUIRE(first != string::npos);
        return text.replace(first, from.size(), to);
    }
};

TEST_CASE_FIXTURE(QuestionBankTests, "A bank reads both question types, topics, code and answers")
{
    const auto questions = QuestionBank::parse("\xEF\xBB\xBF" + open + "\n" + multiple);
    REQUIRE(questions.has_value());
    REQUIRE(questions->size() == 2);

    const auto& first = questions->front();
    CHECK(first.type == QuestionType::Open);
    const vector<string> expectedTopics{"selection", "comparison"};
    CHECK(first.topics == expectedTopics);
    CHECK(first.text == "Value of key?\nint key = 6;");
    REQUIRE(first.answers.size() == 2);
    CHECK(first.answers[1] == "six");

    const auto& second = questions->back();
    CHECK(second.type == QuestionType::Multiple);
    CHECK(second.level == 2);
    CHECK(second.options.size() == 5);
    const vector<size_t> expectedChoices{1, 2};
    CHECK(second.correctChoices == expectedChoices);
}

TEST_CASE_FIXTURE(QuestionBankTests, "A bank rejects missing fields and duplicate identifiers")
{
    CHECK_FALSE(QuestionBank::parse("").has_value());
    CHECK_FALSE(QuestionBank::parse(open + open).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(open, "level=1", "level=4")).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(open, "answer2=six", "answer3=six")).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(open, "answer2=six", "answer1=six")).has_value());
}

TEST_CASE_FIXTURE(QuestionBankTests, "A bank checks option count and answer indices")
{
    CHECK_FALSE(QuestionBank::parse(replaceField(multiple, "option5=Delete\n", "")).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(multiple, "correct=1, 2", "correct=1,6")).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(multiple, "correct=1, 2", "correct=1,1")).has_value());
    CHECK_FALSE(QuestionBank::parse(replaceField(multiple, "correct=1, 2", "correct=1")).has_value());
}

#pragma once

#include "QuestionBank.h"
#include "QuizSession.h"

#include <FL/Fl_Double_Window.H>

#include <array>
#include <filesystem>

class Fl_Box;
class Fl_Button;
class Fl_Check_Button;
class Fl_Choice;
class Fl_Input;
class Fl_Int_Input;
class Fl_Menu_Button;
class Fl_Multiline_Output;
class TheoryWindow;

class QuizWindow : public Fl_Double_Window {
public:
    QuizWindow(std::filesystem::path bankPath, std::filesystem::path resultsPath, TheoryWindow& theoryWindow);
    ~QuizWindow() override;

private:
    void createSettings();
    void createAnswerControls();
    void connectCallbacks();
    std::expected<QuizSettings, std::string> readSettings() const;
    void connectBank();
    void useDemoBank();
    void convertBank(bool encrypting);
    bool loadBank(const std::filesystem::path& path, std::string_view password);
    void startSession();
    void showQuestion();
    void submitAnswer();
    void showHint();
    void openTheory();
    void updateCountdown();
    void showResult();
    void saveResult(const std::filesystem::path& path);
    void saveResultAs();
    static void timerTick(void* data);
    std::vector<std::size_t> selectedChoices() const;

    std::filesystem::path defaultBankPath_;
    std::filesystem::path resultsPath_;
    TheoryWindow& theoryWindow_;
    std::vector<Question> activeBank_;
    QuizSession session_;
    std::optional<std::chrono::system_clock::time_point> completedAt_;
    bool resultSaved_ = false;

    Fl_Int_Input* count_ = nullptr;
    Fl_Choice* topic_ = nullptr;
    Fl_Choice* level_ = nullptr;
    Fl_Choice* mode_ = nullptr;
    Fl_Int_Input* seconds_ = nullptr;
    Fl_Int_Input* errors_ = nullptr;
    Fl_Input* fraction_ = nullptr;
    Fl_Button* start_ = nullptr;
    Fl_Menu_Button* bankMenu_ = nullptr;
    Fl_Box* progress_ = nullptr;
    Fl_Box* countdown_ = nullptr;
    Fl_Multiline_Output* question_ = nullptr;
    Fl_Input* answer_ = nullptr;
    std::array<Fl_Check_Button*, QuestionBank::maxOptions> options_{};
    Fl_Box* status_ = nullptr;
    Fl_Button* submit_ = nullptr;
    Fl_Button* hint_ = nullptr;
    Fl_Button* theory_ = nullptr;
    Fl_Button* save_ = nullptr;
    Fl_Button* close_ = nullptr;
};

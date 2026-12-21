#pragma once

#include "TracePlayer.h"

#include <FL/Fl_Double_Window.H>

#include <array>
#include <filesystem>
#include <memory>
#include <optional>

class ArrayView;
class Fl_Box;
class Fl_Button;
class Fl_Choice;
class Fl_Input;
class QuizWindow;
class TheoryWindow;

class MainWindow : public Fl_Double_Window {
public:
    explicit MainWindow(std::filesystem::path theoryFolder, std::filesystem::path resultsPath = {});
    ~MainWindow() override;
    void showWelcome();

private:
    void createControls();
    void createComparison();
    void connectCallbacks();
    void start();
    void invalidateHistory(bool arrayChanged);
    void showComparison(const OperationCounts& selection, const OperationCounts& insertion);
    void clearComparison();
    void showStep();
    void seek(std::size_t index);
    void togglePlayback();
    void stopPlayback();
    void openTheory();
    void openHelp();
    void openQuiz();
    TheoryWindow& theoryWindow();
    void openArray();
    void saveResult();
    std::optional<std::filesystem::path> chooseTextFile(bool saving);
    static void timerTick(void* data);

    TracePlayer player_;
    std::filesystem::path theoryFolder_;
    std::filesystem::path resultsPath_;
    std::unique_ptr<TheoryWindow> theoryWindow_;
    std::unique_ptr<QuizWindow> quizWindow_;
    std::unique_ptr<Fl_Double_Window> welcomeWindow_;
    ArrayView* arrayView_ = nullptr;
    Fl_Input* input_ = nullptr;
    Fl_Choice* algorithm_ = nullptr;
    Fl_Box* status_ = nullptr;
    std::array<Fl_Box*, 6> comparisonCells_{};
    Fl_Button* start_ = nullptr;
    Fl_Button* quiz_ = nullptr;
    Fl_Button* open_ = nullptr;
    Fl_Button* first_ = nullptr;
    Fl_Button* previous_ = nullptr;
    Fl_Button* next_ = nullptr;
    Fl_Button* result_ = nullptr;
    Fl_Button* theory_ = nullptr;
    Fl_Button* save_ = nullptr;
    Fl_Button* play_ = nullptr;
    bool playing_ = false;
};

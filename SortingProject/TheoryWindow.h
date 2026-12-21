#pragma once

#include <FL/Fl_Double_Window.H>

#include <filesystem>

class Fl_Button;
class Fl_Help_View;

class TheoryWindow : public Fl_Double_Window {
public:
    explicit TheoryWindow(std::filesystem::path folder);
    void openPage(const char* page);
    void openHelp();

private:
    void loadPage(const char* page);

    std::filesystem::path folder_;
    Fl_Button* glossary_ = nullptr;
    Fl_Help_View* pageView_ = nullptr;
    bool helpMode_ = false;
};

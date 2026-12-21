#include "TheoryWindow.h"

#include <FL/Fl_Button.H>
#include <FL/Fl_Help_View.H>

#include <string>
#include <utility>

using namespace std;

TheoryWindow::TheoryWindow(filesystem::path folder)
    : Fl_Double_Window(720, 510, "Теория сортировок"), folder_(move(folder))
{
    auto* contents = new Fl_Button(14, 12, 118, 30, "Содержание");
    glossary_ = new Fl_Button(142, 12, 100, 30, "Словарь");
    auto* close = new Fl_Button(606, 12, 100, 30, "Закрыть");
    pageView_ = new Fl_Help_View(14, 52, 692, 444);
    pageView_->textfont(FL_HELVETICA);
    pageView_->textsize(16);

    contents->callback([](Fl_Widget*, void* data) {
        auto* window = static_cast<TheoryWindow*>(data);
        window->loadPage(window->helpMode_ ? "help.html" : "index.html");
    }, this);
    glossary_->callback([](Fl_Widget*, void* data) { static_cast<TheoryWindow*>(data)->loadPage("glossary.html"); }, this);
    close->callback([](Fl_Widget*, void* data) { static_cast<TheoryWindow*>(data)->hide(); }, this);
    end();
    set_modal();
}

void TheoryWindow::openPage(const char* page)
{
    helpMode_ = false;
    label("Теория сортировок");
    glossary_->show();
    loadPage(page);
    show();
}

void TheoryWindow::openHelp()
{
    helpMode_ = true;
    label("Справка");
    glossary_->hide();
    loadPage("help.html");
    show();
}

void TheoryWindow::loadPage(const char* page)
{
    // FLTK принимает путь в UTF-8 и использует прямую косую черту.
    const auto path = (folder_ / page).generic_u8string();
    const string filename(path.begin(), path.end());
    if (pageView_->load(filename.c_str()) != 0) {
        pageView_->value("<html><body><h2>Учебная страница недоступна</h2>"
                         "<p>Проверьте папку theory рядом с программой.</p></body></html>");
        pageView_->topline(0);
    }
}

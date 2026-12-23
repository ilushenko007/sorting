#include "MainWindow.h"

#include "ArrayFile.h"
#include "ArrayInput.h"
#include "FileDialog.h"
#include "QuizWindow.h"
#include "TheoryWindow.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <utility>

using namespace std;

namespace {

const Fl_Color line = fl_rgb_color(185, 185, 185);
const Fl_Color blueLight = fl_rgb_color(220, 234, 255);
const Fl_Color amberLight = fl_rgb_color(255, 232, 183);
const Fl_Color greenLight = fl_rgb_color(218, 243, 230);
const Fl_Color grayLight = fl_rgb_color(237, 241, 247);
constexpr double playbackInterval = 0.65;
constexpr int minimumWindowWidth = 920;
constexpr int minimumWindowHeight = 476;
constexpr int initialWindowWidth = 1120;
constexpr int initialWindowHeight = 624;
constexpr int minimumArrayHeight = 217;

Fl_Box* makeLabel(int x, int y, int w, int h, const char* text)
{
    auto* box = new Fl_Box(x, y, w, h, text);
    box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    return box;
}

void setEnabled(Fl_Widget& widget, bool enabled)
{
    if (enabled) {
        widget.activate();
    } else {
        widget.deactivate();
    }
}

string describeComparison(const Step& step)
{
    const int first = step.numbers[*step.firstIndex];
    if (step.key) {
        return format("Сравниваем {} слева от свободной ячейки с ключом {}.", first, *step.key);
    }
    return format("Сравниваем {} с текущим минимумом {}.", step.numbers[*step.secondIndex], first);
}

string describeStep(const Step& step)
{
    switch (step.operation) {
    case Operation::Start:
        return "Так выглядит исходный массив.";
    case Operation::Compare:
        return describeComparison(step);
    case Operation::NewMinimum:
        return format("Нашли новый минимум {} на позиции {}.", step.numbers[*step.firstIndex], *step.firstIndex);
    case Operation::Swap:
        return format("Меняем местами элементы на позициях {} и {}.", *step.firstIndex, *step.secondIndex);
    case Operation::PassComplete:
        return format("Число элементов на своих местах — {} из {}.", step.sortedCount, step.numbers.size());
    case Operation::SaveKey:
        return format("Сохраняем ключ {} отдельно. Его ячейка становится условно свободной.", *step.key);
    case Operation::Shift:
        return format("Сдвигаем {} вправо. Свободная ячейка теперь слева.", step.numbers[*step.secondIndex]);
    case Operation::Insert:
        return format("Вставляем ключ {} на позицию {}.", step.numbers[*step.firstIndex], *step.firstIndex);
    case Operation::Finish:
        return "Сортировка завершена. Массив упорядочен по возрастанию.";
    }
    return {};
}

} // namespace

// Этот виджет рисует один готовый шаг и не запускает сортировку.
class ArrayView : public Fl_Widget {
public:
    ArrayView(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}

    void present(const Step* step, size_t index, size_t count)
    {
        step_ = step;
        heading_ = step ? format("Шаг {} из {}", index + 1, count) : "Шаги сортировки";
        explanation_ = step ? describeStep(*step) : "Введите массив и нажмите «Начать».";
        redraw();
    }

private:
    void draw() override;
    void drawCells() const;
    void drawCell(size_t index, int left, int top, int width, int height) const;
    Fl_Color cellBackground(size_t index) const;

    const Step* step_ = nullptr;
    string heading_;
    string explanation_;
};

void ArrayView::draw()
{
    fl_rectf(x(), y(), w(), h(), FL_WHITE);
    fl_rect(x(), y(), w(), h(), line);
    fl_color(FL_FOREGROUND_COLOR);
    fl_font(FL_HELVETICA_BOLD, 16);
    fl_draw(heading_.c_str(), x() + 18, y() + 25);
    if (step_) {
        drawCells();
        if (step_->key) {
            fl_color(FL_FOREGROUND_COLOR);
            fl_font(FL_HELVETICA_BOLD, 15);
            const string text = format("Ключ: {}", *step_->key);
            fl_draw(text.c_str(), x() + 18, y() + h() - 56);
        }
    }
    fl_color(FL_FOREGROUND_COLOR);
    fl_font(FL_HELVETICA, 15);
    fl_draw(explanation_.c_str(), x() + 18, y() + h() - 44, w() - 36, 38,
            FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
}

void ArrayView::drawCells() const
{
    constexpr int perRow = 10;
    constexpr int gap = 8;
    constexpr int topMargin = 43;
    constexpr int footerSpace = 76;
    const int count = static_cast<int>(step_->numbers.size());
    const int extraHeight = max(0, h() - minimumArrayHeight);
    const int cellHeight = min(70, 35 + extraHeight / 10);
    const int maximumCellWidth = min(168, 96 + extraHeight / 6);
    const int rowHeight = cellHeight + 20;
    const int rows = (count + perRow - 1) / perRow;
    const int freeHeight = h() - topMargin - footerSpace - rows * rowHeight;
    const int top = y() + topMargin + max(0, freeHeight / 2);
    for (int first = 0; first < count; first += perRow) {
        const int columns = min(perRow, count - first);
        const int width = min(maximumCellWidth, (w() - 44 - (columns - 1) * gap) / columns);
        const int rowWidth = columns * width + (columns - 1) * gap;
        const int left = x() + (w() - rowWidth) / 2;
        for (int column = 0; column < columns; ++column) {
            drawCell(static_cast<size_t>(first + column), left + column * (width + gap),
                     top + (first / perRow) * rowHeight, width, cellHeight);
        }
    }
}

void ArrayView::drawCell(size_t index, int left, int top, int width, int height) const
{
    fl_rectf(left, top, width, height, cellBackground(index));
    fl_rect(left, top, width, height, line);
    fl_color(FL_FOREGROUND_COLOR);
    const string number = step_->holeIndex == index ? "—" : to_string(step_->numbers[index]);
    const int fontSize = min(24, 14 + (height - 35) / 3);
    fl_font(FL_COURIER_BOLD, fontSize);
    const double textWidth = fl_width(number.c_str());
    if (textWidth > width - 8) {
        fl_font(FL_COURIER_BOLD, static_cast<int>(fontSize * (width - 8) / textWidth));
    }
    fl_draw(number.c_str(), left, top, width, height, FL_ALIGN_CENTER);
    fl_color(FL_DARK3);
    fl_font(FL_HELVETICA, 12);
    const string position = to_string(index);
    fl_draw(position.c_str(), left, top + height + 1, width, 16, FL_ALIGN_CENTER);
}

Fl_Color ArrayView::cellBackground(size_t index) const
{
    if (step_->holeIndex == index) {
        return grayLight;
    }
    if (step_->secondIndex == index) {
        return amberLight;
    }
    if (step_->firstIndex == index) {
        return blueLight;
    }
    return index < step_->sortedCount ? greenLight : FL_WHITE;
}

MainWindow::MainWindow(filesystem::path theoryFolder, filesystem::path resultsPath)
    : Fl_Double_Window(minimumWindowWidth, minimumWindowHeight, "Сортировка выбором и вставками"),
      theoryFolder_(move(theoryFolder)), resultsPath_(move(resultsPath))
{
    createControls();
    connectCallbacks();
    end();
    resizable(arrayView_);
    size_range(minimumWindowWidth, minimumWindowHeight);

    // Размещаем окно по центру рабочей области первого экрана.
    int screenX, screenY, screenWidth, screenHeight;
    Fl::screen_work_area(screenX, screenY, screenWidth, screenHeight, 0);
    const int width = clamp(screenWidth - 48, minimumWindowWidth, initialWindowWidth);
    const int height = clamp(screenHeight - 72, minimumWindowHeight, initialWindowHeight);
    screen_num(0);
    resize(screenX + max(0, (screenWidth - width) / 2),
           screenY + max(0, (screenHeight - height) / 2), width, height);

    start();
}

MainWindow::~MainWindow()
{
    stopPlayback();
}

void MainWindow::createControls()
{
    makeLabel(22, 14, 100, 20, "Массив");
    makeLabel(444, 14, 250, 20, "Алгоритм");
    input_ = new Fl_Input(22, 38, 298, 32);
    input_->value("7 3 5 1");
    input_->when(FL_WHEN_CHANGED);
    open_ = new Fl_Button(326, 38, 106, 32, "Открыть файл");
    algorithm_ = new Fl_Choice(444, 38, 250, 32);
    algorithm_->add("Сортировка выбором");
    algorithm_->add("Сортировка вставками");
    algorithm_->value(0);
    start_ = new Fl_Button(706, 38, 92, 32, "Начать");
    quiz_ = new Fl_Button(808, 38, 90, 32, "Тест");
    auto* cases = new Fl_Menu_Button(270, 10, 162, 24, "Особые случаи");
    static constexpr pair<const char*, const char*> examples[] = {
        {"Один элемент", "42"},
        {"Уже отсортирован", "1 2 3 4"},
        {"Обратный порядок", "4 3 2 1"},
        {"Повторяющиеся числа", "2 2 1"}
    };
    for (const auto& example : examples) {
        cases->add(example.first);
    }
    cases->callback([](Fl_Widget* widget, void* data) {
        auto* window = static_cast<MainWindow*>(data);
        const auto& [title, numbers] = examples[static_cast<Fl_Menu_Button*>(widget)->value()];
        window->input_->value(numbers);
        window->start();
        window->status_->copy_label(format("Особый случай: {}", title).c_str());
    }, this);
    auto* help = new Fl_Menu_Button(780, 10, 118, 24, "Справка");
    help->add("Как работать с программой", FL_F + 1,
              [](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->openHelp(); }, this);
    help->add("О программе", 0,
              [](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->showWelcome(); }, this);
    status_ = makeLabel(22, 76, 876, 24, "");
    arrayView_ = new ArrayView(22, 105, 876, minimumArrayHeight);
    createComparison();

    first_ = new Fl_Button(22, 424, 108, 32, "Сначала");
    previous_ = new Fl_Button(142, 424, 108, 32, "Назад");
    next_ = new Fl_Button(262, 424, 108, 32, "Вперёд");
    result_ = new Fl_Button(382, 424, 120, 32, "Результат");
    theory_ = new Fl_Button(514, 424, 108, 32, "Теория");
    save_ = new Fl_Button(634, 424, 106, 32, "Сохранить");
    play_ = new Fl_Button(752, 424, 146, 32, "Автопоказ");
}

void MainWindow::createComparison()
{
    auto* panel = new Fl_Box(22, 332, 876, 82);
    panel->box(FL_BORDER_BOX);
    panel->color(FL_WHITE);
    makeLabel(38, 336, 230, 22, "Итоги сортировки")->labelfont(FL_HELVETICA_BOLD);
    makeLabel(38, 360, 230, 22, "Выбором");
    makeLabel(38, 384, 230, 22, "Вставками");

    constexpr std::array headings{"Сравнения", "Обмены", "Сдвиги"};
    for (size_t column = 0; column < headings.size(); ++column) {
        const int x = 300 + 190 * static_cast<int>(column);
        auto* heading = new Fl_Box(x, 336, 184, 22, headings[column]);
        heading->labelfont(FL_HELVETICA_BOLD);
        comparisonCells_[column] = new Fl_Box(x, 360, 184, 22, "—");
        comparisonCells_[column + headings.size()] = new Fl_Box(x, 384, 184, 22, "—");
    }
}

void MainWindow::connectCallbacks()
{
    start_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->start(); }, this);
    quiz_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->openQuiz(); }, this);
    open_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->openArray(); }, this);
    input_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->invalidateHistory(true); }, this);
    algorithm_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->invalidateHistory(false); }, this);
    first_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->seek(0); }, this);
    previous_->callback([](Fl_Widget*, void* data) {
        auto* window = static_cast<MainWindow*>(data);
        if (window->player_.index() > 0) {
            window->seek(window->player_.index() - 1);
        }
    }, this);
    next_->callback([](Fl_Widget*, void* data) {
        auto* window = static_cast<MainWindow*>(data);
        window->seek(window->player_.index() + 1);
    }, this);
    result_->callback([](Fl_Widget*, void* data) {
        auto* window = static_cast<MainWindow*>(data);
        if (window->player_.size() > 0) {
            window->seek(window->player_.size() - 1);
        }
    }, this);
    theory_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->openTheory(); }, this);
    save_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->saveResult(); }, this);
    play_->callback([](Fl_Widget*, void* data) { static_cast<MainWindow*>(data)->togglePlayback(); }, this);
}

void MainWindow::start()
{
    stopPlayback();
    const auto numbers = parseArray(input_->value());
    if (!numbers) {
        player_.load({});
        clearComparison();
        status_->copy_label(numbers.error().c_str());
        showStep();
        input_->take_focus();
        return;
    }

    const bool showSelection = algorithm_->value() == 0;
    auto selection = SortingAlgorithms::selectionSort(*numbers, showSelection);
    auto insertion = SortingAlgorithms::insertionSort(*numbers, !showSelection);
    showComparison(selection.counts, insertion.counts);
    player_.load(showSelection ? move(selection.steps) : move(insertion.steps));
    if (numbers->size() == 1) {
        player_.seek(player_.size() - 1);
    }
    status_->copy_label("От 1 до 20 целых чисел через пробел");
    showStep();
}

void MainWindow::invalidateHistory(bool arrayChanged)
{
    stopPlayback();
    player_.load({});
    if (arrayChanged) {
        clearComparison();
    }
    status_->copy_label("От 1 до 20 целых чисел через пробел");
    showStep();
}

void MainWindow::showComparison(const OperationCounts& selection, const OperationCounts& insertion)
{
    const std::array totals{selection.comparisons, selection.swaps, selection.shifts,
                            insertion.comparisons, insertion.swaps, insertion.shifts};
    for (size_t i = 0; i < totals.size(); ++i) {
        comparisonCells_[i]->copy_label(to_string(totals[i]).c_str());
    }
}

void MainWindow::clearComparison()
{
    for (auto* cell : comparisonCells_) {
        cell->label("—");
    }
}

void MainWindow::showStep()
{
    const Step* step = player_.current();
    arrayView_->present(step, player_.index(), player_.size());
    const bool canGoBack = player_.index() > 0;
    const bool canGoForward = player_.index() + 1 < player_.size();
    setEnabled(*first_, canGoBack);
    setEnabled(*previous_, canGoBack);
    setEnabled(*next_, canGoForward);
    setEnabled(*result_, canGoForward);
    setEnabled(*save_, step && step->operation == Operation::Finish);
    setEnabled(*play_, canGoForward);
}

void MainWindow::seek(size_t index)
{
    stopPlayback();
    player_.seek(index);
    showStep();
}

void MainWindow::togglePlayback()
{
    if (playing_) {
        stopPlayback();
    } else if (player_.index() + 1 < player_.size()) {
        playing_ = true;
        play_->label("Пауза");
        Fl::add_timeout(playbackInterval, timerTick, this);
    }
}

void MainWindow::stopPlayback()
{
    if (!playing_) {
        return;
    }
    Fl::remove_timeout(timerTick, this);
    playing_ = false;
    play_->label("Автопоказ");
}

void MainWindow::openTheory()
{
    stopPlayback();
    theoryWindow().openPage(algorithm_->value() == 0 ? "selection.html" : "insertion.html");
}

void MainWindow::openHelp()
{
    stopPlayback();
    theoryWindow().openHelp();
}

void MainWindow::showWelcome()
{
    stopPlayback();
    if (!welcomeWindow_) {
        welcomeWindow_ = make_unique<Fl_Double_Window>(650, 204, "О программе");
        welcomeWindow_->begin();
        auto* title = new Fl_Box(20, 14, 610, 30, "КУРСОВОЙ ПРОЕКТ");
        title->labelfont(FL_HELVETICA_BOLD);
        title->labelsize(22);
        auto* subject = new Fl_Box(20, 48, 610, 25,
            "Учебно-демонстрационная программа «Сортировка выбором и вставками»");
        subject->labelfont(FL_HELVETICA_BOLD);
        new Fl_Box(20, 73, 610, 22, "по дисциплине «Алгоритмы и структуры данных»");
        new Fl_Box(20, 109, 610, 22, "Выполнила Илюшенко Виктория Александровна");
        new Fl_Box(20, 131, 610, 22, "Группа ДИНРБ2");
        auto* close = new Fl_Return_Button(510, 158, 120, 32, "Закрыть");
        close->callback([](Fl_Widget*, void* data) { static_cast<Fl_Double_Window*>(data)->hide(); },
                        welcomeWindow_.get());
        welcomeWindow_->end();
        welcomeWindow_->set_modal();
    }
    welcomeWindow_->position(x() + (w() - welcomeWindow_->w()) / 2,
                             y() + (h() - welcomeWindow_->h()) / 2);
    welcomeWindow_->show();
}

TheoryWindow& MainWindow::theoryWindow()
{
    if (!theoryWindow_) {
        theoryWindow_ = make_unique<TheoryWindow>(theoryFolder_);
    }
    return *theoryWindow_;
}

void MainWindow::openQuiz()
{
    stopPlayback();
    if (!quizWindow_) {
        const auto bankPath = theoryFolder_.parent_path() / "quiz" / "questions.bank";
        quizWindow_ = make_unique<QuizWindow>(bankPath, resultsPath_, theoryWindow());
    }
    quizWindow_->show();
}

optional<filesystem::path> MainWindow::chooseTextFile(bool saving)
{
    stopPlayback();
    using Chooser = Fl_Native_File_Chooser;
    Chooser chooser(saving ? Chooser::BROWSE_SAVE_FILE : Chooser::BROWSE_FILE);
    chooser.title(saving ? "Сохранить результат" : "Открыть файл массива");
    chooser.filter("Текстовые файлы\t*.txt");
    if (saving) {
        chooser.options(Chooser::SAVEAS_CONFIRM);
        chooser.preset_file("result.txt");
    }

    const auto result = showFileDialog(chooser);
    if (!result) {
        status_->copy_label(result.error());
        return nullopt;
    }
    return *result;
}

void MainWindow::openArray()
{
    const auto path = chooseTextFile(false);
    if (!path) {
        return;
    }
    const auto text = loadArrayText(*path);
    if (!text) {
        status_->copy_label(text.error().c_str());
        return;
    }
    input_->value(text->c_str());
    invalidateHistory(true);
    status_->copy_label("Массив загружен. Выберите алгоритм и нажмите «Начать».");
}

void MainWindow::saveResult()
{
    const Step* step = player_.current();
    if (!step || step->operation != Operation::Finish) {
        return;
    }
    if (const auto path = chooseTextFile(true)) {
        const auto result = saveArrayText(*path, step->numbers);
        status_->copy_label(result ? "Результат сохранён." : result.error().c_str());
    }
}

void MainWindow::timerTick(void* data)
{
    auto* window = static_cast<MainWindow*>(data);
    window->player_.seek(window->player_.index() + 1);
    if (window->player_.index() + 1 < window->player_.size()) {
        Fl::repeat_timeout(playbackInterval, timerTick, window);
    } else {
        window->stopPlayback();
    }
    window->showStep();
}

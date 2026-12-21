#include "QuizWindow.h"

#include "FileDialog.h"
#include "QuizBankFile.h"
#include "QuizResults.h"
#include "TheoryWindow.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Multiline_Output.H>
#include <FL/fl_ask.H>

#include <algorithm>
#include <charconv>
#include <format>
#include <string_view>
#include <utility>

using namespace std;

namespace {

struct Topic {
    const char* id;
    const char* name;
    const char* page;
};

constexpr array topics{
    Topic{"intro", "Основные понятия", "intro.html"},
    Topic{"selection", "Сортировка выбором", "selection.html"},
    Topic{"insertion", "Сортировка вставками", "insertion.html"},
    Topic{"comparison", "Сравнение сортировок", "comparison.html"},
};

Fl_Box* makeLabel(int x, int y, int w, int h, const char* text)
{
    auto* label = new Fl_Box(x, y, w, h, text);
    label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    return label;
}

const char* theoryPage(const vector<string>& questionTopics)
{
    for (const auto& id : questionTopics) {
        for (const Topic& topic : topics) {
            if (id == topic.id) {
                return topic.page;
            }
        }
    }
    return "index.html";
}

optional<int> positiveInteger(string_view text)
{
    int number = 0;
    const auto* end = text.data() + text.size();
    const auto [last, error] = from_chars(text.data(), end, number);
    return error == errc{} && last == end && number > 0 ? optional{number} : nullopt;
}

const char* reasonText(QuizEnd reason)
{
    switch (reason) {
    case QuizEnd::AllAnswered: return "Получены ответы на все вопросы.";
    case QuizEnd::Timeout: return "Время тестирования истекло.";
    case QuizEnd::ErrorLimit: return "Достигнут предел числа ошибок.";
    case QuizEnd::WrongFraction: return "Доля неверных ответов превысила заданный предел.";
    }
    return "Тест завершён.";
}

optional<filesystem::path> chooseBankFile(const char* title, bool encrypted, bool saving)
{
    Fl_Native_File_Chooser chooser(saving ? Fl_Native_File_Chooser::BROWSE_SAVE_FILE
                                         : Fl_Native_File_Chooser::BROWSE_FILE);
    chooser.title(title);
    chooser.filter(encrypted ? "Зашифрованный банк\t*.bank" : "Текстовый банк\t*.txt");
    if (saving) {
        chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
        chooser.preset_file(encrypted ? "questions.bank" : "questions.txt");
    }
    const auto result = showFileDialog(chooser);
    if (!result) {
        fl_alert("%s", result.error());
        return nullopt;
    }
    return *result;
}

} // namespace

QuizWindow::QuizWindow(filesystem::path bankPath, filesystem::path resultsPath, TheoryWindow& theoryWindow)
    : Fl_Double_Window(760, 608, "Проверка знаний"), defaultBankPath_(move(bankPath)),
      resultsPath_(move(resultsPath)), theoryWindow_(theoryWindow)
{
    createSettings();
    createAnswerControls();
    connectCallbacks();
    end();
    set_modal();
    showQuestion();
}

QuizWindow::~QuizWindow()
{
    Fl::remove_timeout(timerTick, this);
}

void QuizWindow::createSettings()
{
    makeLabel(16, 10, 112, 22, "Вопросов");
    makeLabel(132, 10, 180, 22, "Тема");
    makeLabel(324, 10, 151, 22, "Сложность до");
    makeLabel(484, 10, 143, 22, "Режим");
    count_ = new Fl_Int_Input(16, 35, 105, 30);
    count_->value("5");
    topic_ = new Fl_Choice(132, 35, 180, 30);
    topic_->add("Все темы");
    for (const Topic& topic : topics) {
        topic_->add(topic.name);
    }
    topic_->value(0);
    level_ = new Fl_Choice(324, 35, 150, 30);
    level_->add("Минимальная|Базовая|Повышенная");
    level_->value(2);
    mode_ = new Fl_Choice(484, 35, 144, 30);
    mode_->add("Обучающий|Контрольный");
    mode_->value(0);
    start_ = new Fl_Button(638, 35, 106, 30, "Начать");

    makeLabel(16, 73, 147, 20, "Лимит времени, с");
    makeLabel(174, 73, 147, 20, "Предел ошибок");
    makeLabel(332, 73, 176, 20, "Доля ошибок (0–1)");
    seconds_ = new Fl_Int_Input(16, 95, 147, 28);
    errors_ = new Fl_Int_Input(174, 95, 147, 28);
    fraction_ = new Fl_Input(332, 95, 172, 28);
    makeLabel(516, 73, 228, 20, "Пустое поле отключает лимит");
    bankMenu_ = new Fl_Menu_Button(516, 95, 228, 28, "Банк вопросов");
}

void QuizWindow::createAnswerControls()
{
    progress_ = makeLabel(16, 137, 470, 22, "");
    countdown_ = makeLabel(516, 137, 228, 22, "");
    question_ = new Fl_Multiline_Output(16, 164, 728, 102);
    question_->wrap(1);
    answer_ = new Fl_Input(16, 275, 728, 32);
    for (size_t i = 0; i < options_.size(); ++i) {
        options_[i] = new Fl_Check_Button(16, 272 + static_cast<int>(i) * 29, 728, 29);
        options_[i]->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT | FL_ALIGN_WRAP);
    }
    status_ = makeLabel(16, 535, 728, 26, "");
    submit_ = new Fl_Button(16, 564, 128, 30, "Ответить");
    hint_ = new Fl_Button(154, 564, 120, 30, "Подсказка");
    theory_ = new Fl_Button(284, 564, 120, 30, "Теория");
    save_ = new Fl_Button(422, 564, 189, 30, "Сохранить результат");
    close_ = new Fl_Button(624, 564, 120, 30, "Закрыть");
}

void QuizWindow::connectCallbacks()
{
    bankMenu_->add("Подключить банк…", 0,
                   [](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->connectBank(); }, this);
    bankMenu_->add("Подключить учебный банк", 0,
                   [](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->useDemoBank(); }, this);
    bankMenu_->add("Зашифровать текстовый файл…", 0,
                   [](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->convertBank(true); }, this);
    bankMenu_->add("Расшифровать банк…", 0,
                   [](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->convertBank(false); }, this);
    start_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->startSession(); }, this);
    submit_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->submitAnswer(); }, this);
    hint_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->showHint(); }, this);
    theory_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->openTheory(); }, this);
    save_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->saveResultAs(); }, this);
    close_->callback([](Fl_Widget*, void* data) { static_cast<QuizWindow*>(data)->hide(); }, this);
}

expected<QuizSettings, string> QuizWindow::readSettings() const
{
    QuizSettings settings;
    const auto count = positiveInteger(count_->value());
    if (!count) {
        return unexpected("Введите количество вопросов больше нуля.");
    }
    settings.count = static_cast<size_t>(*count);
    if (topic_->value() > 0) {
        settings.topics.push_back(topics[static_cast<size_t>(topic_->value() - 1)].id);
    }
    settings.maximumLevel = level_->value() + 1;
    settings.mode = mode_->value() == 0 ? QuizMode::Training : QuizMode::Control;
    if (seconds_->size() > 0) {
        const auto seconds = positiveInteger(seconds_->value());
        if (!seconds) return unexpected("Лимит времени должен быть целым числом секунд больше нуля.");
        settings.timeLimit = chrono::seconds(*seconds);
    }
    if (errors_->size() > 0) {
        const auto errors = positiveInteger(errors_->value());
        if (!errors) return unexpected("Предел ошибок должен быть целым числом больше нуля.");
        settings.errorLimit = static_cast<size_t>(*errors);
    }
    if (fraction_->size() > 0) {
        string fraction = fraction_->value();
        replace(fraction.begin(), fraction.end(), ',', '.');
        double value = 0;
        const auto end = fraction.data() + fraction.size();
        const auto [last, error] = from_chars(fraction.data(), end, value);
        if (error != errc{} || last != end || !(value > 0 && value < 1)) {
            return unexpected("Доля ошибок должна быть больше 0 и меньше 1, например 0,5.");
        }
        settings.wrongFraction = value;
    }
    return settings;
}

bool QuizWindow::loadBank(const filesystem::path& path, string_view password)
{
    auto questions = QuizBankFile::loadEncrypted(path, password);
    if (!questions) {
        status_->copy_label(questions.error().c_str());
        return false;
    }
    activeBank_ = move(*questions);
    return true;
}

void QuizWindow::connectBank()
{
    const auto path = chooseBankFile("Подключить банк вопросов", true, false);
    if (!path) {
        return;
    }
    const char* password = fl_password("Введите пароль банка вопросов.", "");
    if (password && loadBank(*path, password)) {
        status_->copy_label(format("Банк подключён. Доступно вопросов — {}.", activeBank_.size()).c_str());
    }
}

void QuizWindow::useDemoBank()
{
    if (loadBank(defaultBankPath_, QuizBankFile::demoPassword)) {
        status_->copy_label("Учебный банк подключён.");
    }
}

void QuizWindow::convertBank(bool encrypting)
{
    const auto source = chooseBankFile(encrypting ? "Открыть текстовый банк" : "Открыть зашифрованный банк",
                                       !encrypting, false);
    if (!source) {
        return;
    }
    const auto destination = chooseBankFile(encrypting ? "Сохранить зашифрованный банк" : "Сохранить текстовый банк",
                                            encrypting, true);
    if (!destination) {
        return;
    }
    const char* entered = fl_password(encrypting ? "Задайте пароль для нового банка." : "Введите пароль банка вопросов.", "");
    if (!entered) {
        return;
    }
    const string password(entered);
    if (encrypting) {
        const char* confirmation = fl_password("Повторите пароль нового банка.", "");
        if (!confirmation) {
            return;
        }
        if (password != confirmation) {
            status_->copy_label("Пароли не совпадают. Файл не сохранён.");
            return;
        }
    }
    const auto result = encrypting ? QuizBankFile::encryptFile(*source, *destination, password)
                                   : QuizBankFile::decryptFile(*source, *destination, password);
    status_->copy_label(result ? (encrypting ? "Зашифрованный банк сохранён." : "Текстовый банк сохранён.")
                               : result.error().c_str());
}

void QuizWindow::startSession()
{
    const auto settings = readSettings();
    if (!settings) {
        status_->copy_label(settings.error().c_str());
        return;
    }
    if (activeBank_.empty() && !loadBank(defaultBankPath_, QuizBankFile::demoPassword)) {
        return;
    }
    const auto started = session_.start(activeBank_, *settings);
    if (!started) {
        status_->copy_label(started.error().c_str());
        return;
    }
    completedAt_.reset();
    resultSaved_ = false;
    Fl::remove_timeout(timerTick, this);
    if (session_.timeLeft()) {
        Fl::add_timeout(0.2, timerTick, this);
    }
    status_->copy_label("");
    showQuestion();
}

void QuizWindow::showQuestion()
{
    const auto* current = session_.current();
    const auto result = session_.result();
    const bool training = current && session_.mode() == QuizMode::Training;
    Fl_Widget* const settings[]{count_, topic_, level_, mode_, start_, seconds_, errors_, fraction_, bankMenu_};
    for (Fl_Widget* setting : settings) {
        if (current) setting->deactivate();
        else setting->activate();
    }
    for (auto* option : options_) {
        option->value(0);
        option->hide();
    }
    answer_->value("");
    answer_->hide();
    if (!training || current->hint.empty()) hint_->hide();
    else hint_->show();
    if (training) theory_->show();
    else theory_->hide();
    if (completedAt_ && !resultSaved_) save_->show();
    else save_->hide();
    updateCountdown();

    if (!current) {
        submit_->deactivate();
        progress_->copy_label(result.maximumPoints == 0 ? "" : "Результат");
        const auto text = result.maximumPoints == 0
            ? "Выберите настройки и нажмите «Начать»."
            : format("{}\nВерно — {}. Ошибок — {}. Без ответа — {}.\nБаллы — {} из {}. Итог — {:.1f}%.",
                     reasonText(*session_.endReason()),
                     result.correct, result.incorrect, result.unanswered, result.points,
                     result.maximumPoints, result.percentage());
        question_->value(text.c_str());
        return;
    }

    const auto label = format("Вопрос {} из {}", result.correct + result.incorrect + 1,
                              result.correct + result.incorrect + result.unanswered);
    progress_->copy_label(label.c_str());
    question_->value(current->text.c_str());
    submit_->activate();
    if (current->type == QuestionType::Open) {
        answer_->show();
        answer_->take_focus();
        return;
    }
    for (size_t i = 0; i < current->options.size(); ++i) {
        options_[i]->copy_label(current->options[i].c_str());
        options_[i]->show();
    }
}

vector<size_t> QuizWindow::selectedChoices() const
{
    vector<size_t> choices;
    for (size_t i = 0; i < options_.size(); ++i) {
        if (options_[i]->visible() && options_[i]->value()) {
            choices.push_back(i + 1);
        }
    }
    return choices;
}

void QuizWindow::submitAnswer()
{
    const auto* question = session_.current();
    if (!question) {
        return;
    }
    const auto checked = question->type == QuestionType::Open
        ? session_.submit(answer_->value()) : session_.submit(selectedChoices());
    if (session_.endReason()) {
        showResult();
        return;
    }
    if (!checked) {
        status_->copy_label("Введите ответ или отметьте варианты.");
        return;
    }
    if (session_.current() && session_.mode() == QuizMode::Training) {
        status_->copy_label(*checked ? "Предыдущий ответ верный." : "В предыдущем ответе есть ошибка.");
    } else {
        status_->copy_label("");
    }
    showQuestion();
}

void QuizWindow::showHint()
{
    const auto* question = session_.current();
    if (question && session_.mode() == QuizMode::Training) {
        status_->copy_label(question->hint.c_str());
    }
}

void QuizWindow::openTheory()
{
    const auto* question = session_.current();
    if (question && session_.mode() == QuizMode::Training) {
        theoryWindow_.openPage(theoryPage(question->topics));
    }
}

void QuizWindow::updateCountdown()
{
    const auto remaining = session_.timeLeft();
    const auto text = remaining ? format("Осталось {} с", remaining->count()) : "";
    countdown_->copy_label(text.c_str());
}

void QuizWindow::showResult()
{
    Fl::remove_timeout(timerTick, this);
    if (!completedAt_) {
        completedAt_ = chrono::system_clock::now();
        saveResult(resultsPath_);
    }
    showQuestion();
}

void QuizWindow::saveResult(const filesystem::path& path)
{
    const auto saved = QuizResults::append(path, session_.mode(), session_.result(), *completedAt_);
    resultSaved_ = saved.has_value();
    status_->copy_label(saved ? "Результат сохранён в журнале TSV." : saved.error().c_str());
    if (saved) save_->hide();
    else save_->show();
}

void QuizWindow::saveResultAs()
{
    if (!completedAt_ || resultSaved_) {
        return;
    }
    Fl_Native_File_Chooser chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    chooser.title("Сохранить результат тестирования");
    chooser.filter("Журнал результатов\t*.tsv");
    chooser.preset_file("results.tsv");
    const auto result = showFileDialog(chooser);
    if (!result) {
        status_->copy_label(result.error());
    } else if (const auto& path = *result) {
        saveResult(*path);
    }
}

void QuizWindow::timerTick(void* data)
{
    auto* window = static_cast<QuizWindow*>(data);
    window->session_.updateTime();
    if (window->session_.endReason()) {
        window->showResult();
    } else {
        window->updateCountdown();
        Fl::repeat_timeout(0.2, timerTick, window);
    }
}

# Сортировка выбором и вставками

Учебно-демонстрационная программа по дисциплине «Алгоритмы и структуры данных». В ней можно прочитать теорию, проследить сортировку своего массива по шагам и проверить себя в тесте. Автор курсового проекта — Виктория Илюшенко, группа ДИНРБ2.

## Как собрать и запустить

Нужны Windows x64, Visual Studio 2026 с компонентом «Разработка классических приложений на C++», MSVC v145 и Windows SDK. Проекты используют C++23. Заголовки и статические библиотеки FLTK 1.4.5 для обеих конфигураций, а также doctest уже находятся в [third_party](SortingProject/third_party).

1. Склонируйте репозиторий или скачайте архив через **Code → Download ZIP** и распакуйте его.
2. Откройте [SortingProject.slnx](SortingProject/SortingProject.slnx) в Visual Studio и выберите **Debug | x64** или **Release | x64**.
3. Нажмите **Ctrl+Shift+B** для сборки и **F5** для запуска. Стартовый проект — `SortingProject`. Сборка копирует страницы теории и учебный банк вопросов в каталог рядом с программой.

Из **Developer PowerShell for VS** в корне репозитория можно собрать решение и запустить модульные тесты так.

```powershell
msbuild .\SortingProject\SortingProject.slnx /m:1 /p:Configuration=Debug /p:Platform=x64
.\SortingProject\x64\Debug\SortingProject.Tests.exe
```

Для проверки второй конфигурации замените `Debug` на `Release` в обеих командах.

## Что попробовать

1. Введите `7 3 5 1`, выберите сортировку выбором и нажмите **Начать**. Просмотрите несколько шагов кнопками **Вперёд** и **Назад**, затем откройте **Результат**.
2. В результате проверьте, что оба алгоритма получили `1 3 5 7`. На этом массиве сортировка выбором делает 6 сравнений и 1 обмен, а вставками — 6 сравнений и 5 сдвигов. Ещё можно выбрать сортировку вставками и просмотреть её шаги.
3. Откройте **Теория**, чтобы прочитать объяснение выбранного алгоритма. В окне **Тест** можно пройти проверку по учебному банку и посмотреть результат.

Ввод принимает от 1 до 20 целых чисел, разделённых пробельными символами. Массив можно загрузить из текстового файла, а полученный результат — сохранить. Формат вопросов и порядок подключения собственного банка описаны в [инструкции к банку](SortingProject/quiz/README.txt).

## Как читать код

| С чего начать | Что происходит |
| --- | --- |
| [main.cpp](SortingProject/main.cpp) | Создаёт главное окно, определяет расположение учебных материалов и запускает обработку событий FLTK. |
| [MainWindow.h](SortingProject/MainWindow.h) и [MainWindow.cpp](SortingProject/MainWindow.cpp) | Хранят элементы окна, связывают кнопки с действиями и показывают состояние массива. Начните с `MainWindow::start()`. |
| [SortingAlgorithms.h](SortingProject/SortingAlgorithms.h) и [SortingAlgorithms.cpp](SortingProject/SortingAlgorithms.cpp) | Определяют, что такое шаг и результат запуска, считают операции и формируют историю шагов. Для сравнения оба алгоритма получают один исходный массив, а подробная история сохраняется только для выбранного алгоритма. |
| [TracePlayer.cpp](SortingProject/TracePlayer.cpp) | Переключает текущий шаг в сохранённой истории. |
| [ArrayInput.cpp](SortingProject/ArrayInput.cpp), [ArrayFile.cpp](SortingProject/ArrayFile.cpp) и [FileDialog.h](SortingProject/FileDialog.h) | Проверяют введённые числа, читают и записывают массивы, обрабатывают ответ системного окна выбора файла. |
| [TheoryWindow.cpp](SortingProject/TheoryWindow.cpp) и [theory](SortingProject/theory) | Показывают HTML-страницы теории, определения и справку. |
| [QuizWindow.cpp](SortingProject/QuizWindow.cpp), [QuizSession.cpp](SortingProject/QuizSession.cpp) и [QuizGrader.cpp](SortingProject/QuizGrader.cpp) | Отвечают за интерфейс теста, ход сеанса и оценивание ответов. [QuestionBank.cpp](SortingProject/QuestionBank.cpp) разбирает вопросы, [QuizBankFile.cpp](SortingProject/QuizBankFile.cpp) загружает банк, а [QuizResults.cpp](SortingProject/QuizResults.cpp) записывает результаты. |
| [tests](SortingProject/tests) | Содержит модульные тесты логики на doctest. Ручные сценарии работы с окном описаны в пояснительной записке. |

## Документы

- [Пояснительная записка](docs/course-report.docx) описывает технический и рабочий проект, сценарии испытаний и содержит техническое задание в приложении.
- [Практикум по коду](docs/practicum.docx) объясняет C++ и ООП на примерах проекта и ведёт от алгоритмов к интерфейсу. В конце приведены листинги с пояснениями.
- [Методические указания по выполнению курсового проекта](docs/requirements/course-methodology.pdf) и [требования к учебно-демонстрационной программе](docs/requirements/program-requirements.pdf) задают состав проекта.
- [Методичка по оформлению 2026](docs/requirements/report-formatting-2026.pdf), [шаблон титульного листа и задания](docs/requirements/cover-template-2026.docx) и [пример пояснительной записки](docs/requirements/report-example.pdf) показывают, как оформить курсовой. Номера зачётных книжек в этих материалах и в проектной записке закрыты.

В исходных требованиях к программе указаны C++14, Windows XP и Linux, а также установочный пакет. В репозитории находится реализация на C++23 для Windows x64 с решением Visual Studio. Установочный пакет и сборка для Linux в комплект не входят.

## Сторонние библиотеки

- Программа использует FLTK 1.4.5. В репозитории есть [лицензия](SortingProject/third_party/fltk/COPYING) и библиотеки для Windows x64. Полный исходный код зависимости доступен в [релизе FLTK 1.4.5](https://github.com/fltk/fltk/releases/tag/release-1.4.5).
- Для модульных тестов используется doctest. См. [лицензию doctest](SortingProject/third_party/doctest/LICENSE.txt).

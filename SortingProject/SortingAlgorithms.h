#pragma once

#include <cstddef>
#include <optional>
#include <vector>

enum class Operation {
    Start,
    Compare,
    NewMinimum,
    Swap,
    PassComplete,
    SaveKey,
    Shift,
    Insert,
    Finish,
};

struct Step {
    std::vector<int> numbers;
    Operation operation;
    std::size_t sortedCount = 0;
    // Индексы ячеек, которые участвуют в текущей операции.
    std::optional<std::size_t> firstIndex = std::nullopt;
    std::optional<std::size_t> secondIndex = std::nullopt;
    // Пока ключ хранится отдельно, одна позиция показана как свободная.
    std::optional<int> key = std::nullopt;
    std::optional<std::size_t> holeIndex = std::nullopt;
};

struct OperationCounts {
    std::size_t comparisons = 0;
    std::size_t swaps = 0;
    std::size_t shifts = 0;
};

struct SortRun {
    std::vector<Step> steps;
    OperationCounts counts;
};

class SortingAlgorithms {
public:
    static std::vector<Step> selectionSort(std::vector<int> numbers);
    static std::vector<Step> insertionSort(std::vector<int> numbers);
    static SortRun selectionSort(std::vector<int> numbers, bool keepSteps);
    static SortRun insertionSort(std::vector<int> numbers, bool keepSteps);
    static OperationCounts countOperations(const std::vector<Step>& steps);
};

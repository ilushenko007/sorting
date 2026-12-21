#include "SortingAlgorithms.h"

#include <utility>

using namespace std;

namespace {

void countOperation(OperationCounts& counts, Operation operation)
{
    switch (operation) {
    case Operation::Compare: ++counts.comparisons; break;
    case Operation::Swap:    ++counts.swaps;        break;
    case Operation::Shift:   ++counts.shifts;       break;
    default: break;
    }
}

struct StepRecorder {
    const vector<int>& numbers;
    bool keepSteps;
    SortRun result;

    void record(Step step)
    {
        countOperation(result.counts, step.operation);
        if (keepSteps) {
            step.numbers = numbers;
            result.steps.push_back(move(step));
        }
    }
};

// На каждом сравнении первый индекс указывает на текущий минимум.
size_t findMinimum(const vector<int>& numbers, size_t position, StepRecorder& recorder)
{
    size_t minimumIndex = position;
    for (size_t currentIndex = position + 1; currentIndex < numbers.size(); ++currentIndex) {
        recorder.record({.operation = Operation::Compare, .sortedCount = position,
                         .firstIndex = minimumIndex, .secondIndex = currentIndex});
        if (numbers[currentIndex] < numbers[minimumIndex]) {
            minimumIndex = currentIndex;
            recorder.record({.operation = Operation::NewMinimum, .sortedCount = position,
                             .firstIndex = minimumIndex});
        }
    }
    return minimumIndex;
}

// Сохраняем ключ до первого сдвига, который может перезаписать его ячейку.
void insertKey(vector<int>& numbers, size_t index, StepRecorder& recorder)
{
    const int key = numbers[index];
    size_t holeIndex = index;
    recorder.record({.operation = Operation::SaveKey, .sortedCount = index,
                     .firstIndex = index, .key = key, .holeIndex = holeIndex});

    while (holeIndex > 0) {
        const size_t leftIndex = holeIndex - 1;
        recorder.record({.operation = Operation::Compare, .sortedCount = index,
                         .firstIndex = leftIndex, .key = key, .holeIndex = holeIndex});
        if (numbers[leftIndex] <= key) {
            break;
        }

        numbers[holeIndex] = numbers[leftIndex];
        recorder.record({.operation = Operation::Shift, .sortedCount = index,
                         .firstIndex = leftIndex, .secondIndex = holeIndex,
                         .key = key, .holeIndex = leftIndex});
        holeIndex = leftIndex;
    }

    numbers[holeIndex] = key;
    recorder.record({.operation = Operation::Insert, .sortedCount = index + 1,
                     .firstIndex = holeIndex});
}

} // namespace

vector<Step> SortingAlgorithms::selectionSort(vector<int> numbers)
{
    return selectionSort(move(numbers), true).steps;
}

vector<Step> SortingAlgorithms::insertionSort(vector<int> numbers)
{
    return insertionSort(move(numbers), true).steps;
}

SortRun SortingAlgorithms::selectionSort(vector<int> numbers, bool keepSteps)
{
    StepRecorder recorder{numbers, keepSteps, {}};
    recorder.record({.operation = Operation::Start});

    for (size_t position = 0; position + 1 < numbers.size(); ++position) {
        const size_t minimumIndex = findMinimum(numbers, position, recorder);
        if (minimumIndex != position) {
            swap(numbers[position], numbers[minimumIndex]);
            recorder.record({.operation = Operation::Swap, .sortedCount = position,
                             .firstIndex = position, .secondIndex = minimumIndex});
        }
        recorder.record({.operation = Operation::PassComplete, .sortedCount = position + 1,
                         .firstIndex = position});
    }

    recorder.record({.operation = Operation::Finish, .sortedCount = numbers.size()});
    return move(recorder.result);
}

SortRun SortingAlgorithms::insertionSort(vector<int> numbers, bool keepSteps)
{
    StepRecorder recorder{numbers, keepSteps, {}};
    const size_t initialSortedCount = numbers.empty() ? 0 : 1;
    recorder.record({.operation = Operation::Start, .sortedCount = initialSortedCount});

    for (size_t index = 1; index < numbers.size(); ++index) {
        insertKey(numbers, index, recorder);
    }

    recorder.record({.operation = Operation::Finish, .sortedCount = numbers.size()});
    return move(recorder.result);
}

OperationCounts SortingAlgorithms::countOperations(const vector<Step>& steps)
{
    OperationCounts counts;
    for (const Step& step : steps) {
        countOperation(counts, step.operation);
    }
    return counts;
}

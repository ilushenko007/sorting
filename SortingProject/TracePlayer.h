#pragma once

#include "SortingAlgorithms.h"

class TracePlayer {
public:
    void load(std::vector<Step> steps);
    void seek(std::size_t index);
    const Step* current() const;
    std::size_t index() const;
    std::size_t size() const;

private:
    std::vector<Step> steps_;
    std::size_t index_ = 0;
};

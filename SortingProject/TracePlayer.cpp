#include "TracePlayer.h"

#include <algorithm>
#include <utility>

using namespace std;

void TracePlayer::load(vector<Step> steps)
{
    steps_ = move(steps);
    index_ = 0;
}

void TracePlayer::seek(size_t index)
{
    if (!steps_.empty()) {
        index_ = min(index, steps_.size() - 1);
    }
}

const Step* TracePlayer::current() const
{
    return steps_.empty() ? nullptr : &steps_[index_];
}

size_t TracePlayer::index() const
{
    return index_;
}

size_t TracePlayer::size() const
{
    return steps_.size();
}

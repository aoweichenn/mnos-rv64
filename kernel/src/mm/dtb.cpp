#include <mm/dtb.hpp>

namespace mm::dtb {
bool MemoryMap::add(paddr_t start, paddr_t end) {
    if (start >= end) {
        return false;
    }

    if (this->count && this->ranges[this->count - 1].end < start) {
        if (this->count == MNOS_MM_DTB_RANGE_LIMIT) {
            return false;
        }
        this->ranges[this->count++] = {start, end};
        return true;
    }

    usize first = 0;
    while (first < this->count && this->ranges[first].end < start) {
        ++first;
    }

    auto last = first;
    while (last < this->count && this->ranges[last].start <= end) {
        const auto range = this->ranges[last++];

        if (range.start < start) {
            start = range.start;
        }

        if (range.end > end) {
            end = range.end;
        }
    }

    if (first == last) {
        if (this->count == MNOS_MM_DTB_RANGE_LIMIT) {
            return false;
        }

        for (auto i = this->count; i > first; --i) {
            this->ranges[i] = this->ranges[i - 1];
        }

        ++this->count;
    } else {
        for (auto i = last; i < this->count; ++i) {
            this->ranges[first + 1 + i - last] = this->ranges[i];
        }

        this->count -= last - first - 1;
    }

    this->ranges[first] = {start, end};
    return true;
}

bool MemoryMap::exclude(paddr_t start, paddr_t end) {
    if (start >= end) {
        return false;
    }

    MemoryMap kept{};

    for (usize i = 0; i < this->count; ++i) {
        const auto range = this->ranges[i];

        if (range.start < start && !kept.add(range.start, range.end < start ? range.end : start)) {
            return false;
        }

        if (range.end > end && !kept.add(range.start > end ? range.start : end, range.end)) {
            return false;
        }
    }

    *this = kept;
    return true;
}
}  // namespace mm::dtb
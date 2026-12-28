#include <mm/dtb.hpp>

namespace mm::dtb {
namespace {
bool insert_range(MemoryMap& map, usize index, Range range) {
    if (map.count == MemoryMap::MNOS_MM_DTB_RANGE_LIMIT) {
        return false;
    }

    for (auto i = map.count; i > index; --i) {
        map.ranges[i] = map.ranges[i - 1];
    }
    map.ranges[index] = range;
    ++map.count;
    return true;
}

usize merge_overlaps(const MemoryMap& map, usize first, Range& merged) {
    auto last = first;
    while (last < map.count && map.ranges[last].start <= merged.end) {
        const auto range = map.ranges[last];
        if (range.start < merged.start) {
            merged.start = range.start;
        }
        if (range.end > merged.end) {
            merged.end = range.end;
        }
        ++last;
    }
    return last;
}

bool keep_outside(MemoryMap& kept, Range range, Range removed) {
    if (range.start < removed.start) {
        const auto left_end = range.end < removed.start ? range.end : removed.start;
        if (!kept.add(range.start, left_end)) {
            return false;
        }
    }
    if (range.end > removed.end) {
        const auto right_start = range.start > removed.end ? range.start : removed.end;
        if (!kept.add(right_start, range.end)) {
            return false;
        }
    }
    return true;
}
}  // namespace
}  // namespace mm::dtb

namespace mm::dtb {
bool MemoryMap::add(paddr_t start, paddr_t end) {
    if (start >= end) {
        return false;
    }

    Range merged{start, end};
    if (this->count && this->ranges[this->count - 1].end < start) {
        return insert_range(*this, this->count, merged);
    }

    usize first = 0;
    while (first < this->count && this->ranges[first].end < start) {
        ++first;
    }
    const auto last = merge_overlaps(*this, first, merged);
    if (first == last) {
        return insert_range(*this, first, merged);
    }

    this->ranges[first] = merged;
    const auto removed_count = last - first - 1;
    for (auto i = last; i < this->count; ++i) {
        this->ranges[i - removed_count] = this->ranges[i];
    }
    this->count -= removed_count;
    return true;
}

bool MemoryMap::exclude(paddr_t start, paddr_t end) {
    if (start >= end) {
        return false;
    }

    MemoryMap kept{};
    for (usize i = 0; i < this->count; ++i) {
        if (!keep_outside(kept, this->ranges[i], {start, end})) {
            return false;
        }
    }
    *this = kept;
    return true;
}
}  // namespace mm::dtb
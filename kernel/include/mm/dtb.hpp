#pragma once

#include <lib/types.hpp>

namespace mm::dtb {
struct Range {
    paddr_t start;
    paddr_t end;
};

struct MemoryMap {
public:
    static constexpr usize MNOS_MM_DTB_RANGE_LIMIT = 32;
    Range ranges[MNOS_MM_DTB_RANGE_LIMIT]{};
    usize count = 0;

public:
    bool add(paddr_t start, paddr_t end);
    bool exclude(paddr_t start, paddr_t end);
};

struct SystemInfo {
    paddr_t ram_base = 0;
    paddr_t ram_end = 0;
    u64 ram_size = 0;
    u32 cpu_count = 0;
    bool valid = false;
    MemoryMap usable{};
};

SystemInfo parse(paddr_t dtb_pa);
}  // namespace mm::dtb
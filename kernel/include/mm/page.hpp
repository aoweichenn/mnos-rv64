#pragma once

#include <lib/types.hpp>

namespace mm {
constexpr usize MNOS_MM_PAGE_OFFSET_BITS = 12;
constexpr usize MNOS_MM_PAGE_SIZE_BYTES = 1ULL << MNOS_MM_PAGE_OFFSET_BITS;  // 4 KiB
}  // namespace mm

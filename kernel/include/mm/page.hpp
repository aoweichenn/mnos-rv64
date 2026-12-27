#pragma once

#define MNOS_MM_PAGE_SHIFT_BITS 12

#ifndef __ASSEMBLER__
#include <lib/types.hpp>

namespace mm {
constexpr usize MNOS_MM_PAGE_OFFSET_BITS = MNOS_MM_PAGE_SHIFT_BITS;
constexpr usize MNOS_MM_PAGE_SIZE_BYTES = 1ULL << MNOS_MM_PAGE_OFFSET_BITS;  // 4 KiB
}  // namespace mm
#endif

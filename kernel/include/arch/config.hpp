#pragma once

// Boot assembly and C++ must reserve space for the same number of harts.
#define MNOS_ARCH_SMP_HART_LIMIT 8

#ifndef __ASSEMBLER__
#include <lib/types.hpp>

namespace arch {
constexpr usize MNOS_ARCH_SMP_CPU_LIMIT = MNOS_ARCH_SMP_HART_LIMIT;
constexpr usize MNOS_ARCH_CACHE_LINE_BYTES = 64;
}  // namespace arch
#endif

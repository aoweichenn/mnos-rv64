#pragma once

#include <arch/config.hpp>
#include <lib/types.hpp>

namespace arch {
struct alignas(arch::MNOS_ARCH_CACHE_LINE_BYTES) PerCpu {
    u64 hartid = 0;
    u64 cpu_index = 0;
    u64 boot_stack_top = 0;
    u64 irq_depth = 0;
    void* current_task = nullptr;
};

static_assert(alignof(PerCpu) == arch::MNOS_ARCH_CACHE_LINE_BYTES, "perCpu must be cache-line aligned");

// Bind tp on this hart once at boot. Requires a unique cpu_index < MNOS_ARCH_SMP_CPU_LIMIT.
// References borrow static storage. Both operations are O(1) and allocate nothing.
PerCpu& init_percpu(u64 hartid, u64 cpu_index, u64 boot_stack_top);
// Only valid after binding. Do not retain the reference across CPU migration.
PerCpu& current_cpu();
}  // namespace arch

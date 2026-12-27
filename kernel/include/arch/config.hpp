#pragma once

// 汇编、C++ 回溯和链接脚本必须使用同一份启动栈及寄存器布局。
#define MNOS_ARCH_SMP_HART_LIMIT 8
#define MNOS_ARCH_BOOT_STACK_BYTES 16384
#define MNOS_ARCH_ABI_STACK_ALIGNMENT 16
#define MNOS_ARCH_RV64_REGISTER_BYTES (__riscv_xlen / __CHAR_BIT__)

#ifndef __ASSEMBLER__
#include <lib/types.hpp>

namespace arch {
constexpr usize MNOS_ARCH_SMP_CPU_LIMIT = MNOS_ARCH_SMP_HART_LIMIT;
constexpr usize MNOS_ARCH_CACHE_LINE_BYTES = 64;
static_assert(MNOS_ARCH_RV64_REGISTER_BYTES == sizeof(u64));
static_assert(MNOS_ARCH_BOOT_STACK_BYTES % MNOS_ARCH_ABI_STACK_ALIGNMENT == 0);
}  // namespace arch
#endif

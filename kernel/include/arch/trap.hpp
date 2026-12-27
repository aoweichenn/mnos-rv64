#pragma once

#include <arch/config.hpp>

// trap_entry.S 和 TrapFrame 共用字节偏移。每个通用寄存器和 CSR 都占一个 XLEN 槽位。
#define MNOS_ARCH_TRAP_ENTRY_ALIGNMENT 4
#define MNOS_ARCH_TRAP_GPR_COUNT 32
#define MNOS_ARCH_TRAP_SP_INDEX 2
#define MNOS_ARCH_TRAP_SP_OFFSET (MNOS_ARCH_TRAP_SP_INDEX * MNOS_ARCH_RV64_REGISTER_BYTES)
#define MNOS_ARCH_TRAP_SSTATUS_OFFSET (MNOS_ARCH_TRAP_GPR_COUNT * MNOS_ARCH_RV64_REGISTER_BYTES)
#define MNOS_ARCH_TRAP_SEPC_OFFSET (MNOS_ARCH_TRAP_SSTATUS_OFFSET + MNOS_ARCH_RV64_REGISTER_BYTES)
#define MNOS_ARCH_TRAP_STVAL_OFFSET (MNOS_ARCH_TRAP_SEPC_OFFSET + MNOS_ARCH_RV64_REGISTER_BYTES)
#define MNOS_ARCH_TRAP_SCAUSE_OFFSET (MNOS_ARCH_TRAP_STVAL_OFFSET + MNOS_ARCH_RV64_REGISTER_BYTES)
#define MNOS_ARCH_TRAP_FRAME_BYTES (MNOS_ARCH_TRAP_SCAUSE_OFFSET + MNOS_ARCH_RV64_REGISTER_BYTES)

#ifndef __ASSEMBLER__
#include <lib/types.hpp>

namespace arch::trap {
struct TrapFrame {
    u64 regs[MNOS_ARCH_TRAP_GPR_COUNT];
    u64 sstatus;
    u64 sepc;
    u64 stval;
    u64 scause;
};

// 检查结构体大小和字段偏移
static_assert(sizeof(TrapFrame) == MNOS_ARCH_TRAP_FRAME_BYTES);
static_assert(sizeof(TrapFrame) % MNOS_ARCH_ABI_STACK_ALIGNMENT == 0);
static_assert(offsetof(TrapFrame, regs[MNOS_ARCH_TRAP_SP_INDEX]) == MNOS_ARCH_TRAP_SP_OFFSET);
static_assert(offsetof(TrapFrame, sstatus) == MNOS_ARCH_TRAP_SSTATUS_OFFSET);
static_assert(offsetof(TrapFrame, sepc) == MNOS_ARCH_TRAP_SEPC_OFFSET);
static_assert(offsetof(TrapFrame, stval) == MNOS_ARCH_TRAP_STVAL_OFFSET);
static_assert(offsetof(TrapFrame, scause) == MNOS_ARCH_TRAP_SCAUSE_OFFSET);

// 在当前 hart 上安装 S 模式陷入入口
void init();

// 根据 scause 返回可读的异常或中断名称
const char* cause_name(u64 scause);

// 获取已经处理的断点异常次数
u64 breakpoint_count();
}  // namespace arch::trap

extern "C" void trap_dispatch(arch::trap::TrapFrame* tf);
#endif

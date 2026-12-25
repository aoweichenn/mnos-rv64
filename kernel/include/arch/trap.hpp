#pragma once

#include <lib/types.hpp>

namespace arch::trap {
struct TrapFrame {
    u64 regs[32];
    u64 sstatus;
    u64 sepc;
    u64 stval;
    u64 scause;
};

// 检查结构体大小和字段偏移
static_assert(sizeof(TrapFrame) == 36 * 8, "TrapFrame must be 288 bytes (16-byte aligend)");
static_assert(offsetof(TrapFrame, sstatus) == 32 * 8);
static_assert(offsetof(TrapFrame, sepc) == 33 * 8);
static_assert(offsetof(TrapFrame, stval) == 34 * 8);
static_assert(offsetof(TrapFrame, scause) == 35 * 8);

// 在当前 hart 上安装 S 模式陷入入口
void init();

// 根据 scause 返回可读的异常或中断名称
const char* cause_name(u64 scause);

// 获取已经处理的断点异常次数
u64 breakpoint_count();
}  // namespace arch::trap

extern "C" void trap_dispatch(arch::trap::TrapFrame* tf);
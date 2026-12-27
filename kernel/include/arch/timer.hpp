#pragma once

#include <lib/types.hpp>

namespace arch::timer {
constexpr u64 MNOS_ARCH_TIMER_TIMEBASE_HZ = 10'000'000ULL;
constexpr u64 MNOS_ARCH_TIMER_TICK_HZ = 100ULL;
constexpr u64 MNOS_ARCH_TIMER_INTERVAL_CYCLES = MNOS_ARCH_TIMER_TIMEBASE_HZ / MNOS_ARCH_TIMER_TICK_HZ;
}  // namespace arch::timer

namespace arch::timer {
// 初始化当前 hart 的周期性定时器
void init();

// 处理定时器中断
void on_tick();

// 获取系统启动以来处理的时钟节拍数
u64 ticks();
}  // namespace arch::timer
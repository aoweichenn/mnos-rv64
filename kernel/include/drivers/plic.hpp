#pragma once

#include <lib/types.hpp>

namespace drivers::plic {
constexpr paddr_t MNOS_DRIVERS_PLIC_MMIO_BASE = 0x0c00'0000ULL;
constexpr u32 MNOS_DRIVERS_PLIC_UART0_IRQ = 10;
constexpr u32 MNOS_DRIVERS_PLIC_NO_IRQ = 0;

void init_global();
void init_hart(u64 hartid);
void enable_irq(u64 hartid, u32 irq);
// 没有可领取的中断时返回 MNOS_DRIVERS_PLIC_NO_IRQ。
u32 claim(u64 hartid);
void complete(u64 hartid, u32 irq);
}  // namespace drivers::plic

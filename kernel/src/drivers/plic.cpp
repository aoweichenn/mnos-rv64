#include <drivers/plic.hpp>

namespace drivers::plic {
namespace {
inline volatile u32& reg32(u64 offset) {
    return *reinterpret_cast<volatile u32*>(MNOS_DRIVERS_PLIC_MMIO_BASE + offset);
}

constexpr u64 s_context(u64 hartid) {
    return 2 * hartid + 1;
}
}  // namespace

void init_global() {
    // 写入 QEMU virt 上 UART0 的 PLIC 优先级寄存器，MMIO 地址由硬件布局决定。
    // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
    reg32(MNOS_DRIVERS_PLIC_UART0_IRQ * 4ULL) = 1;
}

void init_hart(u64 hartid) {
    reg32(0x200'000ULL + s_context(hartid) * 0x1'000ULL) = 0;
}

void enable_irq(u64 hartid, u32 irq) {
    u64 enable_base = 0x2'000ULL + s_context(hartid) * 0x80ULL;
    u64 word_off = (irq / 32) * 4ULL;
    u32 bit = 1U << (irq % 32);

    reg32(enable_base + word_off) |= bit;
}

u32 claim(u64 hartid) {
    return reg32(0x200'004ULL + s_context(hartid) * 0x1000ULL);
}

void complete(u64 hartid, u32 irq) {
    reg32(0x200'004ULL + s_context(hartid) * 0x1'000ULL) = irq;
}
}  // namespace drivers::plic

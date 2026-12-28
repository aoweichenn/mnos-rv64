#include <arch/address.hpp>
#include <drivers/plic.hpp>

namespace drivers::plic {
namespace {
// QEMU virt 为每个 hart 依次分配 M、S 两个上下文。所有寄存器偏移和步长都按字节计。
constexpr u64 MNOS_DRIVERS_PLIC_CONTEXTS_PER_HART = 2;
constexpr u64 MNOS_DRIVERS_PLIC_SUPERVISOR_INDEX = 1;
constexpr u64 MNOS_DRIVERS_PLIC_ENABLE_OFFSET = 0x2000;
constexpr u64 MNOS_DRIVERS_PLIC_ENABLE_STRIDE_BYTES = 0x80;
constexpr u64 MNOS_DRIVERS_PLIC_CONTEXT_OFFSET = 0x20'0000;
constexpr u64 MNOS_DRIVERS_PLIC_CONTEXT_STRIDE_BYTES = 0x1000;
constexpr u64 MNOS_DRIVERS_PLIC_THRESHOLD_OFFSET = 0;
constexpr u64 MNOS_DRIVERS_PLIC_CLAIM_COMPLETE_OFFSET = sizeof(u32);
constexpr u32 MNOS_DRIVERS_PLIC_ENABLE_WORD_BITS = sizeof(u32) * __CHAR_BIT__;
constexpr u32 MNOS_DRIVERS_PLIC_UART0_PRIORITY = 1;
constexpr u32 MNOS_DRIVERS_PLIC_DEFAULT_THRESHOLD = 0;

inline volatile u32& reg32(u64 offset) {
    return *arch::direct_ptr<volatile u32>(MNOS_DRIVERS_PLIC_MMIO_BASE + offset);
}

constexpr u64 s_context(u64 hartid) {
    return MNOS_DRIVERS_PLIC_CONTEXTS_PER_HART * hartid + MNOS_DRIVERS_PLIC_SUPERVISOR_INDEX;
}

constexpr u64 context_base(u64 hartid) {
    return MNOS_DRIVERS_PLIC_CONTEXT_OFFSET + s_context(hartid) * MNOS_DRIVERS_PLIC_CONTEXT_STRIDE_BYTES;
}
}  // namespace

void init_global() {
    // 写入 QEMU virt 上 UART0 的 PLIC 优先级寄存器，MMIO 地址由硬件布局决定。
    // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
    reg32(MNOS_DRIVERS_PLIC_UART0_IRQ * sizeof(u32)) = MNOS_DRIVERS_PLIC_UART0_PRIORITY;
}

void init_hart(u64 hartid) {
    reg32(context_base(hartid) + MNOS_DRIVERS_PLIC_THRESHOLD_OFFSET) = MNOS_DRIVERS_PLIC_DEFAULT_THRESHOLD;
}

void enable_irq(u64 hartid, u32 irq) {
    const auto enable_base =
        MNOS_DRIVERS_PLIC_ENABLE_OFFSET + s_context(hartid) * MNOS_DRIVERS_PLIC_ENABLE_STRIDE_BYTES;
    const auto word_off = (irq / MNOS_DRIVERS_PLIC_ENABLE_WORD_BITS) * sizeof(u32);
    const auto bit = 1U << (irq % MNOS_DRIVERS_PLIC_ENABLE_WORD_BITS);

    reg32(enable_base + word_off) |= bit;
}

u32 claim(u64 hartid) {
    return reg32(context_base(hartid) + MNOS_DRIVERS_PLIC_CLAIM_COMPLETE_OFFSET);
}

void complete(u64 hartid, u32 irq) {
    reg32(context_base(hartid) + MNOS_DRIVERS_PLIC_CLAIM_COMPLETE_OFFSET) = irq;
}
}  // namespace drivers::plic

#include <arch/address.hpp>
#include <drivers/uart.hpp>

namespace drivers::uart {
namespace {
// QEMU virt NS16550A UART0 MMIO physical base address.
constexpr paddr_t MNOS_DRIVERS_UART_MMIO_BASE = 0x10000000ULL;

// 寄存器偏移量
constexpr usize MNOS_DRIVERS_UART_RBR_OFFSET = 0x00;
constexpr usize MNOS_DRIVERS_UART_THR_OFFSET = 0x00;
constexpr usize MNOS_DRIVERS_UART_IER_OFFSET = 0x01;
constexpr usize MNOS_DRIVERS_UART_FCR_OFFSET = 0x02;
constexpr usize MNOS_DRIVERS_UART_LCR_OFFSET = 0x03;
constexpr usize MNOS_DRIVERS_UART_LSR_OFFSET = 0x05;

// DLAB 置位后，原来的 THR 和 IER 地址分别访问分频器低字节和高字节。
constexpr usize MNOS_DRIVERS_UART_DLL_OFFSET = MNOS_DRIVERS_UART_THR_OFFSET;
constexpr usize MNOS_DRIVERS_UART_DLM_OFFSET = MNOS_DRIVERS_UART_IER_OFFSET;
constexpr u16 MNOS_DRIVERS_UART_BAUD_DIVISOR = 3;
constexpr u8 MNOS_DRIVERS_UART_IER_DISABLED_MASK = 0;

// 标志位
constexpr u8 MNOS_DRIVERS_UART_LCR_8BIT_MASK = 0x03;
constexpr u8 MNOS_DRIVERS_UART_LCR_LATCH_MASK = 0x80;
constexpr u8 MNOS_DRIVERS_UART_FCR_ENABLE_MASK = 0x01;
constexpr u8 MNOS_DRIVERS_UART_FCR_CLEAR_MASK = 0x06;
constexpr u8 MNOS_DRIVERS_UART_LSR_RX_MASK = 0x01;
constexpr u8 MNOS_DRIVERS_UART_LSR_TX_MASK = 0x20;

inline volatile u8& reg(usize offset) {
    return *arch::direct_ptr<volatile u8>(MNOS_DRIVERS_UART_MMIO_BASE + offset);
}
}  // namespace

void init() {
    // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
    reg(MNOS_DRIVERS_UART_IER_OFFSET) = MNOS_DRIVERS_UART_IER_DISABLED_MASK;

    reg(MNOS_DRIVERS_UART_LCR_OFFSET) = MNOS_DRIVERS_UART_LCR_LATCH_MASK;
    reg(MNOS_DRIVERS_UART_DLL_OFFSET) = static_cast<u8>(MNOS_DRIVERS_UART_BAUD_DIVISOR);
    reg(MNOS_DRIVERS_UART_DLM_OFFSET) = static_cast<u8>(MNOS_DRIVERS_UART_BAUD_DIVISOR >> __CHAR_BIT__);

    reg(MNOS_DRIVERS_UART_LCR_OFFSET) = MNOS_DRIVERS_UART_LCR_8BIT_MASK;

    reg(MNOS_DRIVERS_UART_FCR_OFFSET) = MNOS_DRIVERS_UART_FCR_ENABLE_MASK | MNOS_DRIVERS_UART_FCR_CLEAR_MASK;
}

void putc(char c) {
    if (c == '\n') {
        // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
        while ((reg(MNOS_DRIVERS_UART_LSR_OFFSET) & MNOS_DRIVERS_UART_LSR_TX_MASK) == 0) {
        }
        reg(MNOS_DRIVERS_UART_THR_OFFSET) = '\r';
    }

    // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
    while ((reg(MNOS_DRIVERS_UART_LSR_OFFSET) & MNOS_DRIVERS_UART_LSR_TX_MASK) == 0) {
    }

    reg(MNOS_DRIVERS_UART_THR_OFFSET) = static_cast<u8>(c);
}

void puts(const char* s) {
    while (*s != '\0') {
        putc(*(s++));
    }
}

i32 getc() {
    // NOLINTNEXTLINE(clang-analyzer-core.FixedAddressDereference) -- MMIO
    if ((reg(MNOS_DRIVERS_UART_LSR_OFFSET) & MNOS_DRIVERS_UART_LSR_RX_MASK) == 0) {
        return MNOS_DRIVERS_UART_NO_DATA;
    }

    return static_cast<i32>(reg(MNOS_DRIVERS_UART_RBR_OFFSET));
}

}  // namespace drivers::uart

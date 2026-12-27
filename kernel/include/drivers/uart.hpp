#pragma once

#include <lib/types.hpp>

namespace drivers::uart {

constexpr i32 MNOS_DRIVERS_UART_NO_DATA = -1;

void init();

void putc(char c);

void puts(const char* s);

// 非阻塞读取一个字节。接收缓冲区为空时返回 MNOS_DRIVERS_UART_NO_DATA。
i32 getc();
}  // namespace drivers::uart

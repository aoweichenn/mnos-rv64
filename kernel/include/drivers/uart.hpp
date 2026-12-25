#pragma once

#include <lib/types.hpp>

namespace drivers::uart {

void init();

void putc(char c);

void puts(const char* s);

i32 getc();
}  // namespace drivers::uart

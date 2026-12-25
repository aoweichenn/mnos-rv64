#pragma once

namespace lib {
void kprintf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
}  // namespace lib

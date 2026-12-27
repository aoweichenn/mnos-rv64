#pragma once

#include <lib/types.hpp>

#define KASSERT(cond, msg)                                                               \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            ::lib::panic(__FILE__, __LINE__, "Assertion failed: %s (%s)", #cond, (msg)); \
        }                                                                                \
    } while (0)

#define KPANIC(fmt, ...) ::lib::panic(__FILE__, __LINE__, fmt __VA_OPT__(, ) __VA_ARGS__)

namespace lib {
constexpr usize MNOS_LIB_BACKTRACE_DEFAULT_FRAMES = 16;
void dump_stack(usize max_frames = MNOS_LIB_BACKTRACE_DEFAULT_FRAMES);

[[noreturn]] void panic(const char* file, i32 line, const char* fmt, ...) __attribute__((format(printf, 3, 4)));
}  // namespace lib

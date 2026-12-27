#include <stdarg.h>

#include <arch/config.hpp>
#include <arch/csr.hpp>
#include <arch/percpu.hpp>
#include <arch/sbi.hpp>
#include <lib/kprintf.hpp>
#include <lib/panic.hpp>
#include <lib/string.hpp>

namespace lib {
namespace {
// RV64 帧记录紧靠 fp 下方，低地址保存调用者的 fp，高地址保存返回地址。
struct FrameRecord {
    u64 prev_fp;
    u64 ra;
};
}  // namespace

void dump_stack(usize max_frames) {
    lib::kprintf("[backtrace] Call trace (most recent call first):\n");

    const u64 stack_high = arch::current_cpu().boot_stack_top;
    const auto stack_low = stack_high - MNOS_ARCH_BOOT_STACK_BYTES;
    u64 fp = arch::read_fp();

    for (usize depth = 0; depth < max_frames; ++depth) {
        // 检查帧指针的对齐情况和栈边界
        if (fp == 0 || fp % alignof(FrameRecord) != 0) {
            break;
        }
        if (fp < stack_low + sizeof(FrameRecord) || fp > stack_high) {
            break;
        }

        // 汇编保存的是原始字节，复制到本地记录后再读字段。
        FrameRecord frame;
        const auto* record = reinterpret_cast<const void*>(fp - sizeof(FrameRecord));
        memcpy(&frame, record, sizeof(frame));

        lib::kprintf("  #%lu: ra=0x%016lx fp=0x%016lx\n", static_cast<u64>(depth), frame.ra, fp);

        // 栈向低地址增长，因此调用者的帧指针应当严格增大
        if (frame.prev_fp == 0 || frame.prev_fp <= fp) {
            break;
        }
        fp = frame.prev_fp;
    }
}

[[noreturn]] void panic(const char* file, i32 line, const char* fmt, ...) {
    arch::disable_irq();

    lib::kprintf("\n============================================================\n");
    lib::kprintf("[KERNEL PANIC] %s:%d: ", file, line);

    va_list args;
    va_start(args, fmt);

    for (const char* p = fmt; *p != '\0'; ++p) {
        if (*p != '%') {
            lib::kprintf("%c", *p);
            continue;
        }

        ++p;

        if (*p == '\0') {
            break;
        }

        bool is_long = false;

        while (*p == '0' || (*p >= '1' && *p <= '9')) {
            ++p;
        }

        while (*p == 'l') {
            is_long = true;
            ++p;
        }

        switch (*p) {
            case 's': {
                lib::kprintf("%s", va_arg(args, const char*));
                break;
            }
            case 'd': {
                lib::kprintf("%ld", is_long ? va_arg(args, i64) : static_cast<i64>(va_arg(args, i32)));
                break;
            }
            case 'u': {
                lib::kprintf("%lu", is_long ? va_arg(args, u64) : static_cast<u64>(va_arg(args, u32)));
                break;
            }
            case 'x': {
                lib::kprintf("0x%lx", is_long ? va_arg(args, u64) : static_cast<u64>(va_arg(args, u32)));
                break;
            }
            case 'p': {
                lib::kprintf("%p", va_arg(args, void*));
                break;
            }
            default: {
                lib::kprintf("%%%c", *p);
                break;
            }
        }
    }

    va_end(args);

    lib::kprintf("\n============================================================\n");

    dump_stack();

    sbi::shutdown(true);
}
}  // namespace lib

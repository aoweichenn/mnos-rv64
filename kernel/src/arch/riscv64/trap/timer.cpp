#include <arch/csr.hpp>
#include <arch/sbi.hpp>
#include <arch/timer.hpp>
#include <lib/kprintf.hpp>

namespace arch::timer {
namespace {
volatile u64 g_ticks = 0;
}  // namespace

u64 ticks() {
    return g_ticks;
}

void init() {
    g_ticks = 0;

    // 设置第一次定时器中断的绝对到期时间
    sbi::set_timer(arch::read_time() + MNOS_ARCH_TIMER_INTERVAL_CYCLES);

    // 开启 S 模式定时器中断
    arch::write_sie(arch::read_sie() | arch::MNOS_ARCH_SIE_STIE_MASK);
}

void on_tick() {
    u64 now = g_ticks + 1;
    g_ticks = now;

    // 设置下一次定时器中断
    sbi::set_timer(arch::read_time() + MNOS_ARCH_TIMER_INTERVAL_CYCLES);

    if (now <= 5) {
        lib::kprintf("[timer] tick #%lu (time=%lu)\n", now, arch::read_time());
    }
}

}  // namespace arch::timer
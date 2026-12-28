#include <arch/address.hpp>
#include <arch/config.hpp>
#include <arch/csr.hpp>
#include <arch/percpu.hpp>
#include <arch/sbi.hpp>
#include <arch/timer.hpp>
#include <arch/trap.hpp>
#include <drivers/plic.hpp>
#include <drivers/uart.hpp>
#include <lib/endian.hpp>
#include <lib/kprintf.hpp>
#include <lib/panic.hpp>
#include <lib/types.hpp>
#include <mm/page.hpp>

extern "C" {
extern char __kernel_start[];
extern char __text_start[];
extern char __text_end[];
extern char __rodata_start[];
extern char __rodata_end[];
extern char __data_start[];
extern char __data_end[];
extern char __bss_start[];
extern char __bss_end[];
extern char __boot_stack_bottom[];
extern char __boot_stack_top[];
extern char __kernel_end[];

using InitFn = void (*)();
extern InitFn __init_array_start[];
extern InitFn __init_array_end[];
}

namespace {
constexpr u32 MNOS_INIT_DTB_HEADER_MAGIC = 0xd00dfeedU;
constexpr u64 MNOS_INIT_MEMORY_KIB_BYTES = 1024;
constexpr u64 MNOS_INIT_BOOT_CPU_INDEX = 0;
constexpr u64 MNOS_INIT_BREAKPOINT_EXPECTED_COUNT = 1;
constexpr u64 MNOS_INIT_TIMER_MIN_TICKS = 5;
constexpr u64 MNOS_INIT_TIMER_TIMEOUT_MS = 200;
constexpr u64 MNOS_INIT_TIMER_MS_PER_SECOND = 1000;
constexpr u64 MNOS_INIT_TIMER_TIMEOUT_CYCLES =
    arch::timer::MNOS_ARCH_TIMER_TIMEBASE_HZ * MNOS_INIT_TIMER_TIMEOUT_MS / MNOS_INIT_TIMER_MS_PER_SECOND;
static_assert(MNOS_INIT_TIMER_TIMEOUT_CYCLES >
              MNOS_INIT_TIMER_MIN_TICKS * arch::timer::MNOS_ARCH_TIMER_INTERVAL_CYCLES);

struct FdtHeader {
    u32 magic;
    u32 totalsize;
    u32 off_dt_struct;
    u32 off_dt_strings;
    u32 off_mem_rsvmap;
    u32 version;
    u32 last_comp_version;
    u32 boot_cpuid_phys;
    u32 size_dt_strings;
    u32 size_dt_struct;
};

// 检查启动时是否执行了全局对象的构造函数
struct GlobalCtorProbe {
    static constexpr u64 MNOS_INIT_TEST_EXPECTED_MAGIC = 0xC0FFEE20ULL;
    u64 magic;
    u64 boot_time_tick;

    __attribute__((noinline)) GlobalCtorProbe()
            : magic(MNOS_INIT_TEST_EXPECTED_MAGIC), boot_time_tick(arch::read_time()) {}
};

GlobalCtorProbe g_ctor_probe;

void run_global_constructors() {
    for (InitFn* fn = __init_array_start; fn < __init_array_end; ++fn) {
        if (*fn != nullptr) {
            (*fn)();
        }
    }
}

void print_memory_layout() {
    lib::kprintf("\n[minios] Kernel ELF memory layout (%luKiB page-aligned):\n",
                 mm::MNOS_MM_PAGE_SIZE_BYTES / MNOS_INIT_MEMORY_KIB_BYTES);
    lib::kprintf("  .text   : %p .. %p (%lu bytes)\n", __text_start, __text_end,
                 static_cast<u64>(__text_end - __text_start));
    lib::kprintf("  .rodata : %p .. %p (%lu bytes)\n", __rodata_start, __rodata_end,
                 static_cast<u64>(__rodata_end - __rodata_start));
    lib::kprintf("  .data   : %p .. %p (%lu bytes)\n", __data_start, __data_end,
                 static_cast<u64>(__data_end - __data_start));
    lib::kprintf("  .bss    : %p .. %p (%lu bytes)\n", __bss_start, __bss_end,
                 static_cast<u64>(__bss_end - __bss_start));
    lib::kprintf("  stacks  : %p .. %p (%lu bytes, %lu harts x %lu KiB)\n", __boot_stack_bottom, __boot_stack_top,
                 static_cast<u64>(__boot_stack_top - __boot_stack_bottom),
                 static_cast<u64>(arch::MNOS_ARCH_SMP_CPU_LIMIT),
                 MNOS_ARCH_BOOT_STACK_BYTES / MNOS_INIT_MEMORY_KIB_BYTES);
    lib::kprintf("  total   : %p .. %p (%lu KiB)\n", __kernel_start, __kernel_end,
                 static_cast<u64>(__kernel_end - __kernel_start) / MNOS_INIT_MEMORY_KIB_BYTES);
}

void print_sbi_info() {
    const auto spec = sbi::get_spec_version();
    const auto major = (spec >> sbi::MNOS_ARCH_SBI_SPEC_MAJOR_SHIFT) & sbi::MNOS_ARCH_SBI_SPEC_MAJOR_MASK;
    const auto minor = spec & sbi::MNOS_ARCH_SBI_SPEC_MINOR_MASK;
    const auto impl_id = sbi::get_impl_id();

    lib::kprintf("[minios] OpenSBI spec version: %lu.%lu (impl=%s)\n", major, minor, sbi::impl_name(impl_id));
    lib::kprintf("[minios] SBI extensions: TIME=%s IPI=%s RFNC=%s HSM=%s SRST=%s\n",
                 sbi::probe_extension(sbi::MNOS_ARCH_SBI_TIME_EID) ? "yes" : "no",
                 sbi::probe_extension(sbi::MNOS_ARCH_SBI_IPI_EID) ? "yes" : "no",
                 sbi::probe_extension(sbi::MNOS_ARCH_SBI_RFNC_EID) ? "yes" : "no",
                 sbi::probe_extension(sbi::MNOS_ARCH_SBI_HSM_EID) ? "yes" : "no",
                 sbi::probe_extension(sbi::MNOS_ARCH_SBI_SRST_EID) ? "yes" : "no");
}

void inspect_dtb(paddr_t dtb_pa) {
    if (dtb_pa == 0) {
        lib::kprintf("[minios] DTB pointer is null!\n");
        return;
    }

    const auto* hdr = arch::direct_ptr<const FdtHeader>(dtb_pa);
    const auto magic = lib::bswap32(hdr->magic);
    const auto totalsize = lib::bswap32(hdr->totalsize);
    const auto version = lib::bswap32(hdr->version);

    lib::kprintf("[minios] DTB physical addr: 0x%016lx\n", dtb_pa);
    if (magic == MNOS_INIT_DTB_HEADER_MAGIC) {
        lib::kprintf("[minios] DTB magic: 0x%08x (valid), size=%u bytes, version=%u\n", magic, totalsize, version);
    } else {
        lib::kprintf("[minios] DTB magic: 0x%08x (INVALID! expected 0x%08x)\n", magic, MNOS_INIT_DTB_HEADER_MAGIC);
    }
}

__attribute__((noinline)) void backtrace_probe_leaf() {
    lib::dump_stack();
}

__attribute__((noinline)) void backtrace_probe_mid() {
    backtrace_probe_leaf();

    asm volatile("" : : : "memory");  // 让 mid 在调用后保留返回点，便于观察栈回溯
}

void run_phase1_selftest(u64 hartid) {
    lib::kprintf("\n------------------------------------------------------------\n");
    lib::kprintf("[phase1] Running Phase 1 self-tests (Trap / Timer / Backtrace)\n");
    lib::kprintf("------------------------------------------------------------\n");

    // 1. 初始化 PLIC，安装 S 模式陷入入口
    drivers::plic::init_global();
    drivers::plic::init_hart(hartid);

    const auto old_stvec = arch::read_stvec();

    arch::trap::init();

    const auto new_stvec = arch::read_stvec();

    if (new_stvec == 0 || new_stvec == old_stvec) {
        lib::kprintf("[phase1] [TODO] stvec not installed yet (stvec=0x%016lx)\n", new_stvec);
        lib::kprintf("[phase1] Complete Task 1 (trap_entry.S) & Task 2 (trap.cpp) to enable trap tests.\n");
    } else {
        lib::kprintf("[phase1] stvec installed: 0x%016lx (PASS)\n", new_stvec);

        // 2. 用 ebreak 测试同步异常和返回地址修正
        asm volatile("ebreak");

        if (arch::trap::breakpoint_count() == MNOS_INIT_BREAKPOINT_EXPECTED_COUNT) {
            lib::kprintf("[phase1] Synchronous ebreak trap: PASS (count=%lu)\n", arch::trap::breakpoint_count());
        } else {
            lib::kprintf("[phase1] Synchronous ebreak trap: FAIL (count=%lu)\n", arch::trap::breakpoint_count());
        }

        // 3. 在超时前等待足够的定时器中断，关闭中断后再检查计数。
        arch::timer::init();

        arch::enable_irq();

        const auto deadline = arch::read_time() + MNOS_INIT_TIMER_TIMEOUT_CYCLES;

        while (arch::timer::ticks() < MNOS_INIT_TIMER_MIN_TICKS && arch::read_time() < deadline) {
            arch::cpu_relax();
        }

        arch::disable_irq();

        if (arch::timer::ticks() >= MNOS_INIT_TIMER_MIN_TICKS) {
            lib::kprintf("[phase1] Periodic timer IRQ: PASS (ticks=%lu)\n", arch::timer::ticks());
        } else {
            lib::kprintf("[phase1] Periodic timer IRQ: TODO/FAIL (ticks=%lu, expected >= %lu)\n", arch::timer::ticks(),
                         MNOS_INIT_TIMER_MIN_TICKS);
        }
    }

    // 4. 主动回溯当前调用栈
    backtrace_probe_mid();
}

}  // namespace

extern "C" [[noreturn]] void kmain(u64 hart_id, paddr_t dtb_pa, u64 boot_stack_top) {
    drivers::uart::init();

    run_global_constructors();

    arch::init_percpu(hart_id, MNOS_INIT_BOOT_CPU_INDEX, boot_stack_top);

    lib::kprintf("============================================================\n");
    lib::kprintf("[minios] booting on riscv64 (Freestanding C++20, Phase 1)\n");
    lib::kprintf("============================================================\n");

    if (g_ctor_probe.magic == GlobalCtorProbe::MNOS_INIT_TEST_EXPECTED_MAGIC) {
        lib::kprintf("[minios] C++ global constructors: OK (init_array=%lu, tick=%lu)\n",
                     static_cast<u64>(__init_array_end - __init_array_start), g_ctor_probe.boot_time_tick);
    } else {
        lib::kprintf("[minios] C++ global constructors: FAILED!\n");
    }

    const auto& cpu = arch::current_cpu();
    lib::kprintf("[minios] PerCpu bound via tp: hartid=%lu, cpu_index=%lu, stack_top=0x%016lx\n", cpu.hartid,
                 cpu.cpu_index, cpu.boot_stack_top);

    print_sbi_info();
    inspect_dtb(dtb_pa);
    print_memory_layout();
    run_phase1_selftest(hart_id);

    lib::kprintf("\n[minios] Self-checks complete. Shutting down via OpenSBI SRST...\n");
    sbi::shutdown();
}

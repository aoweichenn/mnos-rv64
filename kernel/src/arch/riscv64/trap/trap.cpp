#include <arch/csr.hpp>
#include <arch/percpu.hpp>
#include <arch/timer.hpp>
#include <arch/trap.hpp>
#include <drivers/plic.hpp>
#include <lib/kprintf.hpp>
#include <lib/panic.hpp>

extern "C" void kernel_trap_entry();

namespace arch::trap {
namespace {
constexpr u16 MNOS_ARCH_INSN_LENGTH_MASK = 0b11;
constexpr u16 MNOS_ARCH_INSN_STANDARD_PREFIX = 0b11;
u64 g_breakpoint_count = 0;

// 本课只跳过 c.ebreak 和 ebreak，两者的指令低位编码不同。
inline u64 riscv_insn_len(vaddr_t pc) {
    const auto half = *reinterpret_cast<const u16*>(pc);
    return (half & MNOS_ARCH_INSN_LENGTH_MASK) == MNOS_ARCH_INSN_STANDARD_PREFIX ? sizeof(u32) : sizeof(u16);
}
}  // namespace

const char* cause_name(u64 scause) {
    bool is_irq = (scause & MNOS_ARCH_SCAUSE_INTERRUPT_MASK) != 0;
    u64 code = scause & MNOS_ARCH_SCAUSE_CODE_MASK;

    if (is_irq) {
        switch (code) {
            case MNOS_ARCH_IRQ_SOFTWARE_CODE: {
                return "Supervisor Software Interrupt";
            }
            case MNOS_ARCH_IRQ_TIMER_CODE: {
                return "Supervisor Timer Interrupt";
            }
            case MNOS_ARCH_IRQ_EXTERNAL_CODE: {
                return "Supervisor External Interrupt";
            }
            default: {
                return "Unknown Interrupt";
            }
        }
    }

    switch (code) {
        case MNOS_ARCH_EXC_INST_MISALIGNED_CODE: {
            return "Instruction Address Misaligned";
        }
        case MNOS_ARCH_EXC_INST_ACCESS_CODE: {
            return "Instruction Access Fault";
        }
        case MNOS_ARCH_EXC_ILLEGAL_INST_CODE: {
            return "Illegal Instruction";
        }
        case MNOS_ARCH_EXC_BREAKPOINT_CODE: {
            return "Breakpoint (ebreak)";
        }
        case MNOS_ARCH_EXC_LOAD_MISALIGNED_CODE: {
            return "Load Address Misaligned";
        }
        case MNOS_ARCH_EXC_LOAD_ACCESS_CODE: {
            return "Load Access Fault";
        }
        case MNOS_ARCH_EXC_STORE_MISALIGNED_CODE: {
            return "Store Address Misaligned";
        }
        case MNOS_ARCH_EXC_STORE_ACCESS_CODE: {
            return "Store Access Fault";
        }
        case MNOS_ARCH_EXC_ECALL_USER_CODE: {
            return "Environment Call from U-Mode";
        }
        case MNOS_ARCH_EXC_ECALL_SUPERVISOR_CODE: {
            return "Environment Call from S-Mode";
        }
        case MNOS_ARCH_EXC_INST_PAGE_FAULT_CODE: {
            return "Instruction Page Fault";
        }
        case MNOS_ARCH_EXC_LOAD_PAGE_FAULT_CODE: {
            return "Load Page Fault";
        }
        case MNOS_ARCH_EXC_STORE_PAGE_FAULT_CODE: {
            return "Store Page Fault";
        }
        default: {
            return "Unknown Exception";
        }
    }
}

u64 breakpoint_count() {
    return g_breakpoint_count;
}

void init() {
    const auto entry_addr = reinterpret_cast<u64>(&kernel_trap_entry);

    KASSERT(entry_addr % MNOS_ARCH_TRAP_ENTRY_ALIGNMENT == 0, "misaligned kernel_trap_entry");

    arch::write_stvec(entry_addr);
}
}  // namespace arch::trap

extern "C" void trap_dispatch(arch::trap::TrapFrame* tf) {
    using namespace arch;

    PerCpu& cpu = current_cpu();
    ++cpu.irq_depth;

    bool is_irq = (tf->scause & MNOS_ARCH_SCAUSE_INTERRUPT_MASK) != 0;
    u64 code = tf->scause & MNOS_ARCH_SCAUSE_CODE_MASK;

    if (is_irq) {
        switch (code) {
            case MNOS_ARCH_IRQ_TIMER_CODE: {
                arch::timer::on_tick();
                break;
            }
            case MNOS_ARCH_IRQ_EXTERNAL_CODE: {
                u32 irq = drivers::plic::claim(cpu.hartid);

                if (irq != drivers::plic::MNOS_DRIVERS_PLIC_NO_IRQ) {
                    lib::kprintf("[plic] External IRQ %u claimed on hart %lu\n", irq, cpu.hartid);
                    drivers::plic::complete(cpu.hartid, irq);
                }

                break;
            }
            default: {
                lib::kprintf("[trap] Unhandled interrupt: %s (code=%lu)\n", arch::trap::cause_name(tf->scause), code);
                break;
            }
        }
    } else {
        switch (code) {
            case MNOS_ARCH_EXC_BREAKPOINT_CODE: {
                u64 insn_len = arch::trap::riscv_insn_len(tf->sepc);

                lib::kprintf("[trap] Breakpoint handled at sepc=0x%016lx (insn_len=%lu bytes)\n", tf->sepc, insn_len);

                tf->sepc += insn_len;
                ++arch::trap::g_breakpoint_count;

                break;
            }

            default: {
                KPANIC("Unhandled trap: %s (scause=0x%016lx, sepc=0x%016lx, stval=0x%016lx)",
                       arch::trap::cause_name(tf->scause), tf->scause, tf->sepc, tf->stval);
            }
        }
    }
    --cpu.irq_depth;
}

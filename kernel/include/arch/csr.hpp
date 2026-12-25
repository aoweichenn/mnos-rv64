#pragma once

#include <lib/types.hpp>

namespace arch {
// sstatus 的三个位分别记录当前中断使能、陷入前的中断使能和先前特权级
constexpr u64 MNOS_ARCH_SSTATUS_SIE_MASK = 1ULL << 1;
constexpr u64 MNOS_ARCH_SSTATUS_SPIE_MASK = 1ULL << 5;
constexpr u64 MNOS_ARCH_SSTATUS_SPP_MASK = 1ULL << 8;

// sie 和 sip 中相同的位号分别表示使能和待处
constexpr u64 MNOS_ARCH_SIE_SSIE_MASK = 1ULL << 1;
constexpr u64 MNOS_ARCH_SIE_STIE_MASK = 1ULL << 5;
constexpr u64 MNOS_ARCH_SIE_SEIE_MASK = 1ULL << 9;

// RV64 在最高位标记中断，其余位保存原因编号
constexpr u64 MNOS_ARCH_SCAUSE_INTERRUPT_MASK = 1ULL << 63;
constexpr u64 MNOS_ARCH_SCAUSE_CODE_MASK = ~MNOS_ARCH_SCAUSE_INTERRUPT_MASK;

// 当 scause 的最高位为 1，低 63 位按中断编号解释
constexpr u64 MNOS_ARCH_IRQ_SOFTWARE_CODE = 1;
constexpr u64 MNOS_ARCH_IRQ_TIMER_CODE = 5;
constexpr u64 MNOS_ARCH_IRQ_EXTERNAL_CODE = 9;

// 当 scause 的最高位为 0，低 63 位按同步异常编号解释
constexpr u64 MNOS_ARCH_EXC_INST_MISALIGNED_CODE = 0;
constexpr u64 MNOS_ARCH_EXC_INST_ACCESS_CODE = 1;
constexpr u64 MNOS_ARCH_EXC_ILLEGAL_INST_CODE = 2;
constexpr u64 MNOS_ARCH_EXC_BREAKPOINT_CODE = 3;
constexpr u64 MNOS_ARCH_EXC_LOAD_MISALIGNED_CODE = 4;
constexpr u64 MNOS_ARCH_EXC_LOAD_ACCESS_CODE = 5;
constexpr u64 MNOS_ARCH_EXC_STORE_MISALIGNED_CODE = 6;
constexpr u64 MNOS_ARCH_EXC_STORE_ACCESS_CODE = 7;
constexpr u64 MNOS_ARCH_EXC_ECALL_USER_CODE = 8;
constexpr u64 MNOS_ARCH_EXC_ECALL_SUPERVISOR_CODE = 9;
constexpr u64 MNOS_ARCH_EXC_INST_PAGE_FAULT_CODE = 12;
constexpr u64 MNOS_ARCH_EXC_LOAD_PAGE_FAULT_CODE = 13;
constexpr u64 MNOS_ARCH_EXC_STORE_PAGE_FAULT_CODE = 15;
}  // namespace arch

namespace arch {
inline u64 read_sstatus() {
    u64 val;
    asm volatile("csrr %0, sstatus" : "=r"(val));
    return val;
}

inline void write_sstatus(u64 val) {
    asm volatile("csrw sstatus, %0" : : "r"(val));
}

inline u64 read_sie() {
    u64 val;
    asm volatile("csrr %0, sie" : "=r"(val));
    return val;
}

inline void write_sie(u64 val) {
    asm volatile("csrw sie, %0" : : "r"(val));
}

inline u64 read_stvec() {
    u64 val;
    asm volatile("csrr %0, stvec" : "=r"(val));
    return val;
}

inline void write_stvec(u64 val) {
    asm volatile("csrw stvec, %0" : : "r"(val));
}

inline u64 read_scause() {
    u64 val;
    asm volatile("csrr %0, scause" : "=r"(val));
    return val;
}

inline u64 read_sepc() {
    u64 val;
    asm volatile("csrr %0, sepc" : "=r"(val));
    return val;
}

inline u64 read_stval() {
    u64 val;
    asm volatile("csrr %0, stval" : "=r"(val));
    return val;
}

inline u64 read_satp() {
    u64 val;
    asm volatile("csrr %0, satp" : "=r"(val));
    return val;
}

inline void write_satp(u64 val) {
    asm volatile("csrw satp, %0" : : "r"(val) : "memory");
}

inline u64 read_time() {
    u64 val;
    asm volatile("rdtime %0" : "=r"(val));
    return val;
}

inline u64 read_tp() {
    u64 val;
    asm volatile("mv %0, tp" : "=r"(val));
    return val;
}

inline void write_tp(u64 val) {
    asm volatile("mv tp, %0" : : "r"(val));
}

inline u64 read_fp() {
    u64 val;
    asm volatile("mv %0, fp" : "=r"(val));
    return val;
}

inline void enable_irq() {
    asm volatile("csrs sstatus, %0" : : "r"(MNOS_ARCH_SSTATUS_SIE_MASK) : "memory");
}

inline void disable_irq() {
    asm volatile("csrc sstatus, %0" : : "r"(MNOS_ARCH_SSTATUS_SIE_MASK) : "memory");
}

inline bool irq_enabled() {
    return (read_sstatus() & MNOS_ARCH_SSTATUS_SIE_MASK) != 0;
}

inline void fence_rw_rw() {
    asm volatile("fence rw, rw" : : : "memory");
}

inline void fence_r_rw() {
    asm volatile("fence r, rw" : : : "memory");
}

inline void fence_rw_w() {
    asm volatile("fence rw, w" : : : "memory");
}

inline void fence_iorw_iorw() {
    asm volatile("fence iorw, iorw" : : : "memory");
}

inline void sfence_vma() {
    asm volatile("sfence.vma zero, zero" : : : "memory");
}

inline void sfence_vma_addr(vaddr_t va) {
    asm volatile("sfence.vma %0, zero" : : "r"(va) : "memory");
}

inline void wfi() {
    asm volatile("wfi");
}

inline void cpu_relax() {
    asm volatile("" : : : "memory");
}
}  // namespace arch

namespace arch {
class IrqGuard {
public:
    IrqGuard() : was_enabled_(irq_enabled()) { disable_irq(); }

    ~IrqGuard() {
        if (this->was_enabled_) {
            enable_irq();
        }
    }

    IrqGuard(const IrqGuard&) = delete;
    IrqGuard& operator=(const IrqGuard&) = delete;

private:
    bool was_enabled_;
};
}  // namespace arch

#include <arch/trap.hpp>

// 在汇编期把寄存器编号展开为 xN，保存和恢复共用同一个槽位公式。
.macro transfer_gpr op, index
    \op x\index, (\index * MNOS_ARCH_RV64_REGISTER_BYTES)(sp)
.endm

// x0 恒为零，x2 需要单独保存陷入前的 sp。
.macro transfer_gprs op
    .altmacro
    .set .Lreg_index, 1
    .rept MNOS_ARCH_TRAP_GPR_COUNT - 1
        .if .Lreg_index != MNOS_ARCH_TRAP_SP_INDEX
            // % 把表达式的值传给宏，例如寄存器序号 5 展开为 x5。
            transfer_gpr \op, %.Lreg_index
        .endif
        .set .Lreg_index, .Lreg_index + 1
    .endr
    .noaltmacro
.endm

.section .text
.balign MNOS_ARCH_TRAP_ENTRY_ALIGNMENT
.global kernel_trap_entry
kernel_trap_entry:
    /* 分配栈空间 */
    addi sp, sp, -MNOS_ARCH_TRAP_FRAME_BYTES

    /* 保存通用寄存器 (不含 sp) */
    sd zero, 0(sp)
    transfer_gprs sd

    /* 保存陷入之前的 sp */
    addi t0, sp, MNOS_ARCH_TRAP_FRAME_BYTES
    sd t0, MNOS_ARCH_TRAP_SP_OFFSET(sp)

    /* 保存 S 模式陷入相关的 CSR */
    csrr t0, sstatus
    sd t0, MNOS_ARCH_TRAP_SSTATUS_OFFSET(sp)

    csrr t0, sepc
    sd t0, MNOS_ARCH_TRAP_SEPC_OFFSET(sp)

    csrr t0, stval
    sd t0, MNOS_ARCH_TRAP_STVAL_OFFSET(sp)

    csrr t0, scause
    sd t0, MNOS_ARCH_TRAP_SCAUSE_OFFSET(sp)

    /* 调用 C++ 陷入处理函数 */
    mv a0, sp
    call trap_dispatch

    /* 恢复 status 和 sepc */
    ld t0, MNOS_ARCH_TRAP_SSTATUS_OFFSET(sp)
    csrw sstatus, t0

    ld t0, MNOS_ARCH_TRAP_SEPC_OFFSET(sp)
    csrw sepc, t0

    /* 恢复通用寄存器 */
    transfer_gprs ld

    /* 释放 TrapFrame, 退出陷入处理 */
    addi sp, sp, MNOS_ARCH_TRAP_FRAME_BYTES
    sret

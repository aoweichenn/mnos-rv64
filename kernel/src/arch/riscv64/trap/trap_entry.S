.equ MNOS_ARCH_TRAP_FRAME_BYTES, 288
.equ MNOS_ARCH_TRAP_SSTATUS_OFFSET, 256
.equ MNOS_ARCH_TRAP_SEPC_OFFSET, 264
.equ MNOS_ARCH_TRAP_STVAL_OFFSET, 272
.equ MNOS_ARCH_TRAP_SCAUSE_OFFSET, 280

.section .text
.align 2
.global kernel_trap_entry
kernel_trap_entry:
    /* 分配栈空间 */
    addi sp, sp, -MNOS_ARCH_TRAP_FRAME_BYTES

    /* 保存通用寄存器 (不含 sp) */
    sd x0, 0*8(sp)
    sd x1, 1*8(sp)
    sd x3, 3*8(sp)
    sd x4, 4*8(sp)
    sd x5, 5*8(sp)
    sd x6, 6*8(sp)
    sd x7, 7*8(sp)
    sd x8, 8*8(sp)
    sd x9, 9*8(sp)
    sd x10, 10*8(sp)
    sd x11, 11*8(sp)
    sd x12, 12*8(sp)
    sd x13, 13*8(sp)
    sd x14, 14*8(sp)
    sd x15, 15*8(sp)
    sd x16, 16*8(sp)
    sd x17, 17*8(sp)
    sd x18, 18*8(sp)
    sd x19, 19*8(sp)
    sd x20, 20*8(sp)
    sd x21, 21*8(sp)
    sd x22, 22*8(sp)
    sd x23, 23*8(sp)
    sd x24, 24*8(sp)
    sd x25, 25*8(sp)
    sd x26, 26*8(sp)
    sd x27, 27*8(sp)
    sd x28, 28*8(sp)
    sd x29, 29*8(sp)
    sd x30, 30*8(sp)
    sd x31, 31*8(sp)

    /* 保存陷入之前的 sp */
    addi t0, sp, MNOS_ARCH_TRAP_FRAME_BYTES
    sd t0, 2*8(sp)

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
    ld x1, 1*8(sp)
    ld x3, 3*8(sp)
    ld x4, 4*8(sp)
    ld x5, 5*8(sp)
    ld x6, 6*8(sp)
    ld x7, 7*8(sp)
    ld x8, 8*8(sp)
    ld x9, 9*8(sp)
    ld x10, 10*8(sp)
    ld x11, 11*8(sp)
    ld x12, 12*8(sp)
    ld x13, 13*8(sp)
    ld x14, 14*8(sp)
    ld x15, 15*8(sp)
    ld x16, 16*8(sp)
    ld x17, 17*8(sp)
    ld x18, 18*8(sp)
    ld x19, 19*8(sp)
    ld x20, 20*8(sp)
    ld x21, 21*8(sp)
    ld x22, 22*8(sp)
    ld x23, 23*8(sp)
    ld x24, 24*8(sp)
    ld x25, 25*8(sp)
    ld x26, 26*8(sp)
    ld x27, 27*8(sp)
    ld x28, 28*8(sp)
    ld x29, 29*8(sp)
    ld x30, 30*8(sp)
    ld x31, 31*8(sp)

    /* 释放 TrapFrame, 退出陷入处理 */
    addi sp, sp, MNOS_ARCH_TRAP_FRAME_BYTES
    sret
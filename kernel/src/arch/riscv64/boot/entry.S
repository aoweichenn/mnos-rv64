/*
* minios RISC-V 64 S-Mode boot entry
*
* OpenSBI transfers control here at 0x80200000 in Supervisor Mode (S-Mode):
*   a0 = hartid (hardware thread / CPU core ID)
*   a1 = physical address of the Flattened Device Tree (DTB)
*/

#include <arch/config.hpp>
#include <mm/page.hpp>

// 给 kernel.ld 导出绝对符号，不占用内存。
.global MNOS_ARCH_LINK_PAGE_BYTES
.equ MNOS_ARCH_LINK_PAGE_BYTES, 1 << MNOS_MM_PAGE_SHIFT_BITS
.global MNOS_ARCH_LINK_POINTER_BYTES
.equ MNOS_ARCH_LINK_POINTER_BYTES, __SIZEOF_POINTER__
.global MNOS_ARCH_LINK_STACK_ALIGNMENT
.equ MNOS_ARCH_LINK_STACK_ALIGNMENT, MNOS_ARCH_ABI_STACK_ALIGNMENT

.section .text.entry, "ax"
.global _start
_start:
    // 初始化中断使能寄存器和中断等待寄存器
    csrw sie, zero
    csrw sip, zero

    // 保存 hart 编号和 dtb
    mv s1, a0
    mv s2, a1

    li t0, MNOS_ARCH_SMP_HART_LIMIT

    bgeu s1, t0, .Lpark

    // 初始化 bss
    la t0, __bss_start
    la t1, __bss_end

.Lbss_zero_loop:
    bgeu t0, t1, .Lbss_zero_done
    sd zero, 0(t0)
    addi t0, t0, MNOS_ARCH_RV64_REGISTER_BYTES
    j .Lbss_zero_loop

.Lbss_zero_done:
    // 初始化单核心栈帧
    la t0, __boot_stack_bottom
    addi t1, s1, 1
    li t2, MNOS_ARCH_BOOT_STACK_BYTES
    mul t1, t1, t2
    add sp, t0, t1

    mv fp, zero
    mv a0, s1
    mv a1, s2
    mv a2, sp
    call kmain

.Lpark:
    wfi
    j .Lpark

// 在 NOBITS 段中为每个 hart 预留启动栈
.section .boot_stack, "aw", @nobits
.p2align MNOS_MM_PAGE_SHIFT_BITS
.global boot_stacks
boot_stacks:
    .space MNOS_ARCH_SMP_HART_LIMIT * MNOS_ARCH_BOOT_STACK_BYTES

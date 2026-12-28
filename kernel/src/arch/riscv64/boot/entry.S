/*
* minios RISC-V 64 S-Mode boot entry
*
* OpenSBI transfers control here at 0x80200000 in Supervisor Mode (S-Mode):
*   a0 = hartid (hardware thread / CPU core ID)
*   a1 = physical address of the Flattened Device Tree (DTB)
*/

#include <arch/address.hpp>
#include <arch/config.hpp>
#include <mm/page.hpp>

// 给 kernel.ld 导出绝对符号，不占用内存。
.global MNOS_ARCH_LINK_DIRECT_OFFSET
.equ MNOS_ARCH_LINK_DIRECT_OFFSET, MNOS_ARCH_DIRECT_VIRTUAL_BASE

.global MNOS_ARCH_LINK_PAGE_BYTES
.equ MNOS_ARCH_LINK_PAGE_BYTES, 1 << MNOS_MM_PAGE_SHIFT_BITS

.global MNOS_ARCH_LINK_POINTER_BYTES
.equ MNOS_ARCH_LINK_POINTER_BYTES, __SIZEOF_POINTER__

.global MNOS_ARCH_LINK_STACK_ALIGNMENT
.equ MNOS_ARCH_LINK_STACK_ALIGNMENT, MNOS_ARCH_ABI_STACK_ALIGNMENT

// Sv39 根表
.equ MNOS_ARCH_BOOT_VPN_BITS, 9
.equ MNOS_ARCH_BOOT_ROOT_ENTRIES, 1 << MNOS_ARCH_BOOT_VPN_BITS
.equ MNOS_ARCH_BOOT_GIGA_SHIFT, MNOS_MM_PAGE_SHIFT_BITS + MNOS_ARCH_BOOT_VPN_BITS + MNOS_ARCH_BOOT_VPN_BITS
.equ MNOS_ARCH_BOOT_INDEX_MASK, MNOS_ARCH_BOOT_ROOT_ENTRIES - 1
.equ MNOS_ARCH_BOOT_HIGH_INDEX, (MNOS_ARCH_DIRECT_VIRTUAL_BASE >> MNOS_ARCH_BOOT_GIGA_SHIFT) & MNOS_ARCH_BOOT_INDEX_MASK
.equ MNOS_ARCH_BOOT_KERNEL_INDEX, 2
.equ MNOS_ARCH_BOOT_TAIL_ENTRIES, MNOS_ARCH_BOOT_ROOT_ENTRIES - MNOS_ARCH_BOOT_HIGH_INDEX - MNOS_ARCH_DIRECT_SIZE_GIB
.equ MNOS_ARCH_BOOT_PTE_BYTES, MNOS_ARCH_RV64_REGISTER_BYTES
.equ MNOS_ARCH_PTE_PPN_SHIFT, 10
.equ MNOS_ARCH_BOOT_LEAF_SHIFT, MNOS_ARCH_BOOT_GIGA_SHIFT - MNOS_MM_PAGE_SHIFT_BITS + MNOS_ARCH_PTE_PPN_SHIFT

// 标志位
.equ MNOS_ARCH_PTE_VALID_MASK, 1 << 0
.equ MNOS_ARCH_PTE_READ_MASK, 1 << 1
.equ MNOS_ARCH_PTE_WRITE_MASK, 1 << 2
.equ MNOS_ARCH_PTE_EXEC_MASK, 1 << 3
.equ MNOS_ARCH_PTE_ACCESSED_MASK, 1 << 6
.equ MNOS_ARCH_PTE_DIRTY_MASK, 1 << 7

// 标志位组合
.equ MNOS_ARCH_BOOT_READ_FLAGS, MNOS_ARCH_PTE_VALID_MASK | MNOS_ARCH_PTE_READ_MASK | MNOS_ARCH_PTE_ACCESSED_MASK
.equ MNOS_ARCH_BOOT_RX_FLAGS, MNOS_ARCH_BOOT_READ_FLAGS | MNOS_ARCH_PTE_EXEC_MASK
.equ MNOS_ARCH_BOOT_RW_FLAGS, MNOS_ARCH_BOOT_READ_FLAGS | MNOS_ARCH_PTE_WRITE_MASK | MNOS_ARCH_PTE_DIRTY_MASK
.equ MNOS_ARCH_BOOT_RWX_FLAGS, MNOS_ARCH_BOOT_RW_FLAGS | MNOS_ARCH_PTE_EXEC_MASK

// SATP
.equ MNOS_ARCH_SATP_SV39_MODE, 8
.equ MNOS_ARCH_SATP_MODE_SHIFT, 60

// 启动阶段使用的临时根页表
.section .rodata.boot_pt, "a"
.p2align MNOS_MM_PAGE_SHIFT_BITS
.Lboot_root:
    .zero MNOS_ARCH_BOOT_KERNEL_INDEX * MNOS_ARCH_BOOT_PTE_BYTES
    .quad (MNOS_ARCH_BOOT_KERNEL_INDEX << MNOS_ARCH_BOOT_LEAF_SHIFT) | MNOS_ARCH_BOOT_RX_FLAGS
    .zero (MNOS_ARCH_BOOT_HIGH_INDEX - MNOS_ARCH_BOOT_KERNEL_INDEX - 1) * MNOS_ARCH_BOOT_PTE_BYTES

    .set .Lbank, 0
    .rept MNOS_ARCH_DIRECT_SIZE_GIB
        .if .Lbank == MNOS_ARCH_BOOT_KERNEL_INDEX
            .quad (.Lbank << MNOS_ARCH_BOOT_LEAF_SHIFT) | MNOS_ARCH_BOOT_RWX_FLAGS
        .else
            .quad (.Lbank << MNOS_ARCH_BOOT_LEAF_SHIFT) | MNOS_ARCH_BOOT_RW_FLAGS
        .endif

        .set .Lbank, .Lbank + 1
    .endr

    .zero MNOS_ARCH_BOOT_TAIL_ENTRIES * MNOS_ARCH_BOOT_PTE_BYTES

// 开启分页并跳转到高半区
.macro enter_high_half
    la t0, .Lboot_root
    srli t0, t0, MNOS_MM_PAGE_SHIFT_BITS

    li t1, (MNOS_ARCH_SATP_SV39_MODE << MNOS_ARCH_SATP_MODE_SHIFT)
    or t0, t0, t1

    la t1, .Lhigh\@
    li t2, MNOS_ARCH_DIRECT_VIRTUAL_BASE
    add t1, t1, t2

    sfence.vma
    csrw satp, t0
    sfence.vma

    jr t1
.Lhigh\@:
.endm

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

    // 进入高半区
    enter_high_half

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

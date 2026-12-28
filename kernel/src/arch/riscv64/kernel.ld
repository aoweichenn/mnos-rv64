/*
 * minios RISC-V 64 linker script
 *
 * QEMU virt + OpenSBI loads the S-Mode kernel payload at physical address 0x80200000
 * (OpenSBI reserves 0x80000000 - 0x801fffff for M-Mode firmware).
 *
 * Every major section is 4 KiB page-aligned from Phase 0 onward so Phase 2 (Sv39 paging)
 * can map .text (R+X), .rodata (R), and .data/.bss (R+W) with strict hardware permissions.
 */

OUTPUT_ARCH(riscv)
ENTRY(__entry_pa)

__entry_pa = _start - MNOS_ARCH_LINK_DIRECT_OFFSET;
MNOS_ARCH_LINK_PHYSICAL_BASE = 0x80200000;

SECTIONS {
    . = MNOS_ARCH_LINK_DIRECT_OFFSET + MNOS_ARCH_LINK_PHYSICAL_BASE;
    __kernel_start = .;

    /* Executable code: _start MUST be placed at exact MNOS_ARCH_LINK_PHYSICAL_BASE (0x80200000) */
.text ALIGN(MNOS_ARCH_LINK_PAGE_BYTES) : AT(ADDR(.text) - MNOS_ARCH_LINK_DIRECT_OFFSET) {
    __text_start = .;
    KEEP(*(.text.entry))
    *(.text .text.*)
    . = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
    __text_end = .;
}

.rodata ALIGN(MNOS_ARCH_LINK_PAGE_BYTES) : AT(ADDR(.rodata) - MNOS_ARCH_LINK_DIRECT_OFFSET) {
    __rodata_start = .;
    *(.rodata .rodata.*)
    *(.srodata .srodata.*)

    . = ALIGN(MNOS_ARCH_LINK_POINTER_BYTES);
    __init_array_start = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
    KEEP(*(.init_array))
    __init_array_end = .;

    . = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
    __rodata_end = .;
}

.data ALIGN(MNOS_ARCH_LINK_PAGE_BYTES) : AT(ADDR(.data) - MNOS_ARCH_LINK_DIRECT_OFFSET) {
    __data_start = .;
    *(.data .data.*)
    *(.sdata .sdata.*)
    . = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
    __data_end = .;
}

.bss ALIGN(MNOS_ARCH_LINK_PAGE_BYTES) : AT(ADDR(.bss) - MNOS_ARCH_LINK_DIRECT_OFFSET) {
    __bss_start = .;
    *(.sbss .sbss.*)
    *(.bss .bss.*)
    *(COMMON)
    . = ALIGN(MNOS_ARCH_LINK_STACK_ALIGNMENT);
    __bss_end = .;

    . = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
    __boot_stack_bottom = .;
    KEEP(*(.boot_stack))
    . = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
    __boot_stack_top = .;
}

. = ALIGN(MNOS_ARCH_LINK_PAGE_BYTES);
__kernel_end = .;

/DISCARD/ : {
    *(.eh_frame*)
    *(.comment)
    *(.note.*)
}
}

#!/usr/bin/env python3
"""Phase 0 串口验收条件。"""

from lesson import MNOS_TEST_DTB_HEADER_MAGIC, MNOS_TEST_KERNEL_TEXT_BASE

MNOS_TEST_PHASE_BOOT_CHECKS = (
    ("[minios] booting on riscv64", "Kernel boot banner"),
    ("C++ global constructors: OK", "C++ .init_array execution"),
    ("PerCpu bound via tp: hartid=0", "PerCpu tp binding"),
    ("OpenSBI spec version:", "OpenSBI Base extension query"),
    (f"DTB magic: 0x{MNOS_TEST_DTB_HEADER_MAGIC:08x} (valid)", "Device Tree Blob validation"),
    (f".text   : 0x{MNOS_TEST_KERNEL_TEXT_BASE:016x}", f"Kernel .text loaded at {MNOS_TEST_KERNEL_TEXT_BASE:#x}"),
    ("Shutting down via OpenSBI SRST", "Clean OpenSBI SRST shutdown"),
)


if __name__ == "__main__":
    from qemu_test import main

    raise SystemExit(main(0))

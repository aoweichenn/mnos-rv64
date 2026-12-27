#!/usr/bin/env python3
"""启动本课内核，按阶段检查串口输出。只依赖 Python 标准库。"""

import argparse
import math
import os
import re
import runpy
import subprocess
import tempfile
from importlib import import_module
from pathlib import Path

MNOS_TEST_COURSE_SMP_LESSON = 3
MNOS_TEST_COURSE_DISK_LESSON = 6
MNOS_TEST_COURSE_NETWORK_LESSON = 7
MNOS_TEST_COURSE_LAST_PHASE = 9
MNOS_TEST_QEMU_SMP_HARTS = 4
MNOS_TEST_QEMU_DEFAULT_RAM = "4G"
MNOS_TEST_QEMU_DISK_BYTES = 4 * 1024 * 1024
MNOS_TEST_QEMU_BOOT_TIMEOUT_SEC = 10
MNOS_TEST_QEMU_SMP_TIMEOUT_SEC = 15
MNOS_TEST_QEMU_NETWORK_TIMEOUT_SEC = 20


def load_lesson(path):
    # 直接读取源码，防止同一秒内切课时按时间戳复用旧课的 .pyc。
    config = runpy.run_path(str(path))
    return config["MNOS_TEST_COURSE_LESSON_ID"], config["MNOS_TEST_COURSE_EXTRA_CHECKS"]


MNOS_TEST_COURSE_LESSON_ID, MNOS_TEST_COURSE_EXTRA_CHECKS = load_lesson(Path(__file__).with_name("lesson.py"))


def qemu_command(kernel, disk):
    # 即使只检查早期阶段，当前内核仍会执行完整的启动流程。
    harts = MNOS_TEST_QEMU_SMP_HARTS if MNOS_TEST_COURSE_LESSON_ID >= MNOS_TEST_COURSE_SMP_LESSON else 1
    memory = os.getenv("MEM") or MNOS_TEST_QEMU_DEFAULT_RAM
    command = [
        os.getenv("QEMU") or "qemu-system-riscv64",
        "-machine", "virt", "-bios", "default", "-nographic",
        "-smp", str(harts), "-m", memory,
        "-kernel", str(kernel),
    ]
    if os.getenv("SPARSE_RAM") == "1":
        command[command.index("-machine") + 1] = "virt,memory-backend=ram"
        command.extend(["-object", f"memory-backend-ram,id=ram,size={memory},reserve=off"])
    if MNOS_TEST_COURSE_LESSON_ID >= MNOS_TEST_COURSE_DISK_LESSON:
        command.extend([
            "-drive", f"file={disk},if=none,format=raw,id=hd0",
            "-device", "virtio-blk-device,drive=hd0",
        ])
    if MNOS_TEST_COURSE_LESSON_ID >= MNOS_TEST_COURSE_NETWORK_LESSON:
        command.extend(["-netdev", "user,id=net0", "-device", "virtio-net-device,netdev=net0"])
    return command


def verify(log, checks):
    failures = []
    for needle, description in checks:
        if isinstance(needle, str):
            found = needle in log
        elif isinstance(needle, re.Pattern):
            found = needle.search(log)
        else:
            found = needle(log)
        if found:
            print(f"[PASS] {description}")
        else:
            failures.append(f"{description} 检查失败")
    if "[KERNEL PANIC]" in log or ": FAIL" in log:
        failures.append("内核报告 panic 或自检失败")
    for failure in failures:
        print(f"[FAIL] {failure}")
    return not failures


def boot(command, timeout_sec, checks):
    try:
        result = subprocess.run(
            command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, timeout=timeout_sec, check=False,
        )
    except subprocess.TimeoutExpired as error:
        # run 已终止并回收子进程，保留超时前的串口输出方便调试。
        print((error.stdout or b"").decode(errors="replace"))
        print(f"[FAIL] QEMU 超时 ({timeout_sec:g} s)")
        return False
    log = result.stdout.decode(errors="replace")
    print(log.rstrip())
    if result.returncode:
        print(f"[FAIL] QEMU 退出码 {result.returncode}")
        return False
    return verify(log, checks)


def run(kernel, timeout_sec, phases):
    checks = []
    reboot_checks = []
    for phase in phases:
        suite = import_module(f"test_phase{phase}")
        checks.extend(suite.MNOS_TEST_PHASE_BOOT_CHECKS)
        reboot_checks.extend(getattr(suite, "MNOS_TEST_PHASE_REBOOT_CHECKS", ()))
    if MNOS_TEST_COURSE_LAST_PHASE in phases:
        checks.extend(MNOS_TEST_COURSE_EXTRA_CHECKS)

    with tempfile.TemporaryDirectory(prefix="kernel-test-") as directory:
        disk = Path(directory) / "disk.img"
        if MNOS_TEST_COURSE_LESSON_ID >= MNOS_TEST_COURSE_DISK_LESSON:
            with disk.open("xb") as image:
                image.truncate(MNOS_TEST_QEMU_DISK_BYTES)
        command = qemu_command(kernel, disk)
        print(f"[TEST] Lesson {MNOS_TEST_COURSE_LESSON_ID:02} Phase {phases} boot 1", flush=True)
        if not boot(command, timeout_sec, checks):
            return False
        if reboot_checks:
            print("[TEST] boot 2 使用第一次启动写入的磁盘", flush=True)
            if not boot(command, timeout_sec, reboot_checks):
                return False
    print(f"[OK] Lesson {MNOS_TEST_COURSE_LESSON_ID:02} 通过 {len(checks) + len(reboot_checks)} 项串口检查")
    return True


def default_timeout_sec(lesson):
    if lesson >= MNOS_TEST_COURSE_NETWORK_LESSON:
        return MNOS_TEST_QEMU_NETWORK_TIMEOUT_SEC
    if lesson >= MNOS_TEST_COURSE_SMP_LESSON:
        return MNOS_TEST_QEMU_SMP_TIMEOUT_SEC
    return MNOS_TEST_QEMU_BOOT_TIMEOUT_SEC


def main(phase=None):
    default_sec = default_timeout_sec(MNOS_TEST_COURSE_LESSON_ID)
    parser = argparse.ArgumentParser(
        description=__doc__,
        epilog=f"QEMU 指定模拟器，TIMEOUT_SEC 指定每次启动的超时秒数（默认 {default_sec}）。",
    )
    parser.add_argument("kernel", nargs="?", type=Path, default=Path("build/kernel.elf"))
    args = parser.parse_args()
    try:
        timeout_sec = float(os.getenv("TIMEOUT_SEC") or default_sec)
        if not math.isfinite(timeout_sec) or timeout_sec <= 0:
            raise ValueError
    except ValueError:
        parser.error("TIMEOUT_SEC 必须是有限的正数")
    if not args.kernel.is_file():
        parser.error(f"找不到 {args.kernel}，请先运行 make build")
    last_phase = min(MNOS_TEST_COURSE_LESSON_ID, MNOS_TEST_COURSE_LAST_PHASE)
    phases = list(range(last_phase + 1)) if phase is None else [phase]
    try:
        return 0 if run(args.kernel, timeout_sec, phases) else 1
    except OSError as error:
        print(f"[FAIL] {error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

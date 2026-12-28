"""测试宿主机的验收逻辑。通过替身模拟 QEMU 失败和重启。"""

import io
import json
import os
import py_compile
import re
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

import qemu_test as runner
from check_constants import MNOS_TEST_CONSTANT_NAME_PATTERN, magic_numbers, source_names


class TestCompilationDatabase(unittest.TestCase):
    def test_unlinked_kernel_sources_use_kernel_flags(self):
        generator = Path(__file__).with_name("gen_compdb.py").resolve()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            linked = Path("kernel/src/init/kmain.cpp")
            draft = Path("kernel/src/arch/riscv64/trap/timer.cpp")
            for path in (linked, draft):
                (root / path.parent).mkdir(parents=True)
                (root / path).touch()
            subprocess.run([sys.executable, generator, "clang++", "-Ikernel/include -Wno-register", "", linked],
                           cwd=root, check=True, capture_output=True)
            entries = json.loads((root / "compile_commands.json").read_text())
            self.assertCountEqual([entry["file"] for entry in entries], [str(root / linked), str(root / draft)])
            for entry in entries:
                self.assertIn("-Ikernel/include", entry["arguments"])
                self.assertIn("-Wno-register", entry["arguments"])


class TestDtbRanges(unittest.TestCase):
    def test_insert_before_first_moves_existing_ranges_right(self):
        # 依次插入两段高地址，再从数组开头插入。编译的是真实 dtb.cpp，驱动只收发区间。
        root = Path(__file__).resolve().parents[1]
        driver = r"""
#include <iostream>
#include <mm/dtb.hpp>

int main() {
    mm::dtb::MemoryMap map{};
    paddr_t start{};
    paddr_t end{};
    while (std::cin >> start >> end) {
        if (!map.add(start, end)) {
            return 1;
        }
    }
    for (usize i = 0; i < map.count; ++i) {
        std::cout << map.ranges[i].start << ' ' << map.ranges[i].end << '\n';
    }
}
"""
        ranges = [(0x7000, 0x9000), (0xE000, 0x12000), (0, 0x3000)]
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "ranges"
            subprocess.run([os.environ.get("HOST_CXX", "clang++"), "-std=c++20", "-Wall", "-Wextra",
                            "-Wpedantic", "-fsanitize=bounds", "-fsanitize-trap=bounds", "-Ikernel/include",
                            "kernel/src/mm/dtb.cpp", "-x", "c++", "-", "-o", exe], cwd=root, input=driver,
                           text=True, check=True)
            result = subprocess.run([exe], input="".join(f"{a} {b}\n" for a, b in ranges), text=True,
                                    capture_output=True, timeout=5)
        self.assertEqual(result.returncode, 0, "检查 add() 从后向前移动区间时的循环方向和下标")
        self.assertEqual(result.stdout, "".join(f"{a} {b}\n" for a, b in sorted(ranges)))


class TestConstantNames(unittest.TestCase):
    def test_unnamed_numbers_in_code(self):
        examples = {
            "trap.cpp": ("const auto mask = 0x3ULL;\nreturn count < 5;", [(1, "0x3ULL"), (2, "5")]),
            "timer.hpp": ("void wait(u64 cycles = 10'000ULL);", [(1, "10'000ULL")]),
            "entry.S": ("sd x12, 24(sp)\n.align 2", [(1, "24"), (2, "2")]),
            "kernel.ld": (". = ALIGN(4096);", [(1, "4096")]),
            "qemu_test.py": ("def timeout():\n    return 15", [(2, "15")]),
            "count.hpp": ("constexpr u64 ticks() { return 42; }", [(1, "42")]),
            "flag.hpp": ("#define SET_FLAG(x) ((x) | 0x80U)", [(1, "0x80U")]),
        }
        for name, (source, expected) in examples.items():
            with self.subTest(file=name):
                self.assertEqual(list(magic_numbers(Path(name), source)), expected)

    def test_named_layout_and_syntax_are_allowed(self):
        examples = {
            "timer.hpp": """constexpr u64 MNOS_ARCH_TIMER_TIMEBASE_HZ =
    10'000'000ULL; // 10 MHz
constexpr u64 MNOS_ARCH_TIMER_TICK_HZ = 100;
constexpr u64 MNOS_ARCH_TIMER_TICK_LIMIT{25};
enum class Mode { MNOS_ARCH_TIMER_FAST_MODE = 1 << 3 };
auto f(u64 i) { return i == 0 ? 1ULL : i - 1; }
void log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
""",
            "panic.cpp": """lib::kprintf("  #0: ra=0x%016lx", ra); /* fp - 16 */""",
            "entry.S": "#define MNOS_ARCH_BOOT_STACK_BYTES 16384\n.equ MNOS_ARCH_TRAP_GPR_COUNT, 32\nsd x12, 0(sp)",
            "kernel.ld": "MNOS_ARCH_LINK_PHYSICAL_BASE = 0x80200000;",
            "qemu_test.py": "MNOS_TEST_QEMU_BOOT_TIMEOUT_SEC = 10\ndef timeout():\n    return 0",
        }
        for name, source in examples.items():
            with self.subTest(file=name):
                self.assertEqual(list(magic_numbers(Path(name), source)), [])

    def test_project_and_fields(self):
        for name in ("MNOS_MM_PAGE_SIZE_BYTES", "MNOS_ARCH_SBI_GET_SPEC_VERSION_FID"):
            self.assertIsNotNone(MNOS_TEST_CONSTANT_NAME_PATTERN.fullmatch(name))
        for name in ("OTHER_MM_PAGE_SIZE_BYTES", "MNOS_MM_PAGE_BYTES", "MNOS_MM_PAGE__BYTES",
                     "MNOS_MM_Page_SIZE_BYTES", "oldConstant"):
            self.assertIsNone(MNOS_TEST_CONSTANT_NAME_PATTERN.fullmatch(name))

    def test_cpp_declarations(self):
        source = """// constexpr u32 ignored = 1;
constexpr auto size() { return 0; }
static constexpr u64 bad[] = {1, 2};
enum class State : u8 { First = 0, Second };
const FileOps ops = {};
void run() {
    const auto count = size();
    constexpr const char* label = "constexpr auto fake = 1;";
}
extern const u8 _binary_user_hello_start[];
"""
        self.assertEqual(sorted(source_names(Path("sample.hpp"), source)),
                         [(3, "bad"), (4, "First"), (4, "Second"), (5, "ops"), (8, "label")])

    def test_shared_and_build_constants(self):
        examples = {
            "start.S": ("#define CALL(x) x\n#define LIMIT 64\n.equ STACK, 4096", [(2, "LIMIT"), (3, "STACK")]),
            "kernel.ld": ("BASE = 42;\n__kernel_end = .;", [(1, "BASE")]),
            "Makefile": ("MEM ?= 4G\nCXXFLAGS += -DOLD_FLAG=1", [(2, "OLD_FLAG")]),
            "config.py": ("LEFT, RIGHT = 1, 2\ndef f():\n    value = 3", [(1, "LEFT"), (1, "RIGHT")]),
        }
        for file, (source, expected) in examples.items():
            with self.subTest(file=file):
                self.assertEqual(list(source_names(Path(file), source)), expected)


class TestRunner(unittest.TestCase):
    def test_timeout_changes_at_device_boundaries(self):
        for lesson, expected_sec in ((2, 10), (3, 15), (6, 15), (7, 20)):
            with self.subTest(lesson=lesson):
                self.assertEqual(runner.default_timeout_sec(lesson), expected_sec)

    def test_memory_argument(self):
        for memory in ("", "128M", "8G"):
            with self.subTest(memory=memory), patch.dict(os.environ, MEM=memory):
                command = runner.qemu_command("kernel.elf", "test.img")
                self.assertEqual(command[command.index("-m") + 1], memory or "4G")

    def setUp(self):
        self.output = io.StringIO()
        capture = redirect_stdout(self.output)
        capture.__enter__()
        self.addCleanup(capture.__exit__, None, None, None)

    def test_same_second_lesson_switch(self):
        # 两个分支的 lesson.py 字节数相同，Git 也可能在同一秒更新文件。
        with tempfile.TemporaryDirectory() as tmp:
            profile = Path(tmp) / "lesson.py"
            for number in (0, 1):
                profile.write_text(
                    f"MNOS_TEST_COURSE_LESSON_ID = {number}\nMNOS_TEST_COURSE_EXTRA_CHECKS = ()\n"
                )
                os.utime(profile, (1_700_000_000, 1_700_000_000))
                if number == 0:
                    py_compile.compile(str(profile), doraise=True,
                                       invalidation_mode=py_compile.PycInvalidationMode.TIMESTAMP)
            self.assertEqual(runner.load_lesson(profile), (1, ()))

    def test_literal_regex_and_missing_output(self):
        checks = [("[ok]", "literal"), (re.compile(r"ticks=\d+"), "regex")]
        self.assertTrue(runner.verify("[ok] ticks=5", checks))
        self.assertFalse(runner.verify("ok ticks=5", checks))
        self.assertFalse(runner.verify("[ok] ticks=?", checks))
        self.assertFalse(runner.verify("[ok] ticks=5 [KERNEL PANIC]", checks))

    @patch("qemu_test.subprocess.run")
    def test_nonzero_exit_overrides_success_message(self, command):
        command.return_value = subprocess.CompletedProcess([], 1, b"OK")
        self.assertFalse(runner.boot(["qemu"], 1, [("OK", "boot")]))

    @patch("qemu_test.subprocess.run")
    def test_timeout_keeps_partial_serial_log(self, command):
        command.side_effect = subprocess.TimeoutExpired([], 1, output=b"booting")
        self.assertFalse(runner.boot(["qemu"], 1, []))
        self.assertIn("booting", self.output.getvalue())

    @patch("qemu_test.MNOS_TEST_COURSE_LESSON_ID", 6)
    @patch("qemu_test.import_module")
    @patch("qemu_test.subprocess.run")
    def test_reboot_shares_one_temporary_disk(self, command, load):
        load.return_value = SimpleNamespace(
            MNOS_TEST_PHASE_BOOT_CHECKS=[("write", "boot 1")],
            MNOS_TEST_PHASE_REBOOT_CHECKS=[("read", "boot 2")],
        )
        disks = []

        def fake_boot(args, **kwargs):
            drive = args[args.index("-drive") + 1]
            disk = Path(drive.split(",")[0].removeprefix("file="))
            self.assertTrue(disk.is_file())
            disks.append(disk)
            if len(disks) == 1:
                self.assertEqual(disk.stat().st_size, 4 * 1024 * 1024)
                disk.write_bytes(b"read")
                return subprocess.CompletedProcess(args, 0, b"write")
            return subprocess.CompletedProcess(args, 0, disk.read_bytes())

        command.side_effect = fake_boot
        self.assertTrue(runner.run("kernel.elf", 1, [6]))
        self.assertEqual(len(disks), 2)
        self.assertEqual(disks[0], disks[1])
        self.assertFalse(disks[0].exists())

    @patch("qemu_test.MNOS_TEST_COURSE_LESSON_ID", 7)
    def test_devices_match_kernel_even_for_early_phases(self):
        command = runner.qemu_command("kernel.elf", "test.img")
        self.assertEqual(command[command.index("-smp") + 1], "4")
        self.assertIn("-netdev", command)
        self.assertIn("-drive", command)

    def test_backtrace_uses_half_open_text_range(self):
        from test_phase1 import frame_in_text

        text = "  .text   : 0xffffffc080200000 .. 0xffffffc080211000\n"
        self.assertTrue(frame_in_text(0, text + "  #0: ra=0xffffffc080200000 fp=0xffffffc080219000"))
        self.assertTrue(frame_in_text(0, text + "  #0: ra=0xffffffc080210b3e fp=0xffffffc080219000"))
        self.assertFalse(frame_in_text(0, text + "  #0: ra=0xffffffc080211000 fp=0xffffffc080219000"))
        self.assertFalse(frame_in_text(0, text + "  #0: ra=0xffffffc0801ffffe fp=0xffffffc080219000"))

    def test_backtrace_rejects_low_alias(self):
        from test_phase1 import frame_in_text

        high = "  .text   : 0xffffffc080200000 .. 0xffffffc080211000\n"
        low = "  .text   : 0x0000000080200000 .. 0x0000000080211000\n"
        low_frame = "  #0: ra=0x0000000080201234 fp=0x0000000080219000"
        self.assertFalse(frame_in_text(0, high + low_frame))
        self.assertFalse(frame_in_text(0, low + low_frame))

    @patch.dict(os.environ, MEM="4G", SPARSE_RAM="1")
    def test_sparse_memory_matches_machine(self):
        command = runner.qemu_command("kernel.elf", "test.img")
        self.assertEqual(command[command.index("-machine") + 1], "virt,memory-backend=ram")
        self.assertIn("memory-backend-ram,id=ram,size=4G,reserve=off", command)

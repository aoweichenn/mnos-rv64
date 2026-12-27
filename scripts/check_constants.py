#!/usr/bin/env python3
"""检查课程代码中的具名常量。只读源码，不导入或执行被检查的脚本。"""

import ast
import re
import sys
from pathlib import Path

MNOS_TEST_CONSTANT_NAME_PATTERN = re.compile(r"MNOS_[A-Z][A-Z0-9]*(?:_[A-Z0-9]+){3,}")
MNOS_TEST_CONSTANT_INTEGER_PATTERN = re.compile(
    r"\b(?:0[xX][0-9a-fA-F']+|0[bB][01']+|[0-9][0-9']*)[uUlL]*\b"
)


def python_names(source):
    for statement in ast.parse(source).body:
        if isinstance(statement, ast.Assign):
            targets = statement.targets
        elif isinstance(statement, ast.AnnAssign):
            targets = [statement.target]
        else:
            continue
        for target in targets:
            for node in ast.walk(target):
                if isinstance(node, ast.Name) and isinstance(node.ctx, ast.Store) and not node.id.startswith("__"):
                    yield node.lineno, node.id


def mask(match):
    return " " + "\n" * match[0].count("\n")


def code_only(source):
    # 屏蔽注释、字符串和字符，保留行号。数字分隔符（如 10'000）不属于字符字面量。
    ignored = r"""//[^\n]*|/\*.*?\*/|"(?:[^"\\]|\\.)*"|(?<!\w)'(?:[^'\\\n]|\\.)*'"""
    return re.sub(ignored, mask, source, flags=re.S)


def magic_numbers(path, source):
    """检查执行代码中的整数，包括 const 局部变量和汇编操作数。"""
    if path.suffix == ".py":
        for statement in ast.parse(source).body:
            # 模块级常量另查命名。单元测试的输入和独立期望值可以直接写出。
            if isinstance(statement, (ast.Assign, ast.AnnAssign)):
                continue
            if isinstance(statement, ast.ClassDef) and any(
                ast.unparse(base) == "unittest.TestCase" for base in statement.bases
            ):
                continue
            for node in ast.walk(statement):
                if isinstance(node, ast.Constant) and type(node.value) is int and node.value not in (0, 1):
                    yield node.lineno, str(node.value)
        return
    if path.suffix not in {".cpp", ".hpp", ".S", ".ld"}:
        return
    code = code_only(source)
    # 只放行具名常量的初始化式。宏参数、普通函数体和 static_assert 仍要检查。
    code = re.sub(r"^[ \t]*#\s*define[ \t]+MNOS_\w+[ \t]+(?:[^\n]*\\\n)*[^\n]*", mask, code, flags=re.M)
    if path.suffix == ".S":
        code = re.sub(r"^[ \t]*\.equ\s+MNOS_\w+\s*,[^\n]*", mask, code, flags=re.M)
    elif path.suffix == ".ld":
        code = re.sub(r"^[ \t]*MNOS_\w+\s*=[^;]+;", mask, code, flags=re.M)
    else:
        code = re.sub(r"\b(?:constexpr|const)\s+[\w:<> \t*]+\s+MNOS_\w+\s*(?:\[[^\]]*\]\s*)?[={][^;]+;", mask, code)
        # 枚举成员的命名由 source_names 逐个检查。
        code = re.sub(r"\benum\b[^;{}]*\{[^{}]*\}", mask, code)
        # GCC format 属性中的数字是形参序号。
        code = re.sub(r"\bformat\(\s*printf\s*,\s*\d+\s*,\s*\d+\s*\)", mask, code)
    for line, text in enumerate(code.splitlines(), 1):
        for number in MNOS_TEST_CONSTANT_INTEGER_PATTERN.findall(text):
            if number.rstrip("uUlL") not in {"0", "1"}:
                yield line, number


def source_names(path, source):
    if path.suffix == ".py":
        yield from python_names(source)
        return
    code = code_only(source)
    # 用户程序镜像由汇编导出，其起止地址由链接器决定。
    code = re.sub(r"\bextern +const +\w+ +_binary_\w+\[\];", "", code)
    patterns = [r"^\s*#\s*define\s+(\w+)\b(?!\()"]
    if path.name == "Makefile":
        patterns = [r"(?:^|\s)-D(\w+)"]
    elif path.suffix == ".S":
        patterns.append(r"^\s*\.equ\s+(\w+)")
    elif path.suffix == ".ld":
        # 双下划线标记链接器导出的段边界和入口符号。
        patterns.append(r"^\s*(?!__)([A-Za-z_]\w*)\s*=")
    else:
        # 匹配本项目的单声明写法。跳过 constexpr 函数、构造器及普通只读局部变量。
        patterns.append(
            r"(?:\bconstexpr\s+|^\s*static\s+const\s+|^(?:extern\s+|inline\s+)?const\s+)"
            r"[\w:<> \t\n*]+?[\s*](\w+)\s*(?=[=;{\[])"
        )
        for enum in re.finditer(r"\benum\b[^;{}]*\{([^{}]*)\}", code):
            for item in re.finditer(r"(?:^|,)\s*(\w+)", enum[1]):
                yield code.count("\n", 0, enum.start(1) + item.start(1)) + 1, item[1]
    for pattern in patterns:
        for match in re.finditer(pattern, code, re.M):
            yield code.count("\n", 0, match.start(1)) + 1, match[1]


def main():
    paths = [Path("Makefile"), *Path("scripts").rglob("*.py")]
    for root in ("kernel", "shared", "user"):
        paths.extend(p for p in Path(root).rglob("*") if p.suffix in {".hpp", ".cpp", ".S", ".ld"})
    errors = 0
    for path in sorted(paths):
        source = path.read_text(encoding="utf-8")
        for line, name in source_names(path, source):
            if not MNOS_TEST_CONSTANT_NAME_PATTERN.fullmatch(name):
                print(f"{path}:{line}: {name} 应按 MNOS_模块_特性_功能_用途 全大写命名", file=sys.stderr)
                errors += 1
        for line, number in magic_numbers(path, source):
            print(f"{path}:{line}: 魔法数字 {number}，请使用具名常量或从类型和布局推导", file=sys.stderr)
            errors += 1
    if errors:
        return 1
    print("[OK] 常量名符合 MNOS_模块_特性_功能_用途")
    print("[OK] 内核和 Python 脚本的整数常量检查通过")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

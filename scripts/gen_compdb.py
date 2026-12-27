#!/usr/bin/env python3
"""使用 Makefile 传入的实际编译参数为 clangd 和 VS Code 生成编译数据库。"""

import json
import shlex
import sys
from pathlib import Path

MNOS_TEST_COMPDB_INDENT_SPACES = 2


def main():
    compiler, kernel_flags, user_flags, *sources = sys.argv[1:]
    # 新课的实现可能还不能链接，编辑器仍需按内核的目标架构和头文件路径解析。
    drafts = {str(path) for path in Path("kernel/src").rglob("*.cpp") if path.is_file()}
    sources.extend(sorted(drafts.difference(sources)))
    entries = []
    for source in sources:
        path = Path(source).resolve(strict=True)
        flags = user_flags if source.startswith("user/") else kernel_flags
        args = [flag for flag in shlex.split(flags) if flag not in {"-MMD", "-MP"}]
        entries.append({
            "directory": str(Path.cwd()),
            "file": str(path),
            "arguments": [compiler, *args, "-c", str(path)],
        })
    Path("compile_commands.json").write_text(json.dumps(entries, indent=MNOS_TEST_COMPDB_INDENT_SPACES) + "\n")
    print(f"[IDE] compile_commands.json ({len(entries)} files)")


if __name__ == "__main__":
    main()

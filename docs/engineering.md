# 从第 00 课开始的工程约定

## 先跟一条调用链

从 [entry.S](../kernel/src/arch/riscv64/boot/entry.S) 找到 `call kmain`，再去 [kmain.cpp](../kernel/src/init/kmain.cpp) 找 `arch::init_percpu`。
按住 Ctrl 点击函数名，可以看到 [percpu.hpp](../kernel/include/arch/percpu.hpp) 里的声明。它告诉调用者要提供哪些参数、返回值可以用多久。
实际写 `tp` 的代码在 [percpu.cpp](../kernel/src/arch/riscv64/percpu.cpp)，每个核对应的数组也只在这个文件中可见。

[arch/config.hpp](../kernel/include/arch/config.hpp) 里的 `MNOS_ARCH_SMP_HART_LIMIT` 同时决定启动栈的份数和数组长度。汇编文件扩展名是大写 `.S`，编译器先运行预处理器，可以读这个宏。`__ASSEMBLER__` 让汇编器跳过后面的 C++ 声明。

## 常量怎么命名

项目自定义的常量一律全大写，依次写 **项目名、模块名、特性名、功能名、用途**，用下划线分隔。复合词可以占多段。

例如 [mm/page.hpp](../kernel/include/mm/page.hpp) 里的 `MNOS_MM_PAGE_SIZE_BYTES` 可以这样读。

| 项目名 | 模块名 | 特性名 | 功能名 | 用途 |
| --- | --- | --- | --- | --- |
| `MNOS` | `MM` 内存管理 | `PAGE` 内存页 | `SIZE` 页大小 | `BYTES` 按字节计 |
| `MNOS` | `ARCH` 体系结构 | `SMP` 多核 | `CPU` 处理器 | `LIMIT` 数量上限 |
| `MNOS` | `DRIVERS` 驱动 | `UART` 串口 | `LSR` 线路状态寄存器 | `OFFSET` 寄存器偏移 |

用途优先写清单位或含义。例如 `BITS` 表示位数，`MASK` 表示位掩码，`EID` 表示 SBI 扩展编号。
同一个约定只在一处维护。汇编和 C++ 共用 `MNOS_ARCH_SMP_HART_LIMIT`，C++ 用带类型的 `arch::MNOS_ARCH_SMP_CPU_LIMIT` 引用它。

规则覆盖 `constexpr` 变量、枚举值、全局只读表、对象式宏、汇编 `.equ`、链接脚本中的数值常量和 Python 脚本的模块常量。
`constexpr` 函数和普通只读局部变量仍用 `snake_case`。工具链符号和 `MEM`、`SMP` 等命令参数保留原名。

`make check-constants` 检查项目名前缀、大写形式和至少五段非空字段。它按课程现有的声明写法扫描源码，每行只声明一个常量。
每段的含义由代码审查确认。`make test-all` 已包含这项检查。

## 禁止魔法数字

凡是表达硬件约定、协议编号、内存布局、容量、超时或验收条件的数字，都要能从类型推导或定义为具名常量。即使值为 `0` 或 `1`，只要代表特定含义，也要命名。例如 PLIC 没有待领取的中断时返回 `MNOS_DRIVERS_PLIC_NO_IRQ`。

| 需要表达的含义 | 写法 |
| --- | --- |
| 每个 hart 的启动栈大小 | 在 [config.hpp](../kernel/include/arch/config.hpp) 定义 `MNOS_ARCH_BOOT_STACK_BYTES`，预留、回溯、日志共用 |
| 汇编与 C++ 共用的陷入帧布局 | 在 [trap.hpp](../kernel/include/arch/trap.hpp) 按寄存器宽度推导偏移，用 `offsetof` 和 `sizeof` 在编译期对照 |
| 回溯读取的旧帧指针和返回地址 | 用 [FrameRecord](../kernel/src/lib/panic.cpp) 的字段、`sizeof` 和 `alignof` 描述布局 |
| 自检要求和定时器日志上限 | `MNOS_INIT_TIMER_MIN_TICKS` 与 `MNOS_ARCH_TIMER_LOG_TICK_LIMIT` 可以独立调整 |
| 定时器等待时间 | 用 `MNOS_INIT_TIMER_TIMEOUT_MS` 表示毫秒，结合时基换算成计数，避免在调用处写除数 |

`make check-constants` 扫描 C++、汇编、链接脚本及 Python 中的整数字面量。清零、计数递增等通用运算可以直接写十进制 `0`、`1`。寄存器名称、格式串、编译器格式属性的形参序号和单元测试的输入与期望值保留原意。Python 模块级常量另查命名。

这项检查按项目的源码写法工作，无法判断两个相同的值是否表达同一约定。提交前再运行 `make tidy`，由 Clang 分析 C++ 表达式。修改汇编布局后运行 `make dump`，在 `build/kernel.asm` 中查看展开后的 `kernel_trap_entry`。

## 条件与字符串处理

### 第 02 课 DTB 解析的教训

把偏移检查、字符串检查、属性长度检查和 `tree.property()` 塞进同一个 `if`，读者很难看出哪一步会改变状态。
写代码和教学示例时，先用一句话说明函数职责，再按下面的顺序检查：

1. **一个条件表达一个意图，最多两个逻辑子句。** `start == 0 && size == 0` 共同识别一个结束标记，可以保留。
   独立的失败原因用卫语句分别返回。复杂规则提取具名谓词，避免把长表达式原样搬给布尔变量。
2. **先验证，再操作。** 先确认 `offset < strings_size`，再计算 `strings + offset`，在剩余范围内找终止符。
   拆分短路表达式时，不能提前求值依赖前置检查的部分。验证通过后，单独调用 `tree.property()` 并处理失败。
   同理，先处理空区间，再调用 `map.add()`，避免 `return start >= end || map.add(start, end);` 隐藏写操作。
3. **让调用者看清流程。** 高层函数按步骤组织解析，底层函数负责解码和校验。互斥的节点类型用枚举表达。
   移植参考实现时也要复查这些约定。保持行为的重构与修正匹配规则等行为变更分开进行。

### 按数据含义选择长度和比较方式

| 场景 | 选择与理由 |
| --- | --- |
| 已确认以 `\0` 结尾的普通 C 字符串 | 优先用 `strlen`，结果不含终止符。`sizeof(ptr)` 得到指针本身的大小。 |
| 外部缓冲区或协议字段 | 先验证偏移和剩余长度。按有效字节数解释数据，按对齐后的长度移动游标。未确认范围内有终止符前禁止调用 `strlen`。 |
| 协议要求包含终止符 | 例如 DTB 的 `device_type` 精确匹配 `cpu` 时，校验长度并比较包含终止符的 `sizeof("cpu")` 个字节。 |
| 编译期需要字面量去掉末尾终止符后的字节数 | 可用 `sizeof("…") - 1`，在命名或注释中说明理由。该写法不能推算任意数组的实际字符串长度。 |

前缀匹配和完整匹配使用语义清楚的接口，重复的字面量及长度计算集中维护。`memory@` 用于前缀匹配；
判断 `status` 是否等于 `disabled` 时，要排除 `disabled-test`、截断值和缺少终止符的输入。
修改匹配逻辑时为这些情况补回归测试。没有测量依据，不以性能为由牺牲可读性。

## 加一个模块时怎么放

| 文件 | 负责的内容 |
| --- | --- |
| `kernel/include/drivers/uart.hpp` | 调用串口所需的函数声明和类型 |
| `kernel/src/drivers/uart.cpp` | 寄存器偏移、MMIO 地址、函数体和模块私有状态 |
| `kernel/include/lib/types.hpp` | 基础类型别名，例如 `u64`、`usize` |
| `kernel/include/lib/endian.hpp` | 编译期也能使用的字节反转函数 |
| `kernel/include/mm/page.hpp` | 页大小与页移位数 |
| `kernel/src/arch/riscv64/kernel.ld` | 链接地址、段顺序和链接符号 |

1. 先在 `kernel/include/<模块>/` 写出需要公开的最小接口。头文件要自行包含用到的类型，说明前置条件、所有权、失败语义和并发约束。
2. 在 `kernel/src/<模块>/` 写实现。只供本文件使用的常量、变量和辅助函数放进匿名命名空间。模板、常量表达式和需要内联的寄存器操作可以留在头文件。
3. 用 `#include <drivers/uart.hpp>` 引用。编译选项 `-Ikernel/include` 中的 `-I` 指定搜索根，因此别把 `kernel/include` 再写进 `#include`。
4. 把新 `.cpp` 加到 Makefile 的 `CXX_SRCS`。`-MMD` 让编译器记录源文件依赖的项目头文件，`-MP` 给这些头文件生成空目标。修改头文件后直接运行 `make` 即可。
5. 如果新增模块，在 `.cpp-layers` 声明依赖层级。数值较小的层不能包含较高层的接口。同层也不允许形成头文件循环。检查覆盖源码包含关系，无法证明运行时调用链无环。
6. 为新增行为补上测试。修复故障时先复现，再修改，最后跑全套回归。用单独的提交保存只改格式的变动。

## 在编辑器里补全函数

新建 `.cpp`、切课或改编译参数后，运行 `make compdb`。它为 `kernel/src/` 下所有 `.cpp` 生成 RV64 编译命令，包括还没写完的文件。只有列入 `CXX_SRCS` 的文件才参与内核构建。

在 VS Code 中使用 clangd 时，关闭微软 C/C++ 扩展的 IntelliSense，避免两套补全和诊断同时出现。
实现文件要包含声明所在的头文件，并在对应命名空间里写定义。
在 clangd 配置的 `Completion` 下设置 `ArgumentLists: Delimiters`，调用时就只插入括号。按返回类型区分定义与调用需要编辑器额外支持。

SBI 调用用 `register` 和 `asm` 指定 RISC-V 参数寄存器。内核的 `-Wno-register` 同时传给编译器和编译数据库，其他告警仍然生效。

## 如何验收

需要 GNU Make、支持 RISC-V 的 Clang/LLD、LLVM 工具、Python 3.9 及以上和带 OpenSBI 的 `qemu-system-riscv64`。测试只用 Python 标准库。若 LLVM 装在其他位置，可传 `make LLVM_BIN=/实际路径/bin test-all`。

| 命令 | 用途 |
| --- | --- |
| `make -j4 build` | 最多并发 4 个构建任务。生成带符号的 `build/kernel.elf` 和裸镜像 `build/kernel.bin` |
| `make compdb` | 按实际编译参数生成编辑器使用的 `compile_commands.json`。切课或改编译参数后重新生成 |
| `make run` | 默认用 1 个 hart、4 GiB RAM 启动 QEMU，直接观察串口，内核自检后自动关机 |
| `make test` 或 `make test-p1` | 检查陷入入口、断点、定时器、前三帧的返回地址和关机，共 7 项 |
| `make test-p0` | 单独检查第零阶段的 7 项启动日志 |
| `make test-host` | 模拟超时、错误退出和磁盘重启等情形，无需启动虚拟机 |
| `make check-layers` | 检查越层包含、私有路径与循环引用 |
| `make check-headers` | 对每个公开头文件单独做语法检查。`-fsyntax-only` 不生成目标文件 |
| `make check-format` | 以 `.clang-format` 为准检查格式，不修改文件 |
| `make tidy` | 用 `.clang-tidy` 中的静态分析规则检查当前编译单元。驱动里的固定 MMIO 和教学用故障注入等特殊访问在对应代码行标注原因 |
| `make test-all` | 检查分层、头文件和常量，运行宿主机测试，生成编译数据库，再从一次启动中检查第 00、01 课共 14 项。格式与静态分析另用 `make check-format tidy` |
| `make debug` | QEMU 以 `-S` 暂停在第一条指令前，`-gdb tcp::1234` 开放调试端口 |
| `make dump` | 把带源码和符号的反汇编写入 `build/kernel.asm` |

`python3 scripts/test_phase0.py build/kernel.elf` 可以直接复查已有镜像。唯一的位置参数是内核路径。
`QEMU` 可指定模拟器程序，`TIMEOUT_SEC` 控制每次自动启动的超时秒数。失败时先读串口末尾，再看缺少的断言。
每次测试都要求 QEMU 正常退出。即使之前已打印成功标记，内核崩溃或超时也会导致失败。

`make test-p0` 和 `make test-p1` 启动同一份内核，只改变 Python 检查的项目。串口中的 `8 harts x 16 KiB` 是预留启动栈的容量。默认 QEMU 只启动一个 hart。第 01 课会初始化 PLIC，默认自检不注入串口外部中断。

## 用 GDB 观察两次陷入

两个终端都进入本仓库根目录。终端一执行 `make debug`，QEMU 会停在启动前等待连接。终端二执行 `gdb -q build/kernel.elf`，其中 `-q` 隐藏欢迎信息。在 GDB 里逐条执行下面的命令。

```gdb
target remote localhost:1234
tbreak *trap_dispatch
continue
info registers stvec satp scause sepc
x/2i $sepc
set $tf = ('arch::trap::TrapFrame' *)$a0
tbreak *$ra
continue
p/x $tf->sepc
info registers sepc
tbreak *trap_dispatch
continue
info registers scause sepc sip
detach
quit
```

1. `tbreak` 是一次性断点。`*trap_dispatch` 精确停在函数第一条指令，此时 `a0` 仍指向汇编保存的陷入帧。`scause = 3` 表示断点异常。`x/2i` 从 `sepc` 开始反汇编两条指令，下一条的地址就是本次期望的返回地址。
2. `set` 把陷入帧地址保存在 GDB 变量里。`*$ra` 指向汇编里 `call trap_dispatch` 之后的指令。停在这里时，`p/x` 以十六进制打印已修改的帧内 `sepc`，硬件 `sepc` 仍指向断点。接下来汇编才会执行 `csrw sepc, t0`。
3. 再次停在 `trap_dispatch` 时，`scause = 0x8000000000000005` 表示 S 模式定时器中断。这里保留被打断的执行位置。`detach` 让 QEMU 继续，`quit` 退出 GDB。若改用 `make debug GDB_PORT=2345`，连接命令也要改为 `target remote localhost:2345`。

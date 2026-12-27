# mnos · 第 01 课

这里保留自己的手写 RV64 内核。参考项目在旁边的 `minios`，当前对应 `course/lesson-01`。串口保留参考实现的 `[minios]` 前缀。

在本仓库根目录执行下面两条命令。每条命令都会按需编译和启动 QEMU。

```sh
make run
make test-all
```

第一次启动时看串口。找到 `[phase1]`，依次查看陷入入口、一次断点异常、至少五次定时器中断和三层以上的栈回溯。内核自检完成后会通过 OpenSBI 关机，终端回到命令行。第二次启动由 Python 检查第 00、01 课的串口输出和 QEMU 退出状态。

从 [kmain.cpp](kernel/src/init/kmain.cpp) 的 `run_phase1_selftest()` 开始读。执行 `ebreak` 后，CPU 进入 [trap_entry.S](kernel/src/arch/riscv64/trap/trap_entry.S) 保存现场，[trap.cpp](kernel/src/arch/riscv64/trap/trap.cpp) 的 `trap_dispatch()` 更新返回地址。定时器也从这个入口进来，交给 [timer.cpp](kernel/src/arch/riscv64/trap/timer.cpp) 的 `on_tick()` 处理。最后看 [panic.cpp](kernel/src/lib/panic.cpp) 的 `dump_stack()` 如何沿帧指针回溯。

[工程指南](docs/engineering.md) 说明头文件和实现如何配对、如何添加模块、[如何观察两次陷入](docs/engineering.md#用-gdb-观察两次陷入)以及怎样读测试结果。

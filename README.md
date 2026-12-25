# mnos · 第 00 课

这里保留自己的手写内核。参考项目在旁边的 `minios`，当前对应 `course/lesson-00`。

从 [entry.S](kernel/src/arch/riscv64/boot/entry.S) 读到 [kmain.cpp](kernel/src/init/kmain.cpp)。先运行 `make test` 检查启动，再运行 `make test-all` 做完整回归。修改源文件后再执行同一条命令就会增量编译。

[工程指南](docs/engineering.md) 说明头文件和实现如何配对、如何添加模块、如何调试以及怎样读测试结果。

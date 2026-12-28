#pragma once

// Sv39 高半区的前 128GiB 留给直接映射。启动汇编和 C++ 共用这两个值
#define MNOS_ARCH_DIRECT_VIRTUAL_BASE 0xffffffc000000000
#define MNOS_ARCH_DIRECT_SIZE_GIB 128

#ifndef __ASSEMBLER__
#include <lib/types.hpp>
namespace arch {
constexpr vaddr_t MNOS_ARCH_DIRECT_MAP_BASE = MNOS_ARCH_DIRECT_VIRTUAL_BASE;
constexpr usize MNOS_ARCH_DIRECT_GIB_SHIFT_BITS = 30;
constexpr paddr_t MNOS_ARCH_DIRECT_PHYSICAL_LIMIT = static_cast<paddr_t>(MNOS_ARCH_DIRECT_SIZE_GIB)
                                                    << MNOS_ARCH_DIRECT_GIB_SHIFT_BITS;

// 只做地址计算。调用者保证物理区间存在、已经映射，而且有访问改地址的权限
constexpr vaddr_t direct_address(paddr_t pa) {
    return MNOS_ARCH_DIRECT_MAP_BASE + pa;
}

// Buddy 用物理地址 0 表示分配失败，转换后保留空指针语义
template<typename T>
T* direct_ptr(paddr_t pa) {
    return pa == 0 ? nullptr : reinterpret_cast<T*>(direct_address(pa));
}

// 仅用于内核镜像和直接映射的 RAM，禁止传入用户指针或者临时映射
template<typename T>
paddr_t physical_address(T* ptr) {
    return ptr == nullptr ? 0 : reinterpret_cast<vaddr_t>(ptr) - MNOS_ARCH_DIRECT_MAP_BASE;
}
}  // namespace arch
#endif
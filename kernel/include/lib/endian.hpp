#pragma once

#include <lib/types.hpp>

namespace lib {
// 两端的字节移到相反一端，中间的两个字节各移动一个字节。
constexpr u32 bswap32(u32 v) {
    constexpr u32 MNOS_LIB_ENDIAN_INNER_SHIFT = __CHAR_BIT__;
    constexpr u32 MNOS_LIB_ENDIAN_OUTER_SHIFT = (sizeof(u32) - 1) * __CHAR_BIT__;
    constexpr u32 MNOS_LIB_ENDIAN_SECOND_MASK = static_cast<u32>(UINT8_MAX) << MNOS_LIB_ENDIAN_INNER_SHIFT;
    constexpr u32 MNOS_LIB_ENDIAN_THIRD_MASK = MNOS_LIB_ENDIAN_SECOND_MASK << MNOS_LIB_ENDIAN_INNER_SHIFT;
    return (v << MNOS_LIB_ENDIAN_OUTER_SHIFT) | ((v & MNOS_LIB_ENDIAN_SECOND_MASK) << MNOS_LIB_ENDIAN_INNER_SHIFT) |
           ((v & MNOS_LIB_ENDIAN_THIRD_MASK) >> MNOS_LIB_ENDIAN_INNER_SHIFT) | (v >> MNOS_LIB_ENDIAN_OUTER_SHIFT);
}
}  // namespace lib

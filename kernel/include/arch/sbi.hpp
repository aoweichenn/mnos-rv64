#pragma once

#include <lib/types.hpp>

namespace sbi {
struct Ret {
    i64 error;
    i64 value;
};

constexpr i64 MNOS_ARCH_SBI_SUCCESS_CODE = 0;
constexpr i64 MNOS_ARCH_SBI_FAILED_CODE = -1;
constexpr i64 MNOS_ARCH_SBI_NOT_SUPPORTED_CODE = -2;
constexpr i64 MNOS_ARCH_SBI_INVALID_PARAM_CODE = -3;
constexpr i64 MNOS_ARCH_SBI_DENIED_CODE = -4;
constexpr i64 MNOS_ARCH_SBI_INVALID_ADDRESS_CODE = -5;
constexpr i64 MNOS_ARCH_SBI_ALREADY_AVAILABLE_CODE = -6;
constexpr i64 MNOS_ARCH_SBI_ALREADY_STARTED_CODE = -7;
constexpr i64 MNOS_ARCH_SBI_ALREADY_STOPPED_CODE = -8;

constexpr u64 MNOS_ARCH_SBI_BASE_EID = 0x10;
constexpr u64 MNOS_ARCH_SBI_TIME_EID = 0x54494D45;
constexpr u64 MNOS_ARCH_SBI_IPI_EID = 0x00735049;
constexpr u64 MNOS_ARCH_SBI_RFNC_EID = 0x52464E43;
constexpr u64 MNOS_ARCH_SBI_HSM_EID = 0x0048534D;
constexpr u64 MNOS_ARCH_SBI_SRST_EID = 0x53525354;

constexpr u64 MNOS_ARCH_SBI_GET_SPEC_VERSION_FID = 0;
constexpr u64 MNOS_ARCH_SBI_GET_IMPL_ID_FID = 1;
constexpr u64 MNOS_ARCH_SBI_GET_IMPL_VERSION_FID = 2;
constexpr u64 MNOS_ARCH_SBI_PROBE_EXTENSION_FID = 3;
constexpr u64 MNOS_ARCH_SBI_SET_TIMER_FID = 0;
constexpr u64 MNOS_ARCH_SBI_SYSTEM_RESET_FID = 0;

constexpr u64 MNOS_ARCH_SBI_SPEC_MAJOR_SHIFT = 24;
constexpr u64 MNOS_ARCH_SBI_SPEC_MAJOR_MASK = 0x7F;
constexpr u64 MNOS_ARCH_SBI_SPEC_MINOR_MASK = (1ULL << MNOS_ARCH_SBI_SPEC_MAJOR_SHIFT) - 1;

constexpr u64 MNOS_ARCH_SBI_SHUTDOWN_TYPE = 0;
constexpr u64 MNOS_ARCH_SBI_COLD_REBOOT_TYPE = 1;
constexpr u64 MNOS_ARCH_SBI_WARM_REBOOT_TYPE = 2;
constexpr u64 MNOS_ARCH_SBI_NONE_REASON = 0;
constexpr u64 MNOS_ARCH_SBI_SYSFAIL_REASON = 1;

Ret call(u64 eid, u64 fid, u64 a0 = 0, u64 a1 = 0, u64 a2 = 0, u64 a3 = 0, u64 a4 = 0, u64 a5 = 0);
u64 get_spec_version();
u64 get_impl_id();
const char* impl_name(u64 impl_id);
bool probe_extension(u64 eid);

// 设置下一次定时器中断的绝对到期时间
Ret set_timer(u64 stime_value);

[[noreturn]] void shutdown(bool system_failure = false);
[[noreturn]] void reboot();
}  // namespace sbi

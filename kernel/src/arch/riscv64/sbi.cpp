#include <arch/csr.hpp>
#include <arch/sbi.hpp>

namespace sbi {
namespace {
constexpr u64 MNOS_ARCH_SBI_SPEC_UNKNOWN_VERSION = 0;
constexpr i64 MNOS_ARCH_SBI_PROBE_ABSENT_VALUE = 0;
constexpr u64 MNOS_ARCH_SBI_IMPL_BBL_ID = 0;
constexpr u64 MNOS_ARCH_SBI_IMPL_OPENSBI_ID = 1;
constexpr u64 MNOS_ARCH_SBI_IMPL_XVISOR_ID = 2;
constexpr u64 MNOS_ARCH_SBI_IMPL_KVM_ID = 3;
constexpr u64 MNOS_ARCH_SBI_IMPL_RUSTSBI_ID = 4;
constexpr u64 MNOS_ARCH_SBI_IMPL_DIOSIX_ID = 5;
constexpr u64 MNOS_ARCH_SBI_IMPL_COFFER_ID = 6;
constexpr u64 MNOS_ARCH_SBI_IMPL_UNKNOWN_ID = ~0ULL;
constexpr u64 MNOS_ARCH_SBI_LEGACY_SHUTDOWN_EID = 0x08;
constexpr u64 MNOS_ARCH_SBI_LEGACY_UNUSED_FID = 0;
}  // namespace

Ret call(u64 eid, u64 fid, u64 arg0, u64 arg1, u64 arg2, u64 arg3, u64 arg4, u64 arg5) {
    register u64 a0 asm("a0") = arg0;
    register u64 a1 asm("a1") = arg1;
    register u64 a2 asm("a2") = arg2;
    register u64 a3 asm("a3") = arg3;
    register u64 a4 asm("a4") = arg4;
    register u64 a5 asm("a5") = arg5;
    register u64 a6 asm("a6") = fid;
    register u64 a7 asm("a7") = eid;

    asm volatile("ecall" : "+r"(a0), "+r"(a1) : "r"(a2), "r"(a3), "r"(a4), "r"(a5), "r"(a6), "r"(a7) : "memory");

    return Ret{static_cast<i64>(a0), static_cast<i64>(a1)};
}

u64 get_spec_version() {
    Ret ret = call(MNOS_ARCH_SBI_BASE_EID, MNOS_ARCH_SBI_GET_SPEC_VERSION_FID);
    return ret.error == MNOS_ARCH_SBI_SUCCESS_CODE ? static_cast<u64>(ret.value) : MNOS_ARCH_SBI_SPEC_UNKNOWN_VERSION;
}

u64 get_impl_id() {
    const auto ret = call(MNOS_ARCH_SBI_BASE_EID, MNOS_ARCH_SBI_GET_IMPL_ID_FID);
    return ret.error == MNOS_ARCH_SBI_SUCCESS_CODE ? static_cast<u64>(ret.value) : MNOS_ARCH_SBI_IMPL_UNKNOWN_ID;
}

const char* impl_name(u64 impl_id) {
    switch (impl_id) {
        case MNOS_ARCH_SBI_IMPL_BBL_ID: {
            return "Berkeley Boot Loader (BBL)";
        }
        case MNOS_ARCH_SBI_IMPL_OPENSBI_ID: {
            return "OpenSBI";
        }
        case MNOS_ARCH_SBI_IMPL_XVISOR_ID: {
            return "Xvisor";
        }
        case MNOS_ARCH_SBI_IMPL_KVM_ID: {
            return "KVM";
        }
        case MNOS_ARCH_SBI_IMPL_RUSTSBI_ID: {
            return "RustSBI";
        }
        case MNOS_ARCH_SBI_IMPL_DIOSIX_ID: {
            return "Diosix";
        }
        case MNOS_ARCH_SBI_IMPL_COFFER_ID: {
            return "Coffer";
        }
        default: {
            return "Unknown SBI";
        }
    }
}

bool probe_extension(u64 eid) {
    const auto ret = call(MNOS_ARCH_SBI_BASE_EID, MNOS_ARCH_SBI_PROBE_EXTENSION_FID, eid);
    return ret.error == MNOS_ARCH_SBI_SUCCESS_CODE && ret.value != MNOS_ARCH_SBI_PROBE_ABSENT_VALUE;
}

Ret set_timer(u64 stime_value) {
    return call(MNOS_ARCH_SBI_TIME_EID, MNOS_ARCH_SBI_SET_TIMER_FID, stime_value);
}

[[noreturn]] void shutdown(bool system_failure) {
    const auto reason = system_failure ? MNOS_ARCH_SBI_SYSFAIL_REASON : MNOS_ARCH_SBI_NONE_REASON;
    call(MNOS_ARCH_SBI_SRST_EID, MNOS_ARCH_SBI_SYSTEM_RESET_FID, MNOS_ARCH_SBI_SHUTDOWN_TYPE, reason);
    // 现代关机请求若返回，再尝试旧版的 SBI 关机接口
    call(MNOS_ARCH_SBI_LEGACY_SHUTDOWN_EID, MNOS_ARCH_SBI_LEGACY_UNUSED_FID);

    for (;;) {
        arch::wfi();
    }
}

[[noreturn]] void reboot() {
    call(MNOS_ARCH_SBI_SRST_EID, MNOS_ARCH_SBI_SYSTEM_RESET_FID, MNOS_ARCH_SBI_COLD_REBOOT_TYPE,
         MNOS_ARCH_SBI_NONE_REASON);

    for (;;) {
        arch::wfi();
    }
}
}  // namespace sbi

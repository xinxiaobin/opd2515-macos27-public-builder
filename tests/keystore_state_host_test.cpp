// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <cstdio>
#ifndef XNU_TARGET_OS_OSX
#define XNU_TARGET_OS_OSX 1
#endif
#include "../board/opd2515/package/Opd2515KeyStoreState.h"

static bool testCallDiagnostics() {
    opd2515_aks::CallDiagnostics trace = {};
    opd2515_aks::recordCall(trace, 17, 0);
    if (trace.calls != 1 || trace.failures != 0 ||
        trace.last != 0x0000001100000000ULL || trace.lastFailure != 0) return false;

    opd2515_aks::recordCall(trace, 31, static_cast<int32_t>(0xe00002c2));
    if (trace.calls != 2 || trace.failures != 1 ||
        trace.last != 0x0000001fe00002c2ULL ||
        trace.lastFailure != 0x0000001fe00002c2ULL) return false;

    opd2515_aks::recordCall(trace, 35, -1);
    return trace.calls == 3 && trace.failures == 2 &&
           trace.last == 0x00000023ffffffffULL &&
           trace.lastFailure == 0x00000023ffffffffULL;
}

int main() {
    // UniXNU/AppleKeyStoreState@22556aee: systemKeychain is -6 on macOS.
    // Preserve the pinned 309cf58 session boundary for every other handle.
    constexpr struct { int32_t handle; bool perUser; } cases[] = {
        {INT32_MIN, true}, {-501, true}, {-7, true}, {-6, !XNU_TARGET_OS_OSX},
        {-5, true}, {-4, true}, {-3, false}, {-2, false}, {-1, false},
        {0, false}, {6, false}, {INT32_MAX, false},
    };
    for (const auto &v : cases) {
        const uint64_t low = static_cast<uint32_t>(v.handle);
        const uint64_t inputs[] = {low, static_cast<uint64_t>(v.handle), 0x1234567800000000ULL | low};
        for (uint64_t input : inputs) {
            if (opd2515_aks::isPerUserStateHandle(input) != v.perUser) {
                std::fprintf(stderr, "unexpected state classification for handle %d\n", v.handle);
                return 1;
            }
        }
    }
    if (!testCallDiagnostics()) {
        std::fprintf(stderr, "FAIL: KeyStore call diagnostics lost or mismatched a result\n");
        return 1;
    }
    std::puts("PASS: keystore_state_host_test (12 handles, 3 scalar encodings)");
}

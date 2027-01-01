// SPDX-License-Identifier: BSD-2-Clause-Patent
// Copyright (c) 2026, NativeKeyStoreEvents contributors. All rights reserved.
// Copyright (c) 2026, OPPO Pad Mini (OPD2515) Native macOS Port contributors. All rights reserved.
#pragma once

#include <stdint.h>

namespace opd2515_aks {

// Metadata only: no key material, wrapped blobs, or caller buffers are retained.
// A selector and its raw IOReturn bit pattern are published as one atomic value.
struct CallDiagnostics {
    volatile uint32_t calls;
    volatile uint32_t failures;
    volatile uint64_t last;
    volatile uint64_t lastFailure;
};

static inline void recordCall(CallDiagnostics &diag, uint32_t selector, int32_t result) {
    const uint64_t packed =
        (static_cast<uint64_t>(selector) << 32) | static_cast<uint32_t>(result);
    __atomic_fetch_add(&diag.calls, 1u, __ATOMIC_RELAXED);
    __atomic_store_n(&diag.last, packed, __ATOMIC_RELEASE);
    if (result != 0) {
        __atomic_fetch_add(&diag.failures, 1u, __ATOMIC_RELAXED);
        __atomic_store_n(&diag.lastFailure, packed, __ATOMIC_RELEASE);
    }
}

// UniXNU/AppleKeyStoreState#4 (22556aee), selectors 17 and 35 only.
// Both zero- and sign-extended scalars carry a signed 32-bit AKS handle.
static inline bool isPerUserStateHandle(uint64_t scalar) {
    const uint32_t low = static_cast<uint32_t>(scalar);
    int32_t handle;
    __builtin_memcpy(&handle, &low, sizeof(handle));
#if defined(XNU_TARGET_OS_OSX) && XNU_TARGET_OS_OSX
    constexpr int32_t kSystemKeychainHandle = -6;
    return handle < -3 && handle != kSystemKeychainHandle;
#else
    return handle < -3;
#endif
}

} // namespace opd2515_aks

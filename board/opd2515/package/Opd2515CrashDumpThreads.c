// SPDX-License-Identifier: BSD-2-Clause-Patent
// OPPO Pad Mini (OPD2515): read-only WindowServer thread diagnostics.
//
// XNU's Mach-private task and thread headers are C-only. Keep this walk out of
// the IOKit C++ translation unit: C99 array parameters, anonymous structs and
// identifiers such as `new` are deliberately valid in the native C headers.
#include <stdint.h>
#include <kern/kalloc.h>
#include <kern/task.h>
#include <kern/thread.h>
#include <mach/thread_info.h>
#include "Opd2515CrashDumpProc.h"

extern void sm8845_usbcon_printf(const char *fmt, ...) __printflike(1, 2);
extern kern_return_t thread_info(thread_t thread, thread_flavor_t flavor,
                                 thread_info_t info, mach_msg_type_number_t *count);

#define OPD2515_WS_THREAD_CAP 96u

// Read-only thread state only. This query must not briefly stop
// the target thread. References are taken under task_lock, then released after
// the unlocked thread_info query, preserving the original lifetime and lock order.
void
opd2515_ws_threads(int targetPid)
{
    if (targetPid <= 1) {
        sm8845_usbcon_printf("\r\n[ws] threads: valid pid required\r\n");
        return;
    }
    void *p = opd2515_ws_proc_find(targetPid);
    if (!p) {
        sm8845_usbcon_printf("\r\n[ws] threads: pid %d not found\r\n", targetPid);
        return;
    }
    char procName[48] = {0};
    opd2515_ws_proc_name(targetPid, procName, sizeof(procName));
    task_t task = (task_t)opd2515_ws_proc_task(p);
    if (!task) {
        opd2515_ws_proc_rele(p);
        sm8845_usbcon_printf("\r\n[ws] threads: pid %d has no task\r\n", targetPid);
        return;
    }

    thread_t *threadRefs = kalloc_type(thread_t, OPD2515_WS_THREAD_CAP, Z_WAITOK);
    if (!threadRefs) {
        opd2515_ws_proc_rele(p);
        sm8845_usbcon_printf("\r\n[ws] threads: pid %d allocation failed\r\n", targetPid);
        return;
    }
    uint32_t active = 0;
    uint32_t total = 0;
    uint32_t count = 0;
    task_lock(task);
    active = task->active ? 1u : 0u;
    if (task->active) {
        total = task->thread_count > 0 ? (uint32_t)task->thread_count : 0u;
        thread_t thread = (thread_t)0;
        queue_iterate(&task->threads, thread, thread_t, task_threads) {
            if (count >= OPD2515_WS_THREAD_CAP) {
                break;
            }
            thread_reference(thread);
            threadRefs[count++] = thread;
        }
    }
    task_unlock(task);
    opd2515_ws_proc_rele(p);

    sm8845_usbcon_printf("\r\n[ws] threads: pid=%d name=%s active=%u total=%u shown=%u cap=%u\r\n",
                         targetPid, procName, active, total, count, OPD2515_WS_THREAD_CAP);
    uint32_t errors = 0;
    for (uint32_t i = 0; i < count; ++i) {
        thread_t thread = threadRefs[i];
        const uint64_t tid = thread_tid(thread);
        thread_extended_info_data_t info = {0};
        mach_msg_type_number_t infoCount = THREAD_EXTENDED_INFO_COUNT;
        const kern_return_t kr = thread_info(thread, THREAD_EXTENDED_INFO,
                                             (thread_info_t)&info, &infoCount);
        if (kr == KERN_SUCCESS) {
            info.pth_name[MAXTHREADNAMESIZE - 1] = '\0';
            for (char *s = info.pth_name; *s; ++s) {
                if (*s < 0x20 || *s >= 0x7f) {
                    *s = ' ';
                }
            }
            sm8845_usbcon_printf(
                "[ws]   [%02u] tid=%llu state=%d flags=0x%x sleep=%ds pri=%d/%d cpu=%d name='%s'\r\n",
                i, (unsigned long long)tid, info.pth_run_state, info.pth_flags,
                info.pth_sleep_time, info.pth_curpri, info.pth_priority, info.pth_cpu_usage,
                info.pth_name);
        } else {
            ++errors;
            sm8845_usbcon_printf("[ws]   [%02u] tid=%llu info_error=%d\r\n",
                                 i, (unsigned long long)tid, kr);
        }
        thread_deallocate(thread);
    }
    kfree_type(thread_t, OPD2515_WS_THREAD_CAP, threadRefs);
    sm8845_usbcon_printf("[ws] threads: END shown=%u errors=%u\r\n", count, errors);
}

// SPDX-License-Identifier: BSD-2-Clause-Patent
// Keep BSD process types out of the Mach libsa header domain.
#include <sys/proc.h>
#include "Opd2515CrashDumpProc.h"

void *
opd2515_ws_proc_find(int pid)
{
    return (void *)proc_find(pid);
}

void
opd2515_ws_proc_name(int pid, char *name, int size)
{
    (void)proc_name(pid, name, size);
}

void *
opd2515_ws_proc_task(void *proc)
{
    return (void *)proc_task((proc_t)proc);
}

void
opd2515_ws_proc_rele(void *proc)
{
    proc_rele((proc_t)proc);
}

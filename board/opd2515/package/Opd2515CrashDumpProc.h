// SPDX-License-Identifier: BSD-2-Clause-Patent
// Opaque BSD process boundary for the Mach-private thread diagnostic.
#pragma once

void *opd2515_ws_proc_find(int pid);
void opd2515_ws_proc_name(int pid, char *name, int size);
void *opd2515_ws_proc_task(void *proc);
void opd2515_ws_proc_rele(void *proc);

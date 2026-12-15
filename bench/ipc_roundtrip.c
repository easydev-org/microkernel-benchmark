/* ipc_roundtrip.c — IPC request/response latency.
 *
 * Times N synchronous IPC round-trips between two tasks (client sends a request,
 * server replies). This is THE canonical microkernel micro-benchmark. The bench
 * body is OS-agnostic: it calls mkb_ipc_roundtrip(N), which each shim implements
 * with its native primitive (easyos Call/Reply; seL4 Call/Reply; Linux pipes/socketpair).
 */
#include "mkb_shim.h"

#ifndef MKB_IPC_N
#define MKB_IPC_N 100000
#endif

int mkb_main(void) {
    /* Warm up once (populate caches / establish the channel). */
    mkb_ipc_roundtrip(1000);
    mkb_cycles t0 = mkb_now();
    mkb_ipc_roundtrip(MKB_IPC_N);
    mkb_cycles t1 = mkb_now();
    mkb_result("ipc_roundtrip", t1 - t0, MKB_IPC_N);
    return 0;
}

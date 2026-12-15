/* mem_bandwidth.c — userspace memory copy throughput.
 *
 * Included because "capability/IPC overhead" only means something relative to raw
 * memory throughput on the same host. Reports cycles per KiB copied (fixed-point)
 * plus the raw totals so the harness can compute MB/s from a known clock.
 */
#include "mkb_shim.h"

#ifndef MKB_MEM_BYTES
#define MKB_MEM_BYTES (1u << 20) /* 1 MiB per copy */
#endif
#ifndef MKB_MEM_ROUNDS
#define MKB_MEM_ROUNDS 64
#endif

int mkb_main(void) {
    mkb_mem_copy(MKB_MEM_BYTES); /* warm up */
    mkb_cycles t0 = mkb_now();
    for (int i = 0; i < MKB_MEM_ROUNDS; i++) mkb_mem_copy(MKB_MEM_BYTES);
    mkb_cycles t1 = mkb_now();
    /* "ops" = total KiB copied, so cyc_per_op = cycles per KiB. */
    uint64_t kib = ((uint64_t)MKB_MEM_BYTES / 1024u) * MKB_MEM_ROUNDS;
    mkb_result("mem_copy_kib", t1 - t0, kib);
    return 0;
}

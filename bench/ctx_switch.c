/* ctx_switch.c — pure context-switch cost (no data, no capability checks).
 *
 * Times N yields between two runnable tasks, i.e. the scheduler + address-space
 * + register/FPU save-restore cost without IPC semantics. OS-agnostic body.
 */
#include "mkb_shim.h"

#ifndef MKB_YIELD_N
#define MKB_YIELD_N 100000
#endif

int mkb_main(void) {
    mkb_yield(1000); /* warm up */
    mkb_cycles t0 = mkb_now();
    mkb_yield(MKB_YIELD_N);
    mkb_cycles t1 = mkb_now();
    mkb_result("ctx_switch", t1 - t0, MKB_YIELD_N);
    return 0;
}

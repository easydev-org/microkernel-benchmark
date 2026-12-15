/* mkb_shim.h — the ONLY OS-specific surface the benchmarks use.
 *
 * A "microkernel benchmark" must be able to run on several kernels/OSes to be
 * comparable. Every benchmark in bench/ includes this header and calls only the
 * primitives below; each shim/<os>/ provides the implementation. This keeps the
 * benchmark bodies 100% identical across targets (apples-to-apples numbers).
 *
 * A shim provides:
 *   mkb_ipc_roundtrip(n)   -> run n request/reply IPC round-trips, return total cycles
 *   mkb_yield(n)           -> yield the CPU n times (context switch), return total cycles
 *   mkb_mem_bandwidth(bytes)-> time a copy of `bytes`, return total cycles
 *   mkb_now()              -> cycle counter (rdtsc-equivalent)
 *   mkb_report(name, cycles, ops) -> emit a result line
 *   mkb_exit(code)         -> terminate
 * plus a `#define MKB_HAS_IPC / MKB_HAS_YIELD / MKB_HAS_MEM` advertising support.
 *
 * The easyos shim uses its own syscall ABI + endpoint/buffer capabilities; the
 * linux shim uses pipes / sched_yield / memcpy as the "baseline". Adding seL4/other
 * targets is "implement this header" — the bench bodies never change.
 */
#ifndef MKB_SHIM_H
#define MKB_SHIM_H

#include <stdint.h>

typedef uint64_t mkb_cycles;

/* Cycle counter (rdtsc). Identical semantics on x86 easyos/Linux/seL4. */
static inline mkb_cycles mkb_now(void) {
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

/* Provided by the per-OS shim. `start()` is the entry the harness boots. */
mkb_cycles mkb_ipc_roundtrip(uint64_t n);
mkb_cycles mkb_yield(uint64_t n);
mkb_cycles mkb_mem_copy(uint64_t bytes);
void       mkb_putc(char c);
void       mkb_puts(const char *s);
void       mkb_putu(uint64_t v);
void       mkb_exit(int code) __attribute__((noreturn));

/* Result protocol: a single machine-parseable line the harness/CI collects:
 *   MKB <bench> <op> <total_cycles> <ops> <cycles_per_op>
 * Numbers are bare integers so any parser works. */
static inline void mkb_result(const char *bench, uint64_t total, uint64_t ops) {
    mkb_puts("MKB ");
    mkb_puts(bench);
    mkb_puts(" total=");
    mkb_putu(total);
    mkb_puts(" ops=");
    mkb_putu(ops);
    mkb_puts(" cyc_per_op=");
    mkb_putu(ops ? total / ops : 0);
    mkb_puts("\n");
}

#endif /* MKB_SHIM_H */

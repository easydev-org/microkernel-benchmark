/* shims/easyos/mkb_shim_easyos.c — easyos implementation of mkb_shim.h.
 *
 * Two ELFs are booted by the easyos harness: the CLIENT (default) times the
 * primitives, emits results via SYS_LOG (full 64-bit words the harness parses),
 * and stops the server; the SERVER (compiled with -DMKB_ROLE_SERVER) serves
 * Call+Reply round-trips.
 *
 * IPC uses easyos's seL4-style SYS_CALL / SYS_REPLY (2 syscalls/round-trip) — the
 * direct analogue of seL4 Call/ReplyRecv, so the number is comparable to seL4.
 */
#include "mkb_shim.h"

#define SYS_LOG   1
#define SYS_EXIT  2
#define SYS_RECV  11
#define SYS_CALL  58
#define SYS_REPLY 89
#define SYS_YIELD 52
#define SYS_DISABLE_FPU 67

#ifndef MKB_IPC_N
#define MKB_IPC_N 100000
#endif
#ifndef MKB_YIELD_N
#define MKB_YIELD_N 100000
#endif
#ifndef MKB_MEM_ROUNDS
#define MKB_MEM_ROUNDS 64
#endif

#define REQ_EP 6
#define REP_EP 7

/* SYS_LOG tag layout the harness understands: 0x4B00 | (bench<<8) | field.
 * bench: 1=ipc 2=ctx 3=mem ; field: 0=cycles_per_op(u32 in high32).
 * We emit one word per result: (tag<<0) | (value<<32). */
#define TAG(base, bench) (0x4B0000u | ((uint32_t)(base) << 8) | (uint32_t)(bench))

static inline long sc1(long n, long a) {
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a) : "memory", "rcx", "r11");
    return r;
}
static inline long sc3(long n, long a, long b, long c) {
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c)
                     : "memory", "rcx", "r11");
    return r;
}
static inline void log_result(uint32_t bench, uint64_t cyc_per_op) {
    sc1(SYS_LOG, (long)(((uint64_t)TAG(1, bench) & 0xffffffffull) | (cyc_per_op << 32)));
}

void mkb_putc(char c) { (void)c; }
void mkb_puts(const char *s) { (void)s; }
void mkb_putu(uint64_t v) { (void)v; }
void mkb_exit(int code) { sc1(SYS_EXIT, code); for (;;) {} }

mkb_cycles mkb_ipc_roundtrip(uint64_t n) {
    for (uint64_t i = 0; i < n; i++) sc3(SYS_CALL, REQ_EP, REP_EP, (long)i);
    return 0;
}
mkb_cycles mkb_yield(uint64_t n) { for (uint64_t i = 0; i < n; i++) sc1(SYS_YIELD, 0); return 0; }

static volatile unsigned char MSRC[1 << 16], MDST[1 << 16];

mkb_cycles mkb_mem_copy(uint64_t bytes) {
    uint64_t m = bytes < sizeof(MSRC) ? bytes : sizeof(MSRC);
    for (uint64_t i = 0; i < m; i++) MDST[i] = MSRC[i];
    return 0;
}

/* ---- entry ---- */
#ifdef MKB_ROLE_SERVER
long _start(void) {
    for (;;) {
        long w = sc1(SYS_RECV, REQ_EP);
        /* The client sends a stop sentinel (0xDEAD) as the last call. */
        if ((unsigned long long)(uint32_t)w == 0xDEADu) break;
        sc1(SYS_REPLY, w + 1);
    }
    sc1(SYS_EXIT, 0);
    for (;;) {}
}
#else
long _start(void) {
    sc1(SYS_DISABLE_FPU, 0);

    /* IPC round-trip (bench 1). */
    mkb_ipc_roundtrip(1000); /* warm up */
    { mkb_cycles t0 = mkb_now(); mkb_ipc_roundtrip(MKB_IPC_N);
      mkb_cycles t1 = mkb_now(); log_result(1, (t1 - t0) / MKB_IPC_N); }
    /* stop the server */
    sc3(SYS_CALL, REQ_EP, REP_EP, (long)0xDEAD);

    /* Context switch (bench 2). NOTE: needs a peer; with no peer this still times
     * the yield syscall. The harness may boot a second client for a real switch. */
    mkb_yield(1000);
    { mkb_cycles t0 = mkb_now(); mkb_yield(MKB_YIELD_N);
      mkb_cycles t1 = mkb_now(); log_result(2, (t1 - t0) / MKB_YIELD_N); }

    /* Memory copy (bench 3). */
    mkb_mem_copy(1 << 16);
    { mkb_cycles t0 = mkb_now(); for (int r=0;r<MKB_MEM_ROUNDS;r++) mkb_mem_copy(1<<16);
      mkb_cycles t1 = mkb_now();
      log_result(3, (t1 - t0) / ((uint64_t)(1<<16) * MKB_MEM_ROUNDS)); }

    sc1(SYS_EXIT, 0);
    for (;;) {}
}
#endif

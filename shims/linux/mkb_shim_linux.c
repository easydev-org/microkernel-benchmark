/* shims/linux/mkb_shim_linux.c — Linux implementation of mkb_shim.h.
 *
 * Provides the mkb primitives with ordinary Linux facilities so the SAME bench
 * bodies run natively (no QEMU) as the baseline every microkernel is compared to:
 *   ipc_roundtrip -> a socketpair ping-pong between the process and a forked child
 *   yield         -> sched_yield() n times
 *   mem_copy      -> memcpy over a 1 MiB buffer
 * Prints "MKB ..." lines to stdout (the harness parses them).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <sys/socket.h>
#include <sys/wait.h>

#include "mkb_shim.h"

void mkb_putc(char c) { fputc(c, stdout); }
void mkb_puts(const char *s) { fputs(s, stdout); }
void mkb_putu(uint64_t v) { printf("%llu", (unsigned long long)v); }
void mkb_exit(int code) { fflush(stdout); _exit(code); }

/* One bidirectional socketpair shared with a forked server that echoes a byte. */
static int IPA = -1, IPB = -1;
static pid_t IPPID = -1;

static void ipc_server(void) {
    unsigned char b;
    for (;;) {
        ssize_t r = read(IPB, &b, 1);
        if (r <= 0) _exit(0);
        if (write(IPB, &b, 1) != 1) _exit(1);
    }
}

static void ipc_init(void) {
    if (IPA >= 0) return;
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) { perror("socketpair"); mkb_exit(2); }
    IPA = sv[0]; IPB = sv[1];
    IPPID = fork();
    if (IPPID == 0) { close(IPA); ipc_server(); }
    close(IPB);
}

mkb_cycles mkb_ipc_roundtrip(uint64_t n) {
    ipc_init();
    unsigned char b = 0x5a, r;
    for (uint64_t i = 0; i < n; i++) {
        if (write(IPA, &b, 1) != 1) break;
        if (read(IPA, &r, 1) != 1) break;
    }
    return 0;
}

mkb_cycles mkb_yield(uint64_t n) { for (uint64_t i = 0; i < n; i++) sched_yield(); return 0; }

static unsigned char *MSRC, *MDST;
mkb_cycles mkb_mem_copy(uint64_t bytes) {
    if (!MSRC) {
        MSRC = aligned_alloc(64, 2u << 20);
        MDST = aligned_alloc(64, 2u << 20);
        memset(MSRC, 0xa5, 2u << 20);
    }
    uint64_t m = bytes < (2u << 20) ? bytes : (2u << 20);
    memcpy(MDST, MSRC, m);
    return 0;
}

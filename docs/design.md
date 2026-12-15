# Design

See ../README.md. This doc explains how targets plug in and how to read numbers.

## The shim contract (bench/mkb_shim.h)

A bench body calls only:
- `mkb_now()` — cycle counter (rdtsc; same on x86 easyos/Linux/seL4)
- `mkb_ipc_roundtrip(n)` — n synchronous request/reply round-trips
- `mkb_yield(n)` — n context switches (bare yield)
- `mkb_mem_copy(bytes)` — copy `bytes`, return 0
- `mkb_result(name, total, ops)` — emit `MKB <name> total= ops= cyc_per_op=`
- `mkb_puts/putu/putc`, `mkb_exit`

Each shim implements these with its native primitives:

| primitive | linux | easyos | seL4 (stub) |
|---|---|---|---|
| ipc_roundtrip | socketpair ping-pong (fork) | SYS_CALL + SYS_REPLY | seL4_Call + seL4_ReplyRecv |
| yield | sched_yield() | SYS_YIELD | seL4_Yield (or a null-cap loop) |
| mem_copy | memcpy | byte loop | memcpy |

## Why these numbers are comparable

- **Same source** for every target (`bench/*.c` unchanged).
- **Same workload shape**: `ipc_roundtrip` = 1 request + 1 reply per op on every
  target (seL4/easyos: 2 syscalls via Call/ReplyRecv; Linux: 2 socket syscalls).
- **Same clock**: rdtsc (x86 TSC). CI runners and QEMU/KVM expose a stable TSC.

## Fairness notes

- Report `cyc_per_op` (cycles), not ns — avoids TSC-frequency assumptions.
- The Linux socketpair baseline is intentionally "a syscall-based IPC"; it is not
  a microkernel, so treat it as a *reference*, not a competitor.
- For seL4, use sel4bench-equivalent loop counts so the workload matches.

## seL4 target

`shims/sel4/` holds a stub. Building/running needs the seL4 toolchain + a
capDL/roottask harness; add a job to `.github/workflows/bench.yml` labelled for a
runner that has it. The bench bodies do not change.

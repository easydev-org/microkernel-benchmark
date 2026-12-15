# microkernel-benchmark

Portable microkernel capability benchmarks: **IPC round-trip, context-switch,
memory copy** — written once, run on multiple kernels/OSes, compared apples-to-apples.

## Design: one body, many shims

```
bench/            # OS-agnostic benchmark bodies (identical for every target)
  mkb_shim.h      #   the ONLY OS surface they use
  ipc_roundtrip.c #   N synchronous request/reply round-trips
  ctx_switch.c    #   N yields between runnable tasks
  mem_bandwidth.c #   userspace copy throughput (the baseline IPC is measured against)
shims/
  linux/          # socketpair + sched_yield + memcpy  (native baseline, runs in CI)
  easyos/         # easyos SYS_CALL/SYS_REPLY + SYS_YIELD (QEMU/KVM)
  sel4/           # (stub) seL4 Call/ReplyRecv
harness/
  easyos.sh       # boot the kernel with the bench ELFs, parse results
.github/workflows/bench.yml
```

The bench bodies never change between targets — only `shims/<os>/` does. That is
what makes the numbers comparable: the workload is literally the same source.

## Run

```bash
make host           # Linux-shim baseline, native (no QEMU) — works in CI as-is
make easyos         # freestanding ELFs for the easyos harness
EASY_KERNEL=../easy-os-kernel bash harness/easyos.sh   # needs KVM
```

Output is machine-parseable:

```
MKB ipc_roundtrip total=2378919778 ops=100000 cyc_per_op=23789
```

## Comparing kernels

`tools/compare.py` folds the `MKB` lines from several targets into one table
(cycles/op per benchmark per OS). See `docs/`.

## Adding a kernel

1. Implement `bench/mkb_shim.h` in `shims/<os>/`.
2. Add a build+run job to `.github/workflows/bench.yml`.
No bench body changes needed.

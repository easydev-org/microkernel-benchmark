#!/usr/bin/env bash
# harness/easyos.sh — boot the easyos microkernel with the benchmark client+server
# ELFs and parse the MKB SYS_LOG results.
#
# Requirements: EASY_KERNEL (path to easy-os-kernel checkout) built once
# (`bash build.sh`), and a KVM-capable host (CI: ubuntu runner with /dev/kvm).
#
# The bench ELFs come from `make easyos` (build/easyos/*.elf). We package a cpio
# whose /init is the client, and whose server ELF is embedded by the client OR
# booted via the kernel's two-ELF selftest path. This harness uses the simple
# "one image, client stops server" model: it boots the client (which drives the
# server through the kernel's IPC selftest endpoints 6/7 already wired by the
# kernel's minimal boot). For a full two-ELF boot, see docs/easyos-harness.md.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
K="${EASY_KERNEL:-$ROOT/../easy-os-kernel}"
BENCH="${BENCH:-ipc_roundtrip}"
ELF="$ROOT/build/easyos/$BENCH.elf"
[ -f "$ELF" ] || { echo "run 'make easyos' first (missing $ELF)"; exit 2; }
[ -d "$K/build" ] || { echo "EASY_KERNEL=$K not built (run its build.sh)"; exit 2; }

W=/tmp/mkb_easyos; rm -rf "$W"; mkdir -p "$W"
cp "$ELF" "$W/init.elf"
timeout 60 taskset -c 0,2 qemu-system-x86_64 -machine microvm,accel=kvm -cpu host,+vmx -smp 2 -m 512M \
  -nographic -no-reboot -global virtio-mmio.force-legacy=false \
  -initrd "$W/init.elf" -kernel "$K/build/kernel.elf" > "$W/serial.log" 2>&1 || true

python3 - "$W/serial.log" "$BENCH" <<'PY'
import re, sys
log=open(sys.argv[1],"rb").read().decode("latin1"); bench=sys.argv[2]
# Parse "MKB <name> total=.. ops=.. cyc_per_op=.." if the shim printed text,
# else the SYS_LOG words  tag=0x4B00|(1<<8)|bench  value=cycles_per_op.
m=re.search(r"MKB\s+(\S+)\s+total=(\d+)\s+ops=(\d+)\s+cyc_per_op=(\d+)", log)
if m:
    print("MKBRESULT %s %s %s %s" % (m.group(1), m.group(2), m.group(3), m.group(4)))
    sys.exit(0)
# SYS_LOG fallback: kernel echoes "rdi=<u64>"; find tag with our bench id.
ids={"ipc_roundtrip":1,"ctx_switch":2,"mem_bandwidth":3}
bid=ids.get(bench,0)
for vm in re.finditer(r"rdi=(\d+)", log):
    v=int(vm.group(1)); tag=v & 0xffffff
    if (tag>>8 & 0xff)==bid and (tag & 0xff)==1:
        print("MKBRESULT %s cyc_per_op=%d" % (bench, v>>32)); sys.exit(0)
print("MKBRESULT %s NONE" % bench); sys.exit(1)
PY

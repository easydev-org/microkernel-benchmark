# microkernel-benchmark — build the portable benches against a target shim.
#
# `make host`   : build + run the Linux-shim baseline natively (no QEMU).
# `make easyos` : build freestanding ELFs for the easyos harness (harness/easyos.sh).
#
# Every bench body in bench/ is identical across targets; only shims/<os>/ differ.
# Adding a new kernel = implement bench/mkb_shim.h in shims/<os>/ — bodies untouched.
CC       ?= cc
CFLAGS   ?= -O2 -Wall -Wextra -std=gnu11 -Ibench
EASYOS_CC      ?= gcc
EASYOS_CFLAGS  ?= -ffreestanding -nostdlib -static -no-pie -O2 -mgeneral-regs-only \
                  -Wl,-Ttext-segment=0x8000000000 -Ibench

BENCHES := ipc_roundtrip ctx_switch mem_bandwidth
LINUX_SHIM := shims/linux/mkb_shim_linux.c shims/linux/mkb_entry_linux.c

.PHONY: host host-build easyos clean
host-build: $(addprefix build/host/,$(addsuffix .bin,$(BENCHES)))

host: host-build
	@for b in $(BENCHES); do echo "== $$b =="; ./build/host/$$b.bin || true; done

build/host/%.bin: bench/%.c $(LINUX_SHIM) bench/mkb_shim.h
	@mkdir -p build/host
	$(CC) $(CFLAGS) -o $@ $< $(LINUX_SHIM)

# easyos: each bench compiled with the easyos shim into a freestanding ELF.
# The harness boots a client ELF + a server ELF (-DMKB_ROLE_SERVER).
easyos:
	@mkdir -p build/easyos
	@for b in $(BENCHES); do \
	  $(EASYOS_CC) $(EASYOS_CFLAGS) -o build/easyos/$$b.elf bench/$$b.c shims/easyos/mkb_shim_easyos.c || exit 1; \
	  $(EASYOS_CC) $(EASYOS_CFLAGS) -DMKB_ROLE_SERVER -o build/easyos/$${b}_srv.elf bench/$$b.c shims/easyos/mkb_shim_easyos.c || exit 1; \
	done
	@echo "built easyos ELFs in build/easyos/"

clean:
	rm -rf build

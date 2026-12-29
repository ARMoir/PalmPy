# Linux user-mode CPU test for the PalmPy interpreter configuration.
include ../../../py/mkenv.mk
include $(TOP)/py/py.mk

CROSS_COMPILE ?= m68k-linux-gnu-
QEMU ?= qemu-m68k
CPU_FLAGS = -m68000 -msoft-float -malign-int
CFLAGS += -I. -I$(TOP) -I$(BUILD) $(CPU_FLAGS) -std=gnu11 -Os -g -Wall
CFLAGS += -ffreestanding -U_FORTIFY_SOURCE -fno-pie -fno-stack-protector -fdata-sections -ffunction-sections -DNDEBUG
LDFLAGS += $(CPU_FLAGS) -static -nostdlib -Wl,--gc-sections
CSUPEROPT = -Os

include ../softfloat.mk

PORT_MODULES = extmod/modjson.c extmod/modre.c extmod/modhashlib.c extmod/modrandom.c
SRC_C = numeric_libc.c arithmetic.c linux.c runtime.c modclock.c modcurses.c frozen_examples.c shared/libc/string0.c shared/libc/printf.c $(PORT_MODULES)
SRC_QSTR += $(PORT_MODULES)
SRC_QSTR += runtime.c modclock.c modcurses.c
SRC_C += $(PALM_LIBM)
OBJ = $(SOFTFLOAT_OBJ) $(PY_CORE_O) $(addprefix $(BUILD)/,$(SRC_C:.c=.o)) $(BUILD)/registers.o $(BUILD)/start.o
ELF = $(BUILD)/palmpy-m68000.elf

all: $(ELF)

EXAMPLES_DIR = ../examples
EXAMPLES_HEADER = $(BUILD)/examples_source.h
include $(EXAMPLES_DIR)/embed.mk

$(BUILD)/frozen_examples.o: $(EXAMPLES_HEADER)

$(ELF): $(OBJ)
	$(ECHO) "LINK $@"
	$(Q)$(CC) $(LDFLAGS) -o $@ $^
	$(Q)$(SIZE) $@

.PHONY: test
test: $(ELF)
	$(Q)$(CROSS_COMPILE)readelf -h $<
	$(Q)ulimit -c 0; timeout 30s $(QEMU) -cpu m68000 $< > $(BUILD)/smoke.out \
	    || { status=$$?; cat $(BUILD)/smoke.out; \
        if [ $$status -ge 128 ]; then \
          timeout 30s $(QEMU) -cpu m68000 -d in_asm,guest_errors -D $(BUILD)/crash.log $< >/dev/null 2>&1 || true; \
          tail -n 100 $(BUILD)/crash.log; \
          grep '^0x' $(BUILD)/crash.log | tail -n 20 | cut -d: -f1 | \
            $(CROSS_COMPILE)addr2line -f -C -e $<; \
        fi; exit $$status; }
	$(Q)cat $(BUILD)/smoke.out
	$(Q)printf '%s\n' 'MicroPython 1.29.0, m68000 big-endian, 32768-byte GC heap' 'Hello from PalmPy!' 'Python arithmetic, exceptions and GC passed' 'Uncaught Python exception crossed the C boundary' '0' '1' '4' 'Editor script passed' > $(BUILD)/expected-prefix.out
	$(Q)head -n 8 $(BUILD)/smoke.out | diff -u $(BUILD)/expected-prefix.out -
	$(Q)grep -Fx 'ValueError: Editor exception' $(BUILD)/smoke.out
	$(Q)grep -Fx 'Editor recovered' $(BUILD)/smoke.out
	$(Q)grep -Fx '42' $(BUILD)/smoke.out
	$(Q)grep -Fx '43' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PalmPy: Python 3 for Palm OS' $(BUILD)/smoke.out
	$(Q)grep -Fx 'object 42 is of type int' $(BUILD)/smoke.out
	$(Q)grep -Fx 'gc' $(BUILD)/smoke.out
	$(Q)grep -Fx 'ValueError: Console error' $(BUILD)/smoke.out
	$(Q)test "$$(grep -xEc 'KeyboardInterrupt(:[[:blank:]]*)?' $(BUILD)/smoke.out)" -eq 2
	$(Q)grep -Fx 'PASS prompt_interrupt' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS memo_interrupt' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS caught_interrupt' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS sleep_interrupt' $(BUILD)/smoke.out
	$(Q)grep -F 'NameError:' $(BUILD)/smoke.out
	$(Q)grep -Fx 'Console reset passed' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS examples_session' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS benchmarks' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS errno' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS json' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS re' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS hashlib' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS random' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS portable_modules' $(BUILD)/smoke.out
	$(Q)grep -Fx 'PASS numeric_modules' $(BUILD)/smoke.out
	$(Q)tail -n 1 $(BUILD)/smoke.out | grep -Fx 'PASS native_clock'

include $(TOP)/py/mkrules.mk
include ../softfloat-rules.mk

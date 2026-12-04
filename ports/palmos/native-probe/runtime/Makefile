# Build the 32-bit C interpreter payload for the separate 16-bit Palm SDK launcher.
BUILD ?= ../../build/native-probe/runtime/obj
include ../../../../py/mkenv.mk
include $(TOP)/py/py.mk

CROSS_COMPILE ?= m68k-linux-gnu-
SMOKE = ports/palmos/m68k-smoke
vpath mpconfigport.h $(TOP)/$(SMOKE)
CPU_FLAGS = -m68000 -msoft-float -mno-short -malign-int
CFLAGS += -I. -I../ -I$(TOP)/$(SMOKE) -I$(TOP) -I$(BUILD) $(CPU_FLAGS) -std=gnu11 -Os -Wall
CFLAGS += -ffreestanding -U_FORTIFY_SOURCE -fno-pic -fno-pie -fno-stack-protector -ffixed-a5 -fdata-sections -ffunction-sections -DNDEBUG
LDFLAGS += $(CPU_FLAGS) -static -nostdlib -Wl,--gc-sections,--emit-relocs,-T,../payload.ld
CSUPEROPT = -Os

include ../../softfloat.mk

PORT_MODULES = extmod/modjson.c extmod/modre.c extmod/modhashlib.c extmod/modrandom.c
SRC_C = palm_runtime.c $(SMOKE)/numeric_libc.c $(SMOKE)/arithmetic.c $(SMOKE)/runtime.c $(SMOKE)/modclock.c $(SMOKE)/modcurses.c $(SMOKE)/frozen_examples.c
SRC_C += shared/libc/string0.c shared/libc/printf.c $(PORT_MODULES)
SRC_QSTR += $(PORT_MODULES)
SRC_QSTR += $(SMOKE)/runtime.c $(SMOKE)/modclock.c $(SMOKE)/modcurses.c
SRC_C += $(PALM_LIBM)
OBJ = $(SOFTFLOAT_OBJ) $(PY_CORE_O) $(addprefix $(BUILD)/,$(SRC_C:.c=.o)) $(BUILD)/$(SMOKE)/registers.o
ELF = $(BUILD)/../runtime.elf

all: $(ELF)

EXAMPLES_DIR = ../../examples
EXAMPLES_HEADER = $(BUILD)/examples_source.h
include $(EXAMPLES_DIR)/embed.mk

$(BUILD)/$(SMOKE)/frozen_examples.o: $(EXAMPLES_HEADER)

$(ELF): $(OBJ) ../payload.ld
	$(ECHO) "LINK $@"
	$(Q)$(CC) $(LDFLAGS) -o $@ $(OBJ)
	$(Q)$(SIZE) $@

include $(TOP)/py/mkrules.mk
include ../../softfloat-rules.mk

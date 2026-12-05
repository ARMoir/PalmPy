# GCC 9.1 patched for Palm OS. PALMDEV points at the unpacked Palm2000 v3 bundle.
PALMDEV ?= /opt/palmdev-v3
TOOLCHAIN ?= $(PALMDEV)/buildtools/toolchain/bin/m68k-none-elf-
SDK ?= $(PALMDEV)/buildtools/palm-os-sdk-master/sdk-5r3/include
PILRC ?= pilrc
PYTHON ?= python3
MKDIR = mkdir

BUILD := ../build/native-probe
CC := $(TOOLCHAIN)gcc
CPU_FLAGS := -m68000 -mno-align-int -msoft-float
CFLAGS := $(CPU_FLAGS) -std=c11 -Os -Wall -Wextra -Werror -Wno-multichar -ffreestanding \
	-fno-unwind-tables -fno-asynchronous-unwind-tables -fno-stack-protector
SDK_DIRS := . Core Core/Hardware Core/System Core/UI Dynamic Libraries Libraries/PalmOSGlue
SDK_FLAGS := $(foreach dir,$(SDK_DIRS),-isystem $(SDK)/$(dir))

.PHONY: all runtime
all: $(BUILD)/PalmPyAbi.prc
runtime: $(BUILD)/runtime/PalmPyRuntimeSmoke.prc

$(BUILD)/runtime:
	mkdir -p "$@"

$(BUILD):
	mkdir -p "$@"

$(BUILD)/boot.elf: boot.c boot.ld payload.h Makefile | $(BUILD)
	$(CC) $(CFLAGS) $(SDK_FLAGS) -mshort -fshort-enums -mpcrel -fpic \
		-nostdlib -Wl,-T,boot.ld -o "$@" $<

$(BUILD)/code.bin: $(BUILD)/boot.elf
	$(TOOLCHAIN)objcopy -O binary -j .text "$<" "$@"

$(BUILD)/probe.elf: probe.c payload.ld payload.h Makefile | $(BUILD)
	$(CC) $(CFLAGS) -mno-short -fno-pic -nostdlib -Wl,--emit-relocs,-T,payload.ld -o "$@" $<

$(BUILD)/payload.rcp: $(BUILD)/probe.elf package_payload.py payload.h
	$(PYTHON) package_payload.py "$(TOOLCHAIN)" "$<" "$(@D)"

$(BUILD)/PalmPyAbi.prc: $(BUILD)/code.bin $(BUILD)/payload.rcp probe.rcp
	cp probe.rcp "$(@D)/probe.rcp"
	cd "$(@D)" && "$(PILRC)" -ro -o PalmPyAbi.prc -creator PyAb -type appl -name "PalmPy ABI" probe.rcp
	$(PYTHON) package_payload.py --verify "$@" "$(@D)" PyAb

$(BUILD)/runtime/boot.elf: boot.c call_payload.S boot.ld payload.h Makefile | $(BUILD)/runtime
	$(CC) $(CFLAGS) $(SDK_FLAGS) -DPALMPY_RUNTIME -mshort -fshort-enums -mpcrel -fpic \
		-nostdlib -Wl,-T,boot.ld -o "$@" boot.c call_payload.S

$(BUILD)/runtime/code.bin: $(BUILD)/runtime/boot.elf
	$(TOOLCHAIN)objcopy -O binary -j .text "$<" "$@"

# The interpreter's makefile owns upstream MicroPython dependencies.
.PHONY: $(BUILD)/runtime/runtime.elf
$(BUILD)/runtime/runtime.elf:
	$(MAKE) -C runtime PALMDEV="$(PALMDEV)" TOOLCHAIN="$(TOOLCHAIN)"

$(BUILD)/runtime/payload.rcp: $(BUILD)/runtime/runtime.elf package_payload.py payload.h
	$(PYTHON) package_payload.py "$(TOOLCHAIN)" "$<" "$(@D)"

$(BUILD)/runtime/PalmPyRuntimeSmoke.prc: $(BUILD)/runtime/code.bin $(BUILD)/runtime/payload.rcp runtime.rcp
	cp runtime.rcp "$(@D)/runtime.rcp"
	cd "$(@D)" && "$(PILRC)" -ro -o PalmPyRuntimeSmoke.prc -creator PyPy -type appl -name "PalmPy Runtime Smoke" runtime.rcp
	$(PYTHON) package_payload.py --verify "$@" "$(@D)" PyPy

.PHONY: editor
editor: $(BUILD)/editor/PalmPy.prc

$(BUILD)/editor:
	mkdir -p "$@"

EXAMPLES_DIR = ../examples
EXAMPLES_HEADER = $(BUILD)/editor/examples_source.h
include $(EXAMPLES_DIR)/embed.mk

$(BUILD)/editor/boot.elf: boot.c editor.h console.h library.h examples_ui.h screen_keys.h menu_actions.h $(EXAMPLES_HEADER) call_payload.S boot.ld payload.h Makefile | $(BUILD)/editor
	$(CC) $(CFLAGS) $(SDK_FLAGS) -I$(BUILD)/editor -DPALMPY_RUNTIME -DPALMPY_EDITOR -mshort -fshort-enums -mpcrel -fpic \
		-nostdlib -Wl,-T,boot.ld -o "$@" boot.c call_payload.S

$(BUILD)/editor/code.bin: $(BUILD)/editor/boot.elf
	$(TOOLCHAIN)objcopy -O binary -j .text "$<" "$@"

$(BUILD)/editor/payload.rcp: $(BUILD)/runtime/runtime.elf package_payload.py payload.h | $(BUILD)/editor
	$(PYTHON) package_payload.py "$(TOOLCHAIN)" "$<" "$(@D)"

$(BUILD)/editor/icons.stamp: launcher_icons.py | $(BUILD)/editor
	$(PYTHON) launcher_icons.py "$(@D)"
	touch "$@"

$(BUILD)/editor/PalmPy.prc: $(BUILD)/editor/code.bin $(BUILD)/editor/payload.rcp $(BUILD)/editor/icons.stamp editor.rcp
	cp editor.rcp "$(@D)/editor.rcp"
	cd "$(@D)" && "$(PILRC)" -ro -o PalmPy.prc -creator PyEd -type appl -name PalmPy editor.rcp
	$(PYTHON) package_payload.py --verify "$@" "$(@D)" PyEd

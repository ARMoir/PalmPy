# Main application and internal diagnostic builds.
PALM_CC ?= m68k-palmos-gcc
PILRC ?= pilrc
BUILD_PRC ?= build-prc
PALM_SDK ?= 3.5
BUILD := build

.PHONY: all smoke native-probe native clean
all: editor
smoke: $(BUILD)/PalmPySmoke.prc
native-probe:
	$(MAKE) -C native-probe

native:
	$(MAKE) -C native-probe runtime

$(BUILD):
	mkdir -p $@

$(BUILD)/smoke: smoke.c | $(BUILD)
	$(PALM_CC) -palmos$(PALM_SDK) -m68000 -Os -Wall -o $@ $<

$(BUILD)/resources.stamp: smoke.rcp | $(BUILD)
	cd $(BUILD) && $(PILRC) ../smoke.rcp .
	touch $@

$(BUILD)/PalmPySmoke.prc: $(BUILD)/smoke $(BUILD)/resources.stamp
	cd $(BUILD) && $(BUILD_PRC) PalmPySmoke.prc "PalmPy Smoke" PySm smoke *.bin

clean:
	rm -rf $(BUILD)

.PHONY: editor
editor: native
	$(MAKE) -C native-probe editor

# PalmPy — Python 3 for classic Palm OS

**Status:** bring-up only. The smoke application is native C and does not contain a Python interpreter yet. Based on MicroPython v1.29.0. Reference device: TRGpro 8022A / Palm OS 3.5.

## Build the native smoke test

Install classic PRC-Tools, PilRC, and Palm OS 3.5 SDK (see AGENTS.md). Run palmdev-prep after installing the SDK. With tools on PATH:

    make -C ports/palmos smoke
    python3 ports/palmos/verify_prc.py ports/palmos/build/PalmPySmoke.prc

The smoke application displays whether a 32 KiB dynamic heap allocation succeeded; it frees the block before showing the alert. Install PalmPySmoke.prc via HotSync or an emulator. Tap OK to return to the launcher. Report the ROM version and whether allocation succeeded.

CI uses a legacy PRC-Tools container for this milestone only; it is not capable of compiling the modern interpreter. The container tag and SDK checkout are initially floating; pin digests/revisions once the first successful run is recorded. The GitHub workflow publishes a smoke artifact, not a public release.

## Modern compiler and interpreter

The patched GCC 9.1 m68k-none-elf toolchain described at https://palm2000.com/articles/17 uses special Palm trap handling, SDK patches, startup code and resource packaging. It is NOT the classic m68k-palmos-gcc shipped with PRC-Tools. Investigate its availability and reproducibility, verify a second Hello World using that compiler, then implement the VM integration. Modern compiler download provenance and hashes must be recorded before automated installation.

## Acceptance gates

- M0: build valid application PRC; verify launch/exit and 32 KiB allocation on real Palm OS.
- M1: modern toolchain, correct 68000 ABI, global data and code layout.
- M2: execute real MicroPython source with print, arithmetic, exceptions, GC and low-memory failure handling. Start with 32 KiB GC heap.
- M3: native 160x160 editor and REPL with Graffiti support; persistent scripts.
- M4: JSON and TRGpro-specific CF support; later Palm OS VFS as separate backend.

No success on these gates is assumed before actual compilation and runtime tests.

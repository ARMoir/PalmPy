# PalmPy development instructions

PalmPy is a native MicroPython port for classic Palm OS, not a fork of Pippy's interpreter or an emulator. Initial baseline: upstream MicroPython v1.29.0 (0fd6c573ea815774668bbb16b8e197c8822368b2). Preserve upstream source and licenses; keep Palm-specific changes under ports/palmos wherever possible. Record upstream syncs explicitly.

## Hardware and ABI
- Reference: TRGpro 8022A, DragonBall EZ, 68000-compatible instructions, 16 MHz, 8 MB physical RAM, 160x160 monochrome, Palm OS 3.5 target (verify installed ROM on actual device).
- No ARM, 68020 instructions, FPU, POSIX assumptions or standard VFS on OS 3.5. TRGpro CF is a separate later milestone.
- Dynamic heap is much smaller than physical RAM. Measure available and largest contiguous block; start GC heap at 32 KiB, degrade safely or report failure. Do not use storage heap as writable GC memory.
- Classic Palm SDK ABI uses 16-bit int with PRC-Tools; do not assume that ABI matches MicroPython. Require 32-bit mp_int_t/mp_uint_t/pointers; verify widths, alignments, big endian and trap argument layout; isolate SDK ABI wrappers if needed.
- Verify A5/global data, startup, code-resource size/relocations and intersegment calls before enabling interpreter features. Do not assume generic m68k ELF is a Palm executable.
- GC must scan valid stack bounds and all live data/address registers, including across Palm traps. Check stack space and GC roots on real hardware.

## Workflow
1. Native smoke PRC: alert and 32 KiB dynamic allocation/free. This is not Python.
2. Establish GCC 9.1 (Palm-patched) or an equivalent verified modern C compiler; classic GCC is only a smoke-test tool.
3. Compile minimal upstream VM, disable native emitters, threading, networking, filesystem and float initially. Verify VM exception/NLR behavior and big-endian object representation.
4. Run real Python arithmetic, print, exceptions and repeated GC; then add editor/REPL, persistent scripts, JSON and optional CF.
5. Test in emulator then TRGpro; record ROM, toolchain revision, code/heap sizes and results. Never mark a build or runtime verified without evidence.

Reference projects (review licenses and cite copied code): https://github.com/yunkya2/micropython-x68k (68K architecture), https://github.com/retroprom/pippy (Palm OS integration only), https://github.com/jichu4n/prc-tools-remix, https://github.com/jichu4n/palm-os-sdk, https://palm2000.com/articles/17 (modern GCC route).

## Verified bring-up milestone

- The internal `PalmPyRuntimeSmoke.prc` runs an embedded MicroPython v1.29.0 smoke script with a 32 KiB GC heap and a dedicated 12 KiB stack. Keep the Palm launcher on the 16-bit SDK ABI and the interpreter on a 32-bit freestanding ABI.
- The patched Palm GCC 9.1 compiles the launcher and ABI probe. Its 32-bit mode crashes internally on upstream VM sources, so build the interpreter with GNU `m68k-linux-gnu-gcc` and no Linux runtime. Keep individually relocatable Palm banks within the 60 KiB build limit.
- Both PRCs passed structural validation and executed under Unicorn m68000 with modeled Palm traps. The separate Linux ELF passed QEMU m68000 with GCC 9.4.0 and QEMU 7.2.22.
- CloudpilotEmu 2.3.0 on an emulated Palm m105 running Palm OS 3.5.1 installed `PalmPy.prc` and showed the full smoke output. A separate emulated Palm V session showed the startup-failure alert. Record the device, OS version, and available contiguous memory when investigating that failure or testing on a physical TRGpro. See [port build and verification notes](ports/palmos/README.md).

- Physical TRGpro 8022A validation (December 4, 2026): owner photo confirms full Python smoke output, including arithmetic, exceptions, GC and the deliberate Python-to-C exception test. Owner confirms OK returns to the launcher. Palm III front casing is cosmetic. Exact ROM version, available dynamic heap, and repeat launch are not yet recorded. Next milestone: native editor/REPL with bounded memory usage; preserve the working smoke regression.

- Keep the native runtime smoke PRC and its exact-output regression while developing the separate PalmPyEditor application. The first editor is a fresh-VM script runner, not a stateful REPL; source/output buffers are bounded. GUI hardware validation and an interrupt mechanism are required before general-purpose use.
- The rolling release job publishes only after all build and regression jobs pass. Preserve the original hardware smoke baseline and never delete manually named releases. CI artifacts use short retention. Publish exactly one application asset, PalmPy.prc (creator PyEd, database name PalmPy); all diagnostics remain internal. The release notes carry SHA-256.

- Physical TRGpro validation: console execution, help, persistent imports, list comprehensions, GC (31808 -> 30720 -> 31776 bytes free), Clock and Snake rendering observed; Snake works but is slow. Preserve this baseline. Load browser uses read-only public marked Memo Pad records, bounded input, explicit Run/View Code; no automatic execution or memo write-back. New forms and database access need hardware verification.

- PY86 module parity: portable integer-compatible modules first (JSON, errno, regex, SHA-256, random integer APIs, struct, array, collections, in-memory io, slicing). Test module behavior with the same GC heap and maintain PRC bank limits. Do not advertise float support, full CPython parity, or DOS-backed os/time/datetime/curses/open until implemented and verified on Palm. Keep successful hardware baseline releases intact.

## Cross-platform Python application contract
- CPython standard-library behavior is the reference for supported APIs; never add a Palm-only requirement to otherwise portable applications.
- Keep one canonical Python application source for CPython, PY86 and PalmPy. Put platform adaptations below the Python API, not in application logic.
- Test shared scripts unchanged under CPython and both vintage runtimes as their APIs become available. CI currently runs the shared module test under CPython and the same embedded source under emulated m68000; PY86 execution still needs its own gate.
- Preserve the 32 KiB GC heap and Palm OS 3.x compatibility until measured evidence supports changing them. Publish only after all applicable regression gates pass.
- Native module sequence: time/localtime and datetime.now, then curses screen and keyboard, then storage/open and external imports. Do not represent unavailable APIs as working; in-memory io is supported separately from persistent files.

- Console-first UI is the default. Keep input aligned with the live >>> prompt, immutable prior transcript, Load/Run/View Code, and inline memo-script output. Avoid concurrent loaded interpreter images on small Palm OS dynamic heaps. The previous editor/output modal was reported blank on TRGpro; do not restore it as default. Test actual cursor placement and redraw on hardware.
- Clock and Snake are importable Python modules. Keep Load, View Code, and direct imports on the same source. Preserve the live console namespace and transcript when a bundled script returns or raises. Keep Palm screen and keyboard adaptation behind the supported `curses` APIs.

- Release safety: failed or cancelled CI must not prune the prior published release. Upload the candidate as a draft, download and byte-compare the single public PalmPy.prc with CI output, promote to Latest, verify the public download again, and only then prune earlier rolling releases in a separate success-only step. Serialize runs on each ref instead of cancelling running publication. Never delete the latest or manually named releases. A failed candidate draft may remain until a later successful cleanup.

- Use master as the sole development branch. The original upstream archive commit cb9c46b274a3eb114c114f55e23d859885c8f68b is preserved as an ancestry-only merge parent; do not import its newer source tree or change the pinned MicroPython 1.29.0 baseline. Native time/datetime: fixed-width host callback ABI, real Palm clock on hardware, deterministic time fixture in CPU tests. Physical console prompt alignment and exception output observed working; native clock hardware validation pending.

- Keep PalmPy launcher icon families 1000/1001 in 1/2/4/8 bpp for monochrome and color Palm OS. Generate the small, hand-retouched pixel maps reproducibly with launcher_icons.py, compile with PilRC, verify both families in the public PRC, and retain only PalmPy.prc as the release asset.

- Numeric parity: master enables double precision, MPZ (16-bit digits), complex, math/cmath. Compile pinned LLVM compiler-rt sources for the same m68000 soft-float ABI, never link a precompiled later-CPU libgcc or host libm. Keep the 32 KiB GC heap, check all six bank limits and total Palm dynamic memory requirements, and gate releases on shared CPython/68000 tests. Approximate decimal formatting may differ from CPython. Physical testing pending.

- Build 29 numeric PRC passed CI but failed on physical TRGpro at startup. Keep immutable code banks in temporary feature storage (FtrPtrNew/DmWrite/FtrPtrFree on OS 3.1+), never write directly to storage or mutate installed PRC resources. Writable data/BSS, 32 KiB GC heap and execution stack stay dynamic. Model constrained dynamic allocations and code-storage protection in CI; real hardware validation remains necessary.

- On classic Palm handhelds, Phone Book (hard2) and To Do (hard3) act as left/right when a curses screen enables keypad; intercept before SysHandleEvent or Palm launches another app and closes the VM. Preserve up/down rocker and normal app-button behavior outside keypad mode. Keep the production classifier covered by test_screen_keys.c; retest on physical hardware.

- Real-device evidence as of December 5, 2026: TRGpro 8022A and Sony CLIÉ PEG-TJ37 both launched PalmPy and displayed math.pi correctly; TRGpro monochrome icon confirmed, ABC control visible on CLIÉ. Do not infer full API, keyboard-dialog, game-button, color-icon or Memo Pad validation from these screenshots. Document supported vs. tested separately. PalmSync Studio is an optional local WebUSB desktop utility, not a second PRC or full HotSync suite; Windows 11/TJ37 enumeration and install observed, backup and repeat handshake still under test.

- Keep native Palm pull-down menus and touch buttons equivalent across console, Load, source viewer and Python screen. Share handlers via menu_actions.h; new buttons require matching menu entries and resource verification. Do not draw over an active system menu; keep keypad gating and normal session semantics. Test on real Palm OS after CI.
- Stop uses the active console's Exec control during a long run. Use MicroPython's existing `KeyboardInterrupt` path and preserve the live session after an interruption from the prompt or Memo Pad. Keep Palm event polling bounded and preserve the curses event queue.

# PalmPy — Python 3 for classic Palm OS

PalmPy targets the TRGpro 8022A and Palm OS 3.5 using the upstream MicroPython v1.29.0 core.

## Build the native Python smoke app

Use an x86-64 Linux host with GNU Make, Python 3, `gcc-m68k-linux-gnu`, `libc6-dev-m68k-cross`, and the verified Palm GCC and PilRC downloads below. Point `PALMDEV` at the extracted PalmDev V3 bundle and `PILRC` at PilRC 3.2.

```sh
make -C ports/palmos native-probe native PALMDEV=/path/to/palmdev_V3 PILRC=/path/to/pilrc
```

- `build/native-probe/runtime/PalmPyRuntimeSmoke.prc` displays the output of one built-in Python script. The script exercises arithmetic, Python and C exception handling, and garbage collection with a 32 KiB heap.
- `build/native-probe/PalmPyAbi.prc` is a smaller native test of resource loading, writable globals, initialized pointers, and the Palm SDK calling convention.

The build checks the application header, required resources, code banks, and relocation metadata in each PRC. The launcher links against Palm OS traps and uses the 16-bit SDK C ABI. The interpreter uses a 32-bit C ABI and links without Linux libraries or system calls. It is copied into separately allocated, relocated banks. The launcher uses a separate 12 KiB interpreter stack and captures Python's output for a Palm alert. This milestone runs the built-in smoke script on launch.

### Verification

- **Physical TRGpro 8022A — passed, December 4, 2026.** Owner photo shows the native MicroPython 1.29.0 greeting, big-endian m68000, 32,768-byte GC heap, arithmetic/exception/GC success, and the deliberate exception crossing the C boundary. Owner confirms tapping OK returns to the launcher. Device has a replacement Palm III front casing; it is a TRGpro. Installed ROM version, free dynamic heap, exact installed artifact hash, and repeated launch have not been recorded.

- Palm m105, Palm OS 3.5.1: installed and ran the native `PalmPy.prc`. Its alert showed the version, 32 KiB heap, greeting, arithmetic, exception, and GC results. Tapping OK returned to the launcher. A second launch passed the same checks. [CloudpilotEmu 2.3.0](https://github.com/cloudpilot-emu/cloudpilot-emu/releases/tag/2.3.0).
- A separate Palm V emulator session reached the startup-failure alert. Its cause remains unverified. The physical TRGpro subsequently passed; its ROM and free dynamic heap still need to be recorded.
- Both packaged PRCs passed Unicorn 2.1.4 with the original 68000 CPU model and synthetic Palm traps. The test repositions the launcher and payload, checks the exact output, and forces each allocation to fail in turn to check cleanup. [PalmPy GitHub Actions run](https://github.com/ARMoir/PalmPy/actions/runs/47394950582).
- The locally tested Python PRC was 106,379 bytes with 10 resources and 3,320 absolute fixups. The three banks use 23,412, 53,768 and 47,776 bytes of dynamic memory, plus alignment and a 12,288-byte stack. Its SHA-256 is `56a96a6c0f53d141b6a7297e1c0b7772f6278a519552721f8c2c4824250266aa`.

## Build the native smoke test

Install classic PRC-Tools, PilRC, and Palm OS 3.5 SDK (see AGENTS.md). Run palmdev-prep after installing the SDK. With tools on PATH:

    make -C ports/palmos smoke
    python3 ports/palmos/verify_prc.py ports/palmos/build/PalmPySmoke.prc

The smoke application displays whether a 32 KiB dynamic heap allocation succeeded; it frees the block before showing the alert. Install PalmPySmoke.prc via HotSync or an emulator. Tap OK to return to the launcher. Report the ROM version and whether allocation succeeded.

CI uses the legacy PRC-Tools container and SDK revisions recorded in [the last successful master build before the workflow cleanup](https://github.com/ARMoir/PalmPy/actions/runs/47388997207). The GitHub workflow retains smoke PRCs as internal artifacts only.

## Modern compiler and interpreter

The GCC 9.1 Palm build adds `__raw_inline__` for SDK trap wrappers. The patch set also changes pointer returns to A0, with corresponding adjustments for Palm's 16-bit `int` ABI. The compiler and SDK wrappers must agree on the ABI, including stack argument widths. [GCC 9.1 announcement](https://www.reddit.com/r/Palm/comments/fu5870/announce_new_gcc_or_palmos/) · [MacPorts build recipe and patches](https://github.com/macports/macports-ports/tree/master/palm/m68k-palm-elf-gcc).

The prebuilt Linux compiler from Palm2000 is distributed in the [PalmDev V3 bundle](https://palm2000.com/storage/files/17-file-palmdev_V3.zip), SHA-256 `9c624db70a2edd87a281871d175bb968c618b13bae61fbdc6a576abeb26bca6c`. Its example packages vectors, text, and read-only data, leaving writable `.data` and `.bss` out of the PRC. A VM needs initialized pointers as well as writable state. [Palm2000 build example](https://palm2000.com/articles/17).

The downloaded Palm GCC 9.1 compiles the launcher and ABI probe. In 32-bit C mode, it crashes during RTL expansion of upstream `py/gc.c` and `py/mpprint.c` with `-m68000 -Os`. The interpreter is therefore compiled with the regular GNU m68k cross-compiler and linked as a freestanding payload. CI extracts PilRC 3.2 from the [archived Ubuntu amd64 package](https://old-releases.ubuntu.com/ubuntu/pool/universe/p/pilrc/pilrc_3.2-3build1_amd64.deb), SHA-256 `20f117743fcb0c18d96e11de74ce8a234cb5819634b71af28820c0b61853b07f`.

Classic PRC-Tools creates `code 0` and `data 0` resources and, when needed, `rloc 0` relocations. Its startup loads additional code resources and uses entries in the A5-relative globals for intersegment calls. The 68000's direct PC-relative addressing and Palm OS's per-resource size limit make this a linker and startup problem as well as a packaging problem. A modern alternative would pair GCC's `-msep-data` A5-relative option with a compatible ELF-to-PRC packager and startup. [PRC-Tools resource limits and multisegment design](https://prc-tools.sourceforge.net/cgi-bin/info/special%2Bprojects.html) · [PRC-Tools resource generator](https://github.com/jichu4n/prc-tools-remix/blob/master/prc-tools-2.3/tools/binres.cpp#L588) · [GCC 9.1 m68k A5 implementation](https://github.com/gcc-mirror/gcc/blob/releases/gcc-9.1.0/gcc/config/m68k/m68k.c#L588).

The X68000 port is a useful reference for pointer-sized integer types, four-byte object alignment and conservative register and stack scanning. It uses a v1.25.0 fork and Human68k's executable format and toolchain. PalmPy keeps the upstream v1.29.0 core. [X68000 port and build instructions](https://github.com/yunkya2/micropython-x68k/blob/port-x68k/ports/x68k/README.md) · [X68000 port configuration](https://github.com/yunkya2/micropython-x68k/blob/port-x68k/ports/x68k/mpconfigport.h).

Palm documents a 256 KiB dynamic heap on OS 3.5 devices with at least 4 MB of physical RAM. System and application allocations share that heap, and `MemPtrNew` limits each chunk to just under 64 KiB. PalmPy caps each interpreter bank at 60 KiB. [Palm OS Memory Manager](https://palm.wiki/development/docs/601/PalmOSReference/MemoryManager.html) · [Palm OS heap sizes and layout](https://palm.wiki/development/docs/601/PalmOSCompanion/Memory.html).

## Supporting 68000 CPU test

Run the same Python smoke script locally with GNU Make, Python 3, the GNU m68k cross-compiler and its headers, and `qemu-m68k` 7.2 or newer.

```sh
make -C ports/palmos/m68k-smoke -j2 test
```

This test runs a freestanding big-endian ELF under QEMU's `m68000` CPU model. A Linux adapter supplies process startup, output, and exit. It checks the interpreter and CPU ABI independently of the native Palm launcher and resources. The local run passed with GCC 9.4.0 and QEMU 7.2.22. QEMU 4.2.1 on the same host crashed before executing the ELF.

## Acceptance gates

- M0: build valid application PRC; verify launch/exit and 32 KiB allocation on real Palm OS.
- M1: verify the modern toolchain, 68000 ABI, writable state, and segmented code.
- M2: execute real MicroPython source on Palm OS with print, arithmetic, exceptions, GC, and low-memory failure handling. Start with a 32 KiB GC heap.
- M3: native 160x160 editor and REPL with Graffiti support; persistent scripts.
- M4: JSON and TRGpro-specific CF support; later Palm OS VFS as separate backend.

No success on these gates is assumed before actual compilation and runtime tests.

## Experimental native editor

Build with `make -C ports/palmos editor PALMDEV=/path/to/palmdev_V3 PILRC=/path/to/pilrc`. Install only `build/native-probe/editor/PalmPy.prc` (creator PyEd). The console opens directly with Exec, Load, Help, Reset and Done. Scripts run in the interactive VM. The output window retains up to 1,023 bytes and indicates truncation.

During a longer console or Memo Pad run, Exec becomes Stop. The launcher polls for the Stop tap or Ctrl+C between VM branches and during `time.sleep()`. The VM delivers MicroPython's preallocated `KeyboardInterrupt`. An uncaught interrupt returns to the same session, with an interrupt notice even if earlier output filled the buffer. The QEMU test covers both input modes, a caught interrupt, and interruptible sleep.

On a Palm m105 running Palm OS 3.5.1 in CloudpilotEmu, Stop interrupted a prompt loop, a loop launched through the Memo Pad browser, a loop that filled the output buffer, and `time.sleep(30)`. The session retained its variables. Ctrl+C interrupted a prompt loop, and Home exited a running script cleanly.

The Load browser opens the Memo Pad DATA/memo database read-only, scans public records marked with a first line `# filename.py`, and reopens the selected record by unique ID. View Code supports up to 8192 bytes, including the canonical sources for the bundled modules. Memo programs use ordinary file-input execution.

The portable module expansion uses the same upstream C sources as PY86 where possible; the Palm linker places extension and stream code in the first bank to maintain the existing per-resource limit. Keep the integer-only VM and 32 KiB heap until soft-float and big integer support can be measured. The existing native smoke/ABI tests and the new CPU-side module tests gate publishing. The Load/Memo Pad build at 52440ce passed CI; the module expansion requires separate hardware validation.

### Inherited tag cleanup
The upstream-tags.tsv inventory records the original upstream tag names, object IDs and object types before cleanup. Once a new full PalmPy release is published and verified, CI deletes only inventoried inherited tags whose object IDs still match and which have no GitHub release attached. PalmPy release tags, branches and upstream repository refs are unaffected. MicroPython's pinned 1.29.0 source and compile-time version constants are unchanged.

Console form 2200 draws wrapped transcript lines using Palm font metrics and positions the editable input at the prompt. Scroll history hides input until returning to the bottom. Load runs scripts in the current interpreter and memo output stays inline.

Clock, Snake, benchmark and bench_screen are frozen Python source modules. The console invokes each module's `run()` function in the existing session, and View Code displays the same source. The `curses.wrapper()` subset provides a 14-row, 22-column screen and translates Palm controls into standard key codes. The wrapper restores the console after exit or a Python exception. The 68000 test checks benchmark checksums and exactly 60 screen refresh calls, as well as that Clock and Snake draw, a callback exception closes the screen, and console variables survive.

Both examples ran unchanged in a CPython terminal. On a Palm m105 with Palm OS 3.5.1 in CloudpilotEmu, both opened from Load and returned to the same console. A separate console test exercised arrow input, a nested screen error, and an exception raised from inside a screen callback. Physical validation of this console revision is pending.

Release hardening: candidates are uploaded as drafts and checked against CI SHA256 sums before promotion to Latest. A separate success-only cleanup rechecks the latest release before deleting prior rolling tags/releases. In-progress workflows are no longer cancelled by new pushes on the same ref. Failed drafts may remain unpublished until the next successful build. The previous published build 19-1 was confirmed intact after the console compile failure.

Public releases now attach exactly one PRC: PalmPy.prc (the console-first app, creator PyEd, Palm database name PalmPy). Runtime smoke, ABI probe and classic smoke PRCs are internal artifacts. SHA-256 is recorded in release notes; draft and public downloads are byte-compared to CI output before pruning. The old PyPy diagnostic application can be removed separately on device.

Native clock integration: the fixed-width host callback uses Palm SDK TimGetSeconds, TimSecondsToDateTime and SysTaskDelay. Sleep uses one-second delay calls to avoid unresolved 32-bit multiply helpers in the freestanding launcher. The original native-clock branch passed emulated tests but failed Palm linking; this revision integrates with the current console-first launcher and must pass CI before release. The current time tuple has nine fields, Monday=0, day of year and unknown DST (-1); datetime uses zero microseconds. Only integer-second sleep and current-time lookup are supported.

Launcher artwork: the public PalmPy application uses native tAIB icon families 1000 (22x22) and 1001 (15x9) at 1-, 2-, 4-, and 8-bit depth. The monochrome and color pixel maps are derived from the Python-inspired design, retouched for the small LCD; intermediate variants use grayscale. PilRC encodes native bitmap families from generated BMPs. Palm OS selects a supported depth; no runtime detection or extra application is needed. The PRC verifier checks dimensions and all family links/depths. Device appearance still needs testing.

Numeric expansion: run `bash ports/palmos/fetch-softfloat.sh ports/palmos/build/llvm-softfloat` before the local native/CPU builds, or set SOFTFLOAT_DIR to the pinned compiler-rt/lib/builtins directory. The sources are LLVM 18.1.8 commit 3b5b5c1ec4a3095ab096dd780e84d7ab81f3d7ff (Apache-2.0 WITH LLVM-exception; license in checkout compiler-rt/LICENSE.TXT). Use the original MicroPython lib/libm_dbl sources (license in its README). Code banks 4/5 separate numeric code and libm, keeping original code/data/BSS banks 0–3. Preserve the 32 KiB GC heap. New native and emulator builds need validation; do not advertise on-device numeric support until tested.

Numeric build follow-up: the port-local math.h isolates the bundled musl kernels from glibc's private symbols and extended-precision typedefs; both builds use the binary32/binary64 software arithmetic ABI. The linker explicitly sets the numeric bank origins even when the ABI-only probe contains no numeric code. CI still gates publishing.

Physical TRGpro report: build 29 numeric expansion passes CI but fails launch with the generic memory/form alert. The bank inventory totals 227813 bytes before launcher stack/UI overhead; numeric code adds about 62 KiB. The new loader uses Palm OS 3.1+ temporary FtrPtrNew feature memory for immutable executable banks 0/1/4/5, DmWrite for copying and relocation, and FtrPtrFree for cleanup; writable data and BSS (including the GC heap) remain in dynamic RAM. No installed PRC resources are modified. Estimated relocated dynamic payload drops to 66841 bytes plus stack/UI. The native trap model imposes a 96 KiB dynamic limit and checks storage writes and cleanup; this is not a physical Palm ROM test. Older OS versions fall back to dynamic code allocation. Startup alerts identify the failing stage and report free dynamic bytes and largest block. Hardware confirmation pending.

### Real-device follow-up (December 4, 2026)
Build 30 (1950c83d4e811c1949e3469a60f8fe28b95c52cd; CI run 47433872645) passed every automated gate and was observed launching on the physical TRGpro 8022A. The user demonstrated `import math` and `print(math.pi)` producing `3.141592653589793`, and the monochrome launcher icon appeared correctly. This supersedes the pending hardware status above for startup, basic math import/constant display and the monochrome icon. Other numeric APIs, color/list icons and the current Memo Pad browser still need individual hardware verification. See the main README for the user guide.

Snake hardware feedback (December 4): rocker up/down worked but Phone Book and To Do launched their assigned Palm apps, ending the Python session. `screen_key_event` now consumes vchrHard2/vchrHard3 before SysHandleEvent when keypad is enabled, mapping to curses KEY_LEFT/KEY_RIGHT. Uncaptured application buttons and power remain system events. Host C regression checks command-modified and unmodified keys and normal behavior with keypad disabled; actual device retest pending.

### Sony CLIÉ and desktop transfer milestone (December 5, 2026)
The Sony CLIÉ PEG-TJ37 was observed running the console with the ABC control visible, aligned input prompt, and `import math` / `print(math.pi)` returning `3.141592653589793`. This extends real-device startup and basic numeric validation beyond the TRGpro to a later Palm OS 68K compatibility environment. The ABC keyboard revision f7758a43 passed CI; the screen capture demonstrates the control, not every dialog interaction. The PalmSync Studio revision 0b79b0e6 passed CI (run 47551926067) and was published as build 34. Its Windows 11 WebUSB/WinUSB device listing (62 databases) and PRC installation were hardware-tested on the TJ37; backup and consecutive-session reliability remain pending. See tools/PalmSyncStudio/README.txt for setup and known limitations. The current Snake key fix passed CI (run 47463203120); physical button retesting is pending. Continue to publish only the handheld PalmPy.prc; the desktop utility is optional source in tools/PalmSyncStudio.

Native pull-down menus: each of the four forms has a matching MBAR resource (2200/2300/2400/2500). Menu item IDs equal button IDs + 10000 and route through the existing dispatch via menu_actions.h; MenuHandleEvent is called in each form loop. The timed curses screen waits while another window obscures it and guards refresh to avoid drawing over menus. CI verifies every button has a menu equivalent and PRC verification requires all four MBAR resources. Physical Palm menu navigation and timeout behavior still require testing.

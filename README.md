# PalmPy

PalmPy targets classic 68K Palm OS with MicroPython v1.29.0. The first target is the TRGpro 8022A with a DragonBall EZ and Palm OS 3.5.

[![PalmPy build](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml/badge.svg?branch=master)](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml)

## Download and install

**[Download PalmPy.prc](https://github.com/ARMoir/PalmPy/releases/latest/download/PalmPy.prc)** — the single installable application. It opens the interactive Python console, with Load for bundled Clock and Snake and Python scripts from Memo Pad.

PalmPy.prc retains creator ID PyEd, replacing the former PalmPyEditor application. The old runtime smoke application (creator PyPy) may be deleted separately; it is not needed to run PalmPy. Diagnostic builds are retained only as CI artifacts.

See the [Palm port build and verification notes](ports/palmos/README.md) and [development instructions](AGENTS.md) for toolchain and ABI details.

## Development

Master runs dedicated PalmPy CI. The upstream development tip is retained in master history as a merge parent (cb9c46b274a3eb114c114f55e23d859885c8f68b), without importing its newer source tree; historical tag identities are archived in ports/palmos/upstream-tags.tsv. All public rolling releases contain only PalmPy.prc, with its SHA-256 in the release notes. Failed builds preserve the previous release.

## License and references

MicroPython is distributed under its upstream [license](LICENSE). Preserve upstream attribution and third-party licenses. See [original upstream README](README.upstream.md) for project information. Architectural references include [MicroPython X68000](https://github.com/yunkya2/micropython-x68k), [Pippy](https://github.com/retroprom/pippy), and [PRC-Tools Remix](https://github.com/jichu4n/prc-tools-remix).

## Development builds

[GitHub Releases](https://github.com/ARMoir/PalmPy/releases/latest) provides the latest verified application. Diagnostic PRCs remain in seven-day CI artifacts, not public releases. The historic native smoke run is [47394950582](https://github.com/ARMoir/PalmPy/actions/runs/47394950582).

The console startup banner follows PY86 and identifies Python 3 for Palm OS and the MicroPython version. Native MicroPython `help()`, `help(obj)`, `help('modules')`, and `dir(obj)` are enabled; the Help button executes `help()`. Standalone `exit()` and `quit()` close the console. The remaining DOS-style features (blocking `input()`, autocomplete, keyboard interrupt and automatic multiline continuation) need Palm-specific work. These changes require CI and device verification.

## Load programs from Palm Memo Pad

Use **Load** in the PalmPy console to browse Clock, Snake, and Python memos. In Palm Memo Pad, start a public memo with `# hello.py` and put Python source on the following lines. **View Code** shows the source, and **Run** executes it with output in the console. The browser reads marked public memos up to 8192 bytes and supports paging.

Clock and Snake are bundled Python modules. They use `curses.wrapper()` for the display and keyboard, and Clock reads `time.localtime()`. Use **Done** to return to the same console session with its variables, imports, and transcript. You can also launch them from the prompt with `import clock; clock.run()` or `import snake; snake.run()`.

Physical TRGpro 8022A testing on December 4, 2026 confirmed interactive console execution, native help, imports, list comprehensions, GC (31,808 bytes free, 30,720 after allocation, 31,776 after deletion/collection), and Clock and Snake rendering. Snake was reported functional but very slow. These results predate the Load browser.

## PY86 standard-library compatibility

PalmPy includes the upstream integer-compatible `json`, `errno`, `re`, `hashlib` (SHA-256), `random` (integer functions), `struct`, `array`, `collections`, and in-memory `io` modules, plus bytearray and basic slicing. The CPU regression uses an adapted module test. [modtest.py](ports/palmos/examples/modtest.py).

### Shared application compatibility
CPython is the behavioral reference for portable applications. Clock and Snake share the same Python source on PalmPy and CPython. PalmPy's `curses` subset supports `wrapper()`, arrow keys, character drawing, refresh, and timed keyboard input. PalmPy's `open()` currently raises `NotImplementedError` because there is no filesystem backend.

### Console-first interface
The editable command field follows the visible `>>>` prompt. Previous commands and output appear in a read-only, 4 KiB rolling transcript. **Reset** starts a fresh interpreter session.

### Native clock APIs
Palm OS clock services provide `datetime.datetime.now()` and `today()`, current-time `time.localtime()`, and whole-second `time.sleep()`. The datetime subset includes a validated constructor and fields. The CPU test uses a deterministic clock fixture.

### Numeric expansion (awaiting CI validation)
Master now enables software IEEE-754 double precision, math and cmath, arbitrary-precision MPZ integers, complex numbers, floating-point JSON and random. It uses MicroPython's bundled double-precision libm and pinned LLVM 18.1.8 compiler-rt arithmetic sources built with the 68000 target; no system libm or precompiled later-CPU libgcc is linked. Two extra executable banks hold numeric code. The 32 KiB GC heap is unchanged, but total Palm dynamic memory requirements increase. The shared regression covers numeric behavior under CPython and the emulated CPU. Decimal conversion uses MicroPython's approximate formatting mode; full CPython parity is not claimed. Successful CI and real-device testing are required.

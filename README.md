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

Use **Load** in the PalmPy console to browse Clock, Snake and marked Python memos. In the standard Palm Memo Pad, make a memo with a first line such as `# hello.py`, followed by ordinary Python source. Tap **View Code** to read the entire script, **Run** to execute it directly, with output shown in the console. Built-in examples use the existing cooperative native runner; View Code displays their actual Python source. The memo database is opened read-only, private/deleted/archived records are ignored, and scripts must fit within 8192 bytes. The list supports paging. No CompactFlash support or write-back yet. New browser and Memo Pad integration await CI and hardware validation.

Physical TRGpro 8022A testing on December 4, 2026 confirmed interactive console execution, native help, imports, list comprehensions, GC (31,808 bytes free, 30,720 after allocation, 31,776 after deletion/collection), and Clock and Snake rendering. Snake was reported functional but very slow. These results predate the Load browser.

## PY86 standard-library compatibility

The first expansion enables the upstream integer-compatible `json`, `errno`, `re`, `hashlib` (SHA-256), `random` (integer functions), `struct`, `array`, `collections`, and in-memory `io` modules, plus bytearray and basic slicing. The CPU regression uses an adapted [modtest.py](ports/palmos/examples/modtest.py). Availability is subject to successful CI and device testing. Floating-point JSON numbers, random floating-point functions, full math/complex/large integers, file-backed I/O, and the DOS-native `os`, `time`, `datetime`, `curses` and `open()` need further Palm-specific work. No claim of complete PY86 parity yet.

### Shared application compatibility
CPython is the behavioral reference for portable applications. The shared module regression now runs in CPython as well as the 68000 emulator, and publishing requires both tests. PalmPy's `open()` currently raises `NotImplementedError` because no filesystem backend exists. Native time/datetime and curses are the next targets; unchanged PythonClock and Snake across CPython, PY86 and PalmPy are acceptance goals, not yet completed.

### Console-first interface
PalmPy.prc opens the interactive console directly (same creator as the former PalmPyEditor.prc). The old standalone editor/output workflow is retired. The editable command field follows the visible >>> prompt; previous commands and output are rendered as a separate read-only transcript with a 4 KiB rolling buffer. Load lists bundled examples and marked Memo Pad programs with Run and View Code. Ordinary memo scripts execute in the current console session and show output inline. The cooperative bundled examples still use their native runner and reset the Python session on return to avoid allocating two runtimes at once. This UI change requires real-device validation.

### Native clock APIs
The native-clock work is integrated into the console-first application: `datetime.datetime.now()` / `today()`, basic validated datetime constructor and fields, `time.localtime()` for the current local time, and `time.sleep()` for whole seconds. These use Palm OS clock services; emulator tests use a deterministic fixture. This is a subset, not full CPython datetime/time parity; explicit timestamps, fractional sleep, and time.time() remain unsupported. Native build and device testing pending.

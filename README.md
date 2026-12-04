# PalmPy

**Python 3 for classic Palm OS devices.** Modern Python. Vintage Palm.

PalmPy is a native port of [MicroPython](https://github.com/micropython/micropython) targeting Motorola 68000-compatible Palm OS handhelds. It is not Pippy, an emulator, or a remote interpreter.

[![PalmPy native smoke](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml/badge.svg?branch=master)](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml)

## Status

Early development; no Python runtime yet. The native C smoke PRC compiled and passed structural validation in [CI run 47386795361](https://github.com/ARMoir/PalmPy/actions/runs/47386795361). It attempts to allocate and free 32 KiB of dynamic heap and displays an alert. Real-device execution has not been verified.

[Download the first smoke artifact](https://github.com/ARMoir/PalmPy/actions/runs/47386795361/artifacts/15866853038) (GitHub login may be required). Unzip and install PalmPySmoke.prc on a Palm OS emulator or device. Report the ROM version and alert result.

## Target

- TRGpro 8022A: DragonBall EZ, 16 MHz, 8 MB physical RAM, monochrome 160 x 160.
- Palm OS 3.5 initially; confirm exact ROM on hardware.
- MicroPython v1.29.0 stable baseline, with a native 68K interpreter and eventual standalone PalmPy.prc.
- Planned: REPL, script editor, Graffiti input, JSON, persistent scripts, and TRGpro CompactFlash support.

## Build and contribute

See [port build instructions](ports/palmos/README.md) and [development constraints](AGENTS.md). Classic PRC-Tools builds the initial smoke application; the interpreter will require a verified modern Palm-compatible compiler, ABI, stack and GC implementation.

`master` is the PalmPy development line. The imported upstream development tip is preserved at `upstream/master`; upstream release tags and Git history remain available. The original upstream README is preserved as [README.upstream.md](README.upstream.md). Unrelated upstream CI definitions were removed from master (recoverable from Git history). Only PalmPy CI runs from the active workflow directory. The imported daily Dependabot version-update configuration was removed to avoid unnecessary CI churn. A deliberate tag matching `palmpy-smoke-v*` publishes a smoke-only prerelease after CI succeeds; no runtime release is implied.

## Roadmap

- [x] Import upstream MicroPython and create native smoke port
- [x] Compile and structurally validate smoke PRC
- [ ] Validate smoke PRC on actual TRGpro and emulator
- [ ] Establish modern Palm OS compiler and verify ABI
- [ ] Execute native Python 3 with GC and exceptions
- [ ] Native REPL, editor and persistent scripts
- [ ] JSON and TRGpro CompactFlash access

## License and references

MicroPython is distributed under its upstream [license](LICENSE). Preserve upstream attribution and third-party licenses. See [original upstream README](README.upstream.md) for project information. Architectural references include [MicroPython X68000](https://github.com/yunkya2/micropython-x68k), [Pippy](https://github.com/retroprom/pippy), and [PRC-Tools Remix](https://github.com/jichu4n/prc-tools-remix).

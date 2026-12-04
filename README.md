# PalmPy

PalmPy targets classic 68K Palm OS with MicroPython v1.29.0. The first target is the TRGpro 8022A with a DragonBall EZ and Palm OS 3.5.

[![PalmPy build](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml/badge.svg?branch=master)](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml)

## Palm OS builds

**PalmPy.prc** is the native Python smoke app. On launch it runs a built-in script with a 32 KiB GC heap and shows the result in a Palm alert. It printed `Hello from PalmPy!` and passed the arithmetic, exception, and garbage collection checks in CloudpilotEmu on a Palm m105 running Palm OS 3.5.1. A separate emulated Palm V session showed the startup-failure alert. Physical TRGpro 8022A hardware validation passed on December 4, 2026: the full Python smoke output was displayed and tapping OK returned to the launcher. The exact ROM version and repeated-launch behavior remain unrecorded. [PalmPy workflow and build artifacts](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml).

**PalmPySmoke.prc** is the classic native C smoke app. It attempts to allocate and free 32 KiB of Palm OS dynamic memory and displays the result in an alert. CI compiled the app and verified its resources. ROM and TRGpro validation are pending. [Download the smoke build](https://github.com/ARMoir/PalmPy/actions/runs/47386795361/artifacts/15866853038) · [CI run](https://github.com/ARMoir/PalmPy/actions/runs/47386795361).

With classic PRC-Tools, PilRC, and the Palm OS 3.5 SDK installed, build and check the app with:

```sh
make -C ports/palmos smoke
python3 ports/palmos/verify_prc.py ports/palmos/build/PalmPySmoke.prc
```

See the [Palm port build and verification notes](ports/palmos/README.md) and [development instructions](AGENTS.md) for the modern toolchain, interpreter bring-up, and Palm OS ABI constraints.

## Development

`master` is the PalmPy development branch and runs the dedicated PalmPy workflow. `upstream/master` preserves the upstream development tip. Upstream release tags and history remain available. A `palmpy-smoke-v*` tag publishes a classic smoke prerelease after its build passes.

## License and references

MicroPython is distributed under its upstream [license](LICENSE). Preserve upstream attribution and third-party licenses. See [original upstream README](README.upstream.md) for project information. Architectural references include [MicroPython X68000](https://github.com/yunkya2/micropython-x68k), [Pippy](https://github.com/retroprom/pippy), and [PRC-Tools Remix](https://github.com/jichu4n/prc-tools-remix).

## Development builds

[GitHub Releases](https://github.com/ARMoir/PalmPy/releases) is the download location for rolling prereleases. Successful master builds publish the current PRCs and SHA-256 checksums, then remove previous automatically named rolling releases. The original hardware smoke baseline is preserved separately. New CI artifacts expire after seven days.

The experimental `PalmPyEditor.prc` has a native multiline field, Run, Clear, Output, Done and scrolling controls. It is a separate application (creator PyEd) and does not replace the smoke app. Each Run starts a fresh interpreter; source and output are limited to 1024 bytes. Scripts are not saved yet, and running code cannot yet be interrupted. Only try short terminating scripts. GUI execution has not been validated on hardware.

The editor adds a Console with a persistent interpreter session, expression results, Exec, Reset and Done; and Clock and Snake examples adapted from PY86. The clock uses the original ASCII artwork and Palm system time. Snake has on-screen directional controls. The console accepts a complete statement, expression or compound block; automatic continuation and completion are not implemented. Build and device UI verification are pending.

Historical hardware baseline: the original CI artifact remains at [run 47394950582](https://github.com/ARMoir/PalmPy/actions/runs/47394950582). To archive it under its exact historical source commit, a repository owner can create the tag `palmpy-hardware-smoke-20261204` at `64dede6b192eaf9ac96b8b4bc4f196d9fded8c09`; the release job will publish that existing tag. The default Actions token cannot create the historical tag when workflow files differ. Rolling release publishing does not require that tag.

The console startup banner follows PY86 and identifies Python 3 for Palm OS and the MicroPython version. Native MicroPython `help()`, `help(obj)`, `help('modules')`, and `dir(obj)` are enabled; the Help button executes `help()`. Standalone `exit()` and `quit()` close the console. The remaining DOS-style features (blocking `input()`, autocomplete, keyboard interrupt and automatic multiline continuation) need Palm-specific work. These changes require CI and device verification.

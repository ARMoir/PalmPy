# PalmPy

**Python 3 for Palm OS.** PalmPy brings MicroPython 1.29.0 to classic 68K handhelds and compatible later Palm OS devices. Write and run Python directly on the handheld, with an interactive console, native on-screen keyboard, reusable Memo Pad scripts, and built-in applications. Tested on both the TRGpro and Sony CLIÉ PEG-TJ37.

Write a quick calculation with Graffiti, keep a collection of reusable Python scripts in your memos, or explore Python right on your handheld. No desktop Python installation, network connection, or additional Palm libraries are required to run PalmPy.

[![PalmPy build](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml/badge.svg?branch=master)](https://github.com/ARMoir/PalmPy/actions/workflows/palmpy-smoke.yml)

**[Download PalmPy.prc](https://github.com/ARMoir/PalmPy/releases/latest/download/PalmPy.prc)** · [Getting started](#your-first-python-session) · [Memo Pad programming](#writing-and-running-programs-from-memo-pad) · [Supported modules](#python-features-and-modules) · [PalmSync Studio](#windows-11-usb-installation-palmsync-studio)

## Features at a glance

- **Interactive Python 3 console:** persistent variables and imports, inline output and tracebacks, scrollback, built-in help, and session reset.
- **Palm-friendly input:** Graffiti, ABC button for the native Palm keyboard, compatible physical keyboards, and hardware direction keys for keypad-enabled screen programs.
- **Memo Pad programming:** create scripts as ordinary memos, browse them with Load, inspect their source with View Code, and run them without converting them to PRCs.
- **Numerical computing:** double-precision floating-point arithmetic, `math`, `cmath`, arbitrary-precision integers, complex numbers, JSON and random-number functions.
- **Native services:** current local date/time, a lightweight `curses` screen and input API, garbage collection, and storage-backed executable loading for low-memory devices.
- **Built-in apps:** Clock, Snake and two performance benchmarks, with readable Python source and a shared CPython-compatible application design.
- **One PRC:** adaptive monochrome, grayscale and color launcher icons, bundled modules, and no separate runtime or editor installation.
- **Optional desktop companion:** PalmSync Studio for local USB application/database transfer on modern Windows.

## Download and install

**[Download PalmPy.prc](https://github.com/ARMoir/PalmPy/releases/latest/download/PalmPy.prc)** · [Release notes](https://github.com/ARMoir/PalmPy/releases/latest)

1. Download the single `PalmPy.prc` file.
2. Install it using your usual Palm Desktop/HotSync or PRC installation method.
3. Open **PalmPy** from the Palm OS application launcher.

The application includes both monochrome and color Python-style launcher icons. No separate runtime, editor, or module package is needed.

The same application package has been demonstrated on a TRGpro 8022A and a Sony CLIÉ PEG-TJ37. See [tested hardware](#hardware-and-development-status) for the scope of verification. Other compatible Palm OS devices may work, subject to available dynamic memory and OS support. Palm OS 3.1 or later is recommended for the storage-backed executable loader.

If upgrading from an older experimental version, the new PRC replaces PalmPyEditor (creator ID PyEd). The old runtime diagnostic (creator PyPy) can be removed separately. Back up important data before replacing installed databases.

## Windows 11 USB installation: PalmSync Studio

[**PalmSync Studio**](tools/PalmSyncStudio/) is an optional desktop companion for installing PRC applications and PDB databases over USB using a local browser interface. It uses WebUSB and the upstream [palm-sync](https://github.com/jichu4n/palm-sync) engine, avoiding WSL and the native Node.js libusb transport. Palm data stays local. The utility is independent of PalmPy and can also install other Palm OS software.

### WinUSB driver setup (Windows)

WinUSB is a Microsoft USB driver already included in Windows 10/11. For older Palm USB devices, you may need to associate the handheld's HotSync USB interface with WinUSB before Chrome or Edge can access it through WebUSB.

Use [Zadig (official download)](https://zadig.akeo.ie/) to install that driver association. No separate WinUSB download or Windows SDK is required.

1. Close Palm Desktop/HotSync Manager and any other USB tools using the handheld.
2. Connect the Palm with its USB sync cable or cradle and start HotSync so its USB device is visible to Windows.
3. Run Zadig, approving its administrator prompt. Select **Options > List All Devices** if the Palm is not shown.
4. Select only the Palm/Sony CLIÉ HotSync device or its correct USB interface. Verify the name and USB hardware ID in Device Manager if unsure. The tested Sony CLIÉ TJ-series device appeared as **Sony TJ**, USB VID:PID **054C:0169**; other models may have different IDs.
5. If the current driver is already WinUSB, leave it alone. Otherwise select **WinUSB** as the target driver (not libusbK or libusb-win32), then click **Install Driver** or **Replace Driver**.
6. Close Zadig, reconnect the Palm if needed, and initiate a fresh HotSync session for PalmSync Studio.

**Caution:** Do not replace drivers for unrelated USB devices, hubs, keyboards or mice. Replacing the Palm's legacy USB driver can prevent older HotSync software from using that connection. If you need the original software again, use Device Manager's driver rollback option where available, or reinstall its original compatible driver.

If the Palm disappears before driver installation, initiate HotSync again. If Chrome/Edge cannot open the USB device, check the assigned driver in Device Manager and close other USB sessions. These driver instructions apply to USB HotSync, not serial-only cradles.

References: [Zadig usage guide](https://github.com/pbatard/libwdi/wiki/Zadig) · [Microsoft WinUSB documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/introduction-to-winusb-for-developers).

### Quick start (Windows 11)

1. Follow the [setup instructions](tools/PalmSyncStudio/README.txt) to prepare Node.js and the palm-sync source checkout, and complete the [WinUSB driver setup](#winusb-driver-setup-windows) above if necessary.
2. Close other HotSync/USB sessions, then run `Start.cmd` from the PalmSyncStudio directory. Keep its console window open.
3. Open the local interface in Edge or Chrome. Select `PalmPy.prc` under **Install files**.
4. Initiate HotSync on the handheld, click **Install on Palm**, and choose the device in the browser USB picker.
5. Once installation completes, open PalmPy on the handheld.

The tool also lists internal databases and offers selected-database ZIP backup. Backups may contain private records; keep them secure. Database replacement is off by default. Enable it only with care, since it deletes the existing copy before writing.

**Verified December 5, 2026:** Windows 11 with WinUSB and browser WebUSB successfully listed 62 internal databases on the Sony CLIÉ PEG-TJ37, installed PalmPy in approximately three seconds, and launched the application. A consecutive HotSync handshake timed out; reset the connection or reopen the page between sessions if needed. Backup and other device combinations are not yet hardware-verified. This is a transfer utility, not a full contacts/calendar synchronization suite or SD card manager.

## Your first Python session

PalmPy opens directly to the Python console. Enter a command at the `>>>` prompt using Graffiti, the **ABC** button above the scroll controls to open the native Palm OS keyboard, or a compatible physical keyboard. Tap **Done** in the system keyboard dialog to return to the prompt, then tap **Exec**.

Try these commands one at a time:

```python
print("Hello from PalmPy!")
```

```python
x = 42
```

```python
print(x * 2)
```

Variables, imports, and functions remain available between commands in the same session.

| Control | What it does |
| --- | --- |
| **Exec / Stop** | Runs the current command. Changes to **Stop** during a longer run, including a script launched from Memo Pad. |
| **Load** | Opens the program browser for Memo Pad scripts and bundled examples. |
| **Help** | Displays the built-in Python help. |
| **Reset** | Clears the interpreter session and transcript. |
| **Done** | Closes PalmPy. |
| **ABC** | Opens the native Palm OS keyboard for the current command; returns from scrollback to the live prompt first. |
| **+ / -** | Scrolls backward and forward through console output; return to the bottom to enter more commands. |

Use `help('modules')` to discover available modules, `help(object)` to inspect an object, or `dir(object)` to list its attributes. Enter `exit()` or `quit()` as a standalone command to close the console.

Tap **Stop** or press **Ctrl+C** on a compatible keyboard to raise `KeyboardInterrupt`. An uncaught interrupt returns to the same prompt. Variables and imports created before the interruption remain available.

### Pull-down menus

Open the native Palm menu using the Menu silkscreen button, or tap the form title on supported Palm OS versions. All existing buttons remain available.

| Screen | Menu commands |
| --- | --- |
| Console | Python: Execute, Load Program, Reset Session, Done; View: Keyboard, Scroll Up/Down; Help: Python Help |
| Program browser | Program: Run, View Code, Done; View: Previous/Next Page |
| Source viewer | View: Scroll Up/Down, Done |
| Python application screen | Screen: Up, Down, Left, Right (when keypad is enabled), Done |

Console menu shortcuts use the Palm command stroke followed by E (Execute), L (Load), K (Keyboard) or H (Help). Menus use the same actions as the buttons, preserving the current Python session unless Reset or Done is selected. Interactive screen programs pause their timed input while the menu obscures the screen. Device verification of the new menus is pending.

## Writing and running programs from Memo Pad

**Memo Pad is your Python program library.** You can write and edit scripts using Palm OS's built-in Memo Pad, then run them from PalmPy without installing another application or converting them to PRCs.

### Create a program

1. Open the Palm OS **Memo Pad** application and create a new memo.
2. On the very first line, enter a Python filename as a comment, such as `# hello.py`. Include the space after the hash.
3. Write normal Python code on the following lines. Preserve indentation for loops, functions, and other blocks.
4. Save the memo using Memo Pad's normal controls. Leave it non-private.

For example, copy or type the entire following block into a single memo:

```python
# hello.py
name = "Palm"
for i in range(3):
    print("Hello,", name)
```

### Run it

1. Open PalmPy and tap **Load**.
2. Select `hello.py` in the program list.
3. Tap **View Code** to inspect the script, or **Run** to execute it.
4. The script runs in the current console session. Printed output and Python errors appear in the transcript.

To change a program, edit its original memo in Memo Pad and reopen the program browser. PalmPy reads memos without modifying them. View Code is read-only; it is not a separate editor.

The browser displays Clock, Snake, CPU Benchmark and Screen Benchmark plus up to four matching memos per page. Use **Prev** and **Next** when more programs are available. PalmPy accepts up to 8,192 bytes of source per memo, including the filename comment; your version of Memo Pad may impose a smaller limit. Private and deleted memos are excluded. A memo without the filename marker is not listed.

You can also transfer Python source into Memo Pad using a compatible desktop memo synchronization tool. Keep each script in its own memo. A memo's filename is a browser label, not a filesystem path: ordinary `import hello` does not yet load arbitrary memo scripts.

### Benchmark programs

The [CPU benchmark](ports/palmos/examples/benchmark.py) and [screen benchmark](ports/palmos/examples/bench_screen.py) are also ordinary Memo Pad programs. Open each source file and copy it in full into a separate non-private memo, including its first-line filename comment. Each fits within the classic Memo Pad 4 KiB limit. Existing versions of PalmPy can run these memos without an upgrade; new builds also include both under **Load**.

- **CPU Benchmark** times 100,000 integer iterations, 2,000 square roots and 5,000 short list allocations, reporting elapsed time and a deterministic checksum for each.
- **Screen Benchmark** draws and refreshes 60 fixed-size text frames, using eight rows of 16 characters, then returns to the console. It measures the guest curses workload, not the physical display frame rate.

PalmPy's current time API reports whole seconds, so a short task may report `<1 s (clock resolution)`. On CPython the same scripts use the monotonic clock. Run the same source and counts in each configuration; shorter elapsed times are better. On an emulator, also time the entire run externally because guest time may not track wall time exactly. The CPU test can take a while on original 16 MHz hardware; use Stop as needed. Compare balanced/fast CPU mode and 480x720/320x480 display profiles on PalmOS Dell. Screen drawing dimensions stay fixed across profiles.

The scripts are read-only to PalmPy: installing/updating the application does not create, replace or delete any Memo Pad records.

### More programs to try

A pocket calculator:

```python
# calculator.py
import math

radius = 5
print("Area:", math.pi * radius ** 2)
print("Square root:", math.sqrt(2))
print("Factorial:", math.factorial(10))
```

A date and time utility:

```python
# today.py
import time

year, month, day, hour, minute, second = time.localtime()[:6]
print("%04d-%02d-%02d" % (year, month, day))
print("%02d:%02d:%02d" % (hour, minute, second))
```

## Built-in applications

Tap **Load** and choose one of the included Python programs. You can inspect their source using **View Code**.

- **Clock** — an animated text-mode clock using the Palm's system time.
- **CPU Benchmark** and **Screen Benchmark** — fixed workloads for comparing interpreter and drawing performance. Both can also be copied into Memo Pad as described above.
- **Snake** — a playable text-mode game. Use the on-screen direction buttons, rocker up/down, Phone Book (left) and To Do (right), or supported keyboard arrow keys. The two app buttons are captured while a Python screen has keypad enabled, and work normally outside it. Hardware validation of this button fix is pending. Performance on original hardware is still being improved.

Tap **Done** on the application screen to return to the console. These programs use the same interpreter session, so existing console variables remain available.

They can also be launched directly:

```python
import clock
clock.run()
```

```python
import snake
snake.run()
```

The [Clock](ports/palmos/examples/clock.py) and [Snake](ports/palmos/examples/snake.py) sources are included in this repository and are designed to run unchanged in a compatible CPython terminal and PalmPy.

## Python features and modules

PalmPy uses modern MicroPython, not an older Python 1.x or 2.x interpreter. It supports standard Python syntax, functions, classes, exceptions, lists, dictionaries, comprehensions, arbitrary-precision integers, double-precision floating-point numbers, and complex numbers within the limits of available memory.

| Module | What you can use it for |
| --- | --- |
| `math` | Trigonometry, logarithms, square roots, constants, factorials and other numerical functions. |
| `cmath` | Complex-number mathematics (MicroPython subset). |
| `random` | Random numbers, selections and integer ranges. |
| `json` | Encode and decode Python data, including floating-point numbers. |
| `time` | Current local time and whole-second sleep. |
| `datetime` | Current date/time, basic datetime construction and fields. |
| `curses` | Text-mode screen drawing, keyboard input and interactive applications (subset). |
| `re` | Regular-expression matching, searching and substitution. |
| `hashlib` | SHA-256 hashing. |
| `struct`, `array` | Binary data and typed arrays. |
| `collections`, `io` | Named tuples and other supported collections; in-memory streams. |
| `sys`, `gc`, `errno` | Interpreter information, memory management and error constants (supported subsets). |

The [shared module regression](ports/palmos/examples/modtest.py) demonstrates many of these APIs. CPython is the compatibility reference, with shared application portability across PalmPy and [PY86](https://github.com/ARMoir/PY86) as a development goal. MicroPython is a subset of CPython; not every desktop standard-library function or package is included.

### A quick numerical demonstration

```python
>>> import math
>>> print(math.pi)
3.141592653589793
>>> print(2 ** 100)
1267650600228229401496703205376
>>> print(abs(3 + 4j))
5.0
```

The math import and displayed value of pi have been confirmed on both the physical TRGpro and Sony CLIÉ PEG-TJ37. The large-integer and complex-number examples are supported by automated CPU and native runtime tests; these particular console examples have not yet been independently confirmed on the handhelds.

## Tips and current limitations

- The Python heap is 32 KiB. Keep programs and data small. `import gc; gc.collect(); print(gc.mem_free())` reports available Python heap memory, not total Palm storage.
- The console accepts up to 512 characters per command, retains a rolling 4 KiB transcript, and captures up to 1,023 bytes of output per execution. Long output is truncated; use shorter printouts.
- Enter a complete indented block before tapping Exec. Automatic multiline continuation and general blocking `input()` are not implemented.
- Stop checks for input during Python loops and `time.sleep()`. Other native operations can delay the interrupt until the next Python check. Interactive screen programs accept input through their own controls.
- Memo Pad scripts are read-only to PalmPy. Console variables and functions are not saved when the interpreter is reset or closed. Save reusable source in Memo Pad.
- Persistent file access via `open()`, arbitrary file/module imports, `os` filesystem access and package installation are not implemented.
- The time and datetime modules provide a limited native-clock subset, not full CPython date/time support. Floating-point formatting uses MicroPython's approximate conversion mode.
- If PalmPy reports a startup memory error, note the reported initialization stage, free dynamic bytes and largest free block when reporting an issue. Free storage and free dynamic heap are different resources on classic Palm OS.

## Hardware and development status

PalmPy has now been demonstrated on two generations of Palm handhelds. The interpreter is compiled for the 68000; later ARM-based Palm OS devices can run it through their 68K compatibility environment. This is not a separate native ARM build.

| Device | Environment | Observed on real hardware |
| --- | --- | --- |
| **TRGpro 8022A** | DragonBall EZ, Palm OS 3.5, monochrome | Console startup and execution, imports, exceptions, help, garbage collection, `math.pi`, monochrome launcher icon; Clock and Snake rendering and rocker up/down in earlier builds. |
| **Sony CLIÉ PEG-TJ37** | Later color Palm OS handheld, 68K compatibility environment | WebUSB database listing and PRC installation, successful console launch, correctly aligned prompt, ABC control visible, `import math` and `print(math.pi)` producing `3.141592653589793`. |

The TRGpro math and monochrome icon demonstration was recorded December 4, 2026 ([build 30 CI](https://github.com/ARMoir/PalmPy/actions/runs/47433872645)). The Sony CLIÉ demonstration was recorded December 5, 2026. The ABC keyboard revision and PalmSync Studio addition both passed CI ([keyboard build](https://github.com/ARMoir/PalmPy/actions/runs/47551014163), [PalmSync Studio build](https://github.com/ARMoir/PalmPy/actions/runs/47551926067)).

### Recent milestones

| Progress | Status |
| --- | --- |
| Storage-backed executable loader | Confirmed startup and basic math on physical handhelds. |
| Double-precision math, complex numbers, large integers | CI passed; math import and pi display hardware-confirmed on both devices. |
| Native ABC keyboard button | Implemented and CI passed; visible on the Sony CLIÉ console. Full keyboard-dialog behavior still needs explicit hardware verification. |
| Phone Book / To Do as left / right | Implemented in the shared curses keypad handler; host regression and CI passed. Physical retest pending. |
| Adaptive launcher icons | All bitmap families checked in CI; monochrome appearance confirmed on TRGpro. Color/list variants still need visual verification. |
| Memo Pad program browser | Implemented; read-only Load, Run, and View Code. Current revision still needs individual hardware verification. |
| PalmSync Studio | Sony CLIÉ enumeration and installation hardware-confirmed; backup and consecutive-session reliability remain under test. |

Automated tests cover interpreter behavior, native PRC resources, numeric arithmetic, key classification and memory allocation through emulated CPU and modeled Palm traps. Passing CI is not a guarantee of full compatibility with every Palm OS model. The latest successful PRC is always available from [GitHub Releases](https://github.com/ARMoir/PalmPy/releases/latest).

The loader keeps executable code in temporary Palm storage memory where supported, reducing dynamic heap pressure while retaining the 32 KiB Python heap. This is particularly important on early Palm devices.

## Development and contributions

- [Build instructions and architecture](ports/palmos/README.md)
- [Development guidelines](AGENTS.md)
- [GitHub Actions](https://github.com/ARMoir/PalmPy/actions)
- [Report an issue](https://github.com/ARMoir/PalmPy/issues)

Development takes place on `master`. CI compiles the native PRC, runs 68000 CPU and modeled Palm trap tests, and checks shared Python behavior under CPython. Each successful rolling release contains only PalmPy.prc; failed builds preserve the previous release. Diagnostic PRCs remain internal CI artifacts. The original upstream development tip and historical tag identities are preserved in Git history and [the tag inventory](ports/palmos/upstream-tags.tsv).

## License and references

PalmPy is based on MicroPython, distributed under the upstream [license](LICENSE). See the [original upstream README](README.upstream.md), bundled [double-precision libm license](lib/libm_dbl/README), and [port build notes](ports/palmos/README.md) for third-party arithmetic sources and attribution.

Related projects: [PY86](https://github.com/ARMoir/PY86), [MicroPython X68000](https://github.com/yunkya2/micropython-x68k), [Pippy](https://github.com/retroprom/pippy), and [PRC-Tools Remix](https://github.com/jichu4n/prc-tools-remix).

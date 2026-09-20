# Reconstructed source

An attempt at the C the original author wrote, recovered from the ROM.

## What is and is not recoverable

The binary contains the *structure* of the program. It does not contain identifiers,
comments, whitespace, or the division into files. So:

| recoverable from the image | not in the image |
|---|---|
| control flow, expressions, operator choice | the author's names for anything |
| which variables exist and their addresses | their real names and types |
| declaration order within a module (via the C51 init table) | the original file names |
| the grouping of variables into modules | the original comments |
| argument passing and whether a function is `static` | macro vs. function, `#define`d constants |
| storage classes (`data` / `xdata` / `bit` / `code`) | header layout, include structure |

Names here are the analysis names from `FIRMWARE-ANALYSIS.md`. They describe what the code
does, which is the most that can honestly be claimed.

## How the module split was derived

It is not a guess. Keil C51 emits one initialisation record per initialised variable, **in
declaration order within each module**, and BL51 allocates XDATA in that same order. The init
table at `CODE:024E`–`03B0` therefore preserves the module grouping of the globals (see
section 17 and 18 of the analysis). Functions were then assigned to the module that owns the
variables they touch. Where a function touches several modules' variables it is placed with
the subsystem it belongs to functionally, and that is flagged in a comment.

`Keil C51 runtime` functions (`?C?ICASE`, `?C?IMUL`, generic-pointer loads, …) are **not**
reconstructed: they are library code linked in by BL51, not part of this program's source.

## Fidelity

This is a *reading* reconstruction, not a rebuild. It is written to compile, and the shared
header is the one the SDCC self-test already exercises, but **it has not been compiled to a
byte-identical image and almost certainly would not produce one**. Compiler version, optimiser
settings and register allocation are not recoverable.

Where the original clearly contained something odd — a dead shift, a variable that is written
and never read, a parameter that was dropped — it is reproduced rather than tidied away, with
a comment. Tidying it would misrepresent the source.

Anything inferred rather than read off the image is marked `RECONSTRUCTION:` in a comment.

## Coverage

All 93 non-library functions in the ROM are reconstructed, in 13 modules:

| file | what it holds |
|---|---|
| `main.c` | reset path, 25 ms loop, timebase, watchdog |
| `inputs.c` | the three isolated inputs, service jumper, factory relay test |
| `outputs.c` | flag pairs to relay pins, the shadow, service override |
| `heater.c` | time-proportional PI control |
| `temperature.c` | NTC acquisition and linearisation |
| `schedule.c` | the 24 h programme timer, fragrance dosing, option relay |
| `clock_nvram.c` | M48T02 clock, validation, factory defaults |
| `panel_i2c.c` | bit-banged I2C on port 1 |
| `eeprom_i2c.c` | bit-banged I2C on port 5 |
| `panel.c` | keyboard, display driver, LED packing, screen selection |
| `display.c` | the six renderers |
| `ui.c` | dispatch, key handling, all the editors |
| `service.c` | the installer menu |

The nine Keil C51 runtime routines at `0x263E`-`0x2790` are deliberately absent:
they are library code BL51 linked in, not part of this program.

A few ROM symbols are named differently here, because the Ghidra name describes
where the code sits rather than what it is:

| Ghidra | here | why |
|---|---|---|
| `RTC_CheckValid_SetF06` | `Nvram_SetValid` in `clock_nvram.c` | a shared tail reached from two places, i.e. a function |
| `Prog_DriveMatrixAndDispatch` | same, but `Prog_AddWithinHour` / `Prog_ClampToFloor` are split out | the same sequence appears in three editors |

## What this is not

It has not been compiled to a byte-identical image and would not produce one.
Where a behaviour looked like a mistake it was reproduced rather than fixed,
with a comment - the `/11` divider in `main.c` and the sequential-`if` NTC
segments in `temperature.c` are the two worth knowing about.

## Building

```
cd src && make
```

Needs SDCC (`brew install sdcc`). `make bin` also writes a flat binary.

The sources are written in Keil C51 dialect, which is what the firmware was
built with. SDCC spells the same concepts differently, so `dgplus.h` emits the
declarations both ways and selects on `__SDCC`; the two branches describe
exactly the same memory map. For the SDCC build the SFRs come from its own
`<mcs51/sab80515.h>`, which agrees with the corrected C515 map on every
register this firmware touches.

### What the build proves, and what it does not

It compiles clean with no warnings and links into a 32 KiB image with the
XDATA window over the 2 KiB TimeKeeper, so the reconstruction is well-formed C
describing a self-consistent program.

| | bytes |
|---|---|
| original image | 10128 |
| SDCC rebuild | 10215 |

Within 1 %. That is a reassuring number and it is worth very little: **the
image does not actually run.** Simulating it (see `../sim/`) shows it restarts
forever during start-up, because SDCC places its stack at 0x24, inside the
firmware'''s own globals at 0x08-0x7C. The fault is in the build layout rather
than the C, and it is not yet fixed; `sim/README.md` has the diagnosis.

Let that stand as the moral: equal size is not equal behaviour, and a clean
compile is not a working program. **Do not burn this image into a machine.**

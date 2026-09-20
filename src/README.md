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

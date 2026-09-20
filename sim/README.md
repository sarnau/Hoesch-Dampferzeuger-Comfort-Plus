# Simulating both images and comparing them

`make compare` runs the original ROM and the compiled reconstruction in uCsim
(`s51`, which ships with SDCC) and reports whether they behave the same.

Both images place every variable at the same address — that was checked against
the Ghidra symbol table, 359 declarations — so their IRAM and XDATA can be
compared **directly, byte for byte**, not merely through their outputs. The two
runs are synchronised on entry to `Watchdog_ServiceAndCheck`, which executes
exactly once per main-loop pass at the same point in the sequence in both.

## What the model does and does not include

uCsim has no C515, so the runs use its 8052. The C515-only SFRs — `ADCON`,
`ADDAT`, `DAPR`, `IEN1`, the watchdog bits — become plain memory cells, and
`P4`/`P5` behave as latches, which is enough for the relay port to read back the
way `Watchdog_ServiceAndCheck` expects. There are no I²C slaves, so nothing
acknowledges, and no NTC, so the ADC reads zero.

That is a crude machine, but it is the **same** crude machine for both images,
and the comparison is between them rather than against silicon. The firmware
then runs in a well-defined worst case: no keys, a stuck ADC, an unresponsive
EEPROM and blank NVRAM.

## The original runs correctly under it

Worth stating, because it validates the harness. From reset the original
reaches its main loop in about 19 000 instructions, the Timer 0 ISR fires and
accounts for ~7 % of cycles, and it settles blocking at `0x0196` — the tick wait
inside `Loop_WaitTickAndDivide`, exactly where a healthy machine idles. With the
simulated NVRAM blank, `NVRAM_ValidateAll` fails, `UiState` becomes
`UiState_LoadingDefaults`, `ScreenNum` becomes `ScreenNum_Dashes` and the four
digit bytes read `C0 C0 40 40` — which is `-- --`. That is precisely the
documented behaviour for corrupt NVRAM, arrived at independently.

## What it found

### 1. The reconstruction could not run at all (fixed)

It entered `main`, completed `Eep_LoadServiceParams`, then re-entered `main` —
restarting forever, never reaching the loop.

The cause was memory layout, not the C. The firmware's globals occupy IRAM
`0x08`–`0x7C` and are declared `__at`, so they are *absolute*, and SDCC does not
count absolute variables when placing the stack — only the relocatable `DSEG`.
It emitted `MOV SP,#0x20`, so the stack grew straight through the firmware's own
variables. Worse, `DSEG` also held SDCC's parameter slots:

    _I2C_Start_SendAddr_PARM_2    0x10   on top of Dead_Iram10
    _Eep_Start_SendAddr_PARM_2    0x11   on top of Defaults_StepCount
    _Eep_WriteByteAt_PARM_2       0x12   on top of AbluftRunOnA
    _Service_EditByteParam_PARM_2 0x15   on top of AbluftRunOnB

**It linked without a single warning and failed only when run.** The earlier
observation that the reconstruction compiles to within 1 % of the original's
size was never evidence that it worked.

Fixed with two changes, both in `../src`:

* `--stack-auto` — parameters go on the stack instead of into fixed `DSEG`
  slots, which removes all seven `_PARM_` globals.
* `crt0.c` — overrides `__sdcc_external_startup`, SDCC's documented startup
  hook, to set `SP = 0x7C` before anything else, exactly as Keil's `?C_START`
  does. The return address pushed by the `LCALL` that got there has to be moved
  across as SP changes.

`--stack-loc` is deprecated and silently ignored, `-Wl-bSSEG=` does not move an
overlay area, and padding `DSEG` will not link, so the crt0 hook is the way.

### 2. Both now run, and the relay port agrees

All six synchronisation points are reached in both, 100 main-loop passes
complete, and **`P4` — the relay port, the thing that actually drives the
machine — matches exactly**.

### 3. The NVRAM byte order is wrong in the reconstruction

    Nvram_Setpoint        0x07F0   original 01 E0   reconstruction E0 01
    Nvram_FragranceAmount 0x07C0   original 00 32   reconstruction 32 00

Big-endian `0x01E0` is 480 = 48.0 °C and `0x0032` is 50 — the documented
defaults. The reconstruction stores the right values in the **wrong order**,
because Keil C51 is big-endian and SDCC is little-endian.

This was predicted — `decompiled/dgplus-sdcc.h` used explicit byte pairs with
`DG_BE16` accessors for exactly this reason — but `src/` declares the persistent
fields as plain `unsigned int` on the reasoning that Keil's own byte order
matches. That reasoning is right for a Keil build and wrong for this one. On a
real machine it would silently corrupt the user's stored setpoint and dose.

### 4. The temperature path diverges

With the ADC reading zero, the documented algorithm predicts
`0 → 0·7/10 − 82 = −82 → quantise −80 → 700 − (−80) = 780 = 0x030C`, and the
original holds exactly `03 0C`. The reconstruction holds `57 99`. Not yet
explained; it is a real divergence, not a byte-order artefact.

### Still to triage

About thirty further XDATA bytes differ, mostly in `0x17`–`0x37`. Some are
expected — `Ptr_*` is absent from the reconstruction by design, the timebase
counters depend on cycle counts, and the EEPROM reads are meaningless with no
slave — but the rest need going through one at a time.

There is a deeper point underneath. The original fits its locals into the same
`0x08`–`0x7C` space as its globals because BL51 *overlays* them along the call
tree (see FIRMWARE-ANALYSIS.md §18). SDCC's overlaying is weaker, so a faithful
reconstruction has less room than the original had, and where its locals and
stack live has to be decided deliberately rather than left to the linker.

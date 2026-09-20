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

## What it found: the reconstruction cannot run as built

    main                       reached          reached
    Eep_LoadServiceParams      reached          reached
    NVRAM_ValidateAll          reached          NOT reached
    ControlLoop                reached          NOT reached
    Watchdog_ServiceAndCheck   reached          NOT reached

The reconstruction enters `main`, calls `Eep_LoadServiceParams`, completes the
whole EEPROM sequence — and then re-enters `main`. It is restarting, over and
over, and never reaches the loop.

**The cause is memory layout, not the C.** The firmware's globals occupy IRAM
`0x08`–`0x7C` and are declared `__at`, so they are *absolute*. SDCC does not
count absolute variables when it decides where the stack goes — only the
relocatable `DSEG` — so it puts `__start__stack` at `0x24` and emits
`MOV SP,#0x23`. The stack therefore grows straight through the firmware's own
variables. The original avoids this because Keil's `?C_START` does
`MOV SP,#0x7C`, putting the stack in the indirect half at `0x7D`–`0xFF`.

This is worth dwelling on: **it links without a single warning and fails only
when run.** The earlier observation that the reconstruction compiles to within
1 % of the original's size was never evidence that it worked.

### Why it is not yet fixed

Neither obvious lever works on SDCC 4.6:

* `--stack-loc 0x7C` is deprecated; it warns and is then ignored.
* `-Wl-bSSEG=0x7D` is recorded in the map but does not move `__start__stack`,
  because `SSEG` is an overlay area.
* Padding `DSEG` with a dummy array to push the stack up fails to link — the
  absolute variables already account for 108 of the 128 available bytes.
* `--model-large` moves locals to XDATA but does not change where the stack
  goes; it only costs 600 bytes of code.

The remaining routes are a custom `crt0` that sets `SP` itself, or defining
`__start__stack` directly. Both are build plumbing rather than analysis, so they
are left for now and recorded here instead of being half-done.

There is a deeper point underneath. The original fits its locals into the same
`0x08`–`0x7C` space as its globals because BL51 *overlays* them along the call
tree (see FIRMWARE-ANALYSIS.md §18). SDCC's overlaying is weaker, so a faithful
reconstruction has less room than the original had, and where its locals and
stack live has to be decided deliberately rather than left to the linker.

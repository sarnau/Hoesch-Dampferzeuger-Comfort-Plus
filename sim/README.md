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

### 4. The initialisation table was missing (fixed) — and it was the cause

The temperature path diverged, and chasing it found something larger.

`RunMode` came up holding `0xDF`. A write-watchpoint showed why: **the original
writes it during start-up, the reconstruction never writes it at all.** The
original's write comes from `PC=0x262F` — inside the C51 initialisation-table
interpreter.

C says statics are zero-initialised, but every variable in this program is
declared `__at` an absolute address, and **SDCC does not initialise absolute
variables** — it only clears storage it allocates itself. So all ~40 working
variables came up holding whatever was in RAM. With `RunMode` non-zero,
`main` never called `Inputs_SampleAll`, so the machine never read its sensors,
and the temperature was garbage as a consequence rather than as a bug in
`Temp_AcquireAndLinearise`.

§17 documented that table in detail; the reconstruction had simply never
implemented it. `geninit.py` now parses all 105 records straight out of the ROM
and emits `src/init.c`, which `main` calls first. Re-parsing it also corrected
§17: the table has **seven** non-zero initialisers, not the three listed —
`AbluftRunOnB = 0x5DC0` (the fan run-on starts already expired),
`Prog_EditStep = 1`, `Fragrance_Amount = 50` and `Temp_Linearised = 480` were
missing.

XDATA differences fell from 46 bytes to 12.

### 5. The persistent fields were byte-swapped (fixed)

`Temp_Linearised` read `03 0C` in the original and `0C 03` in the
reconstruction — the same 780, opposite order. So the temperature was never
computed wrongly; once the init table was in place, the whole remaining
difference was endianness.

Keil C51 stores 16-bit values big-endian and SDCC stores them little-endian.
That does not matter for working variables, which the init table rebuilds on
every reset — only self-consistency matters there. It matters a great deal for
`Nvram_Setpoint`, `Nvram_FragranceAmount` and the four programme records,
because those live in the battery-backed NVRAM and outlive the firmware that
wrote them. An SDCC build would hand the user back a different setpoint.

Fixed with an explicit big-endian type, so the program is correct under either
compiler rather than only under the one the original used:

```c
typedef struct { unsigned char hi, lo; } be16;

#define BE16(x)          (((unsigned int)(x).hi << 8) | (x).lo)
#define BE16_SET(x, v)   do { ... } while (0)
```

`Nvram_Setpoint`, `Nvram_FragranceAmount` and `SteamProgramme`'s two times are
now `be16`, and the 33 places that touch them go through the accessors. Working
variables are deliberately left as plain ints; making them `be16` too would
cost a lot of readability for no behavioural gain, and that exemption is stated
where the type is defined.

Verified directly:

    Nvram_Setpoint         0x07F0   original 01 E0   reconstruction 01 E0   MATCH
    Nvram_FragranceAmount  0x07C0   original 00 32   reconstruction 00 32   MATCH
    Nvram_Prog1.on_time    0x07A0   original 00 00   reconstruction 00 00   MATCH
    Nvram_Prog1.off_time   0x07A2   original 00 00   reconstruction 00 00   MATCH
    Nvram_AutoModeFlag     0x0790   original 00 01   reconstruction 00 01   MATCH

### 6. SDCC put its `bit` variables on the firmware's flags (fixed)

With a valid NVRAM seeded and the keys driven, a new divergence appeared:
`Want_Abluft` came on by itself in the reconstruction, on pass 41 exactly — the
pass on which the ADC completes its 41-sample cycle.

The map says why: `BSEG_BYTES 0x0020`. **SDCC allocates its own `bit`
variables at IRAM `0x20`**, which is where the firmware keeps its flags —
`Want_Abluft` is bit 2 of that byte. The reconstruction declared thirteen
`bit` locals and parameters of its own, and SDCC had to put them somewhere.

There is nowhere. The firmware owns every bit-addressable byte, `0x20`–`0x2F`:
`0x20`–`0x26` are its flags and `0x27`–`0x2F` are byte variables. So the
thirteen are now plain `unsigned char` holding 0 or 1, `BSEG` is empty, and the
collision is gone. The original really does pass these in bit space — that part
of its calling convention simply is not reproducible when the same firmware's
variables already occupy all of it.

This is the third collision of the same family, after the stack and the
parameter slots. The pattern is worth stating plainly: **SDCC will quietly
allocate into internal RAM that the firmware already owns, because `__at`
declarations do not reserve anything from its allocator.** Each one linked
without a warning.

### Driving the keys

`scenario.py` runs scripted scenarios against both images. There are no I2C
slaves, so the key scan always fails its acknowledge — which means `Keys` is
never overwritten and a value written into it persists, and `KeyHoldCount` is
never incremented so it has to be injected for a long press.

One trap there, which cost a false alarm: `Keys` and `KeyHoldCount` are plain
16-bit working variables, so each build reads them in **its own** byte order.
Injecting the same bytes into both feeds them different values — `0x0001`
written high byte first is the Temperatur key to one and the Automatik key to
the other. The harness writes in the target's order.

Five scenarios, all agreeing: boot with valid NVRAM, enter the setpoint editor
by a two-second hold and raise and save the setpoint, let the editor time out,
toggle the light, toggle the fan.

### 7. Exercising the programme editor and the service menu

Driving those two needed more than key injection.

**Edge-triggered keys have to be injected at the right point in the pass.**
`Panel_ReadKeys_PCF8574` clears bit 15 of `Keys` at the top of every pass, so
an edge written at the watchdog - the end of the pass - is gone before
`Ui_Dispatch` runs. Those scenarios sync on `ControlLoop` instead, which is
after the input sampling and before the UI. Until that was fixed the editors
were entered but every keystroke was silently dropped, in both images equally,
which looked like agreement and was not.

**Service mode cannot be driven from the watchdog either.** It is selected by
`P3.4` low, and `Watchdog_ServiceAndCheck` does `P3 |= 0x1C` on every pass. The
service scenario syncs on `Inputs_SampleAll` and drives the port immediately
before the debouncer reads it.

Three more defects came out of it:

* **`Disp_RenderNibbles` must consume `DispValue`.** Like the decimal
  renderers, the original subtracts each digit as it extracts it, leaving only
  the low nibble. The reconstruction read the value non-destructively. Caught
  as the service menu's version display: `DispValue` was 0 in the original and
  still 0x0300 in the reconstruction.

* **`Ptr_Prog` is a real cursor, not a compiler artefact.** The `Ptr_*`
  variables are mostly the compiler materialising XDATA pointers, reloaded at
  the top of each function - but `Ptr_Prog` is set once on entry to the
  programme editor and incremented as each programme is accepted, so it has to
  persist. The reconstruction used it eighteen times and never assigned it. It
  linked, ran, and edited nothing: the original took programme 1 from
  360/500/on to 480/560/off, and the reconstruction left it untouched.

* **A fourth IRAM collision.** `MOV 0x00,C` - SDCC puts boolean temporaries in
  the bit segment, and the bit segment starts at bit address 0, which is
  `Req_P4_2_Option_On`. That left the P4.2 flag pair in the illegal both-set
  state from the first pass onward. The firmware uses every bit-addressable
  byte from `0x20` to `0x2F`, and SDCC needs a whole byte, so `BSEG` is placed
  at bit `0x60` - byte `0x2C`, which holds `Ptr_RtcCtl`, one of the pointers
  the reconstruction genuinely does not use.

Seven scenarios now agree on every watched value: boot, raise and save the
setpoint, let the editor time out, toggle the light, toggle the fan, walk the
programme editor through all three steps of programme 1, and walk the service
menu.

### Coverage

`make coverage`, or `python3 coverage.py`. It measures how much of the
**original** firmware the scenarios execute — the question being what fraction
of the real machine the comparison actually reaches.

uCsim records no hit counts and a breakpoint stops the run, so the simulator is
driven interactively: a breakpoint on all 93 non-library function entries plus
the scenario's synchronisation point, each stop read back and resumed, and each
breakpoint cleared once first hit so the run does not bog down.

    boot with valid NVRAM                   60/93
    raise the setpoint and save             64/93
    lower the setpoint past its clamp       63/93
    toggle the light                        60/93
    toggle the fan                          60/93
    programme editor: set programme 1       66/93
    service menu: walk the items            62/93

    union over all scenarios                71/93  =  76%

**This is per function, which is an optimistic measure.** A function counts as
covered if it is entered once, whatever branches inside it ran. `Panel_Update`
counts as covered after one pass, although only one of its twelve screens
executed; `Outputs_UpdateP4` counts as covered without any relay having been
switched on. Treat 76% as an upper bound on what has really been compared.

The 22 that never execute fall into coherent groups, which says exactly what
the scenarios are missing:

| group | functions | needs |
|---|---|---|
| clock editor | `Clock_Edit`, `Clock_PlusHour`, `Clock_PlusMinute`, `Clock_Save`, `Clock_WrapAndShow`, `RTC_SetTimeOfDay` | a 2 s hold of Uhrzeit |
| fragrance editor | `Fragrance_AmountEdit`, `Fragrance_ClampAndShow`, `Fragrance_Plus1`, `Fragrance_Minus1` | an arrow tap from the normal screen |
| Duft screen | `Key_Duft`, `Key_Duft_BeginAmountEdit` | a 2 s hold of Duft |
| service parameters | `Service_EditByteParam`, `Service_EditTempTrim`, `Key_ToggleHelper`, `Eep_WriteByteAt` | advancing past service item 0 |
| fault screen | `Error_DisplayAndAck` | an error code set |
| factory test | `FactoryTest_RelaySequence` | the P3.1 to P3.0 loopback |
| defaults loader | `NVRAM_LoadFactoryDefaults` | invalid NVRAM — covered by the blank-NVRAM run in `compare.py`, but not by these scenarios, which all seed a valid one |
| display renderers | `Disp_ShowDashes`, `Disp_Render4Digit`, `Disp_Render4Digit_BlankLeading` | the screens that use them |

Most of those are a few lines of scenario each.

### Where it stands
    IRAM   42 differ - none unexplained
    XDATA  10 differ - none unexplained
    P4      matches exactly, in every scenario

    scenarios  7, all watched values agree

Every remaining difference is transient state, a deliberate exemption, or the
two builds not executing the same number of cycles.

Four separate IRAM collisions have now been found this way - the stack, the
parameter slots, the bit variables and the boolean temporaries - and every one
of them linked without a warning. The common cause is worth stating once more:
**`__at` declarations reserve nothing from SDCC's allocator.** It will place
its own storage on top of the firmware's, quietly, and only running the code
shows it.

There is a deeper point underneath. The original fits its locals into the same
`0x08`–`0x7C` space as its globals because BL51 *overlays* them along the call
tree (see FIRMWARE-ANALYSIS.md §18). SDCC's overlaying is weaker, so a faithful
reconstruction has less room than the original had, and where its locals and
stack live has to be decided deliberately rather than left to the linker.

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

`make coverage`. It measures how much of the **original** firmware the
scenarios execute — the question being what fraction of the real machine the
comparison actually reaches.

uCsim records no hit counts and a breakpoint stops the run, so the simulator is
driven interactively: a breakpoint on all 93 non-library function entries plus
the scenario's synchronisation points, each stop read back and resumed, and
each breakpoint cleared once first hit. Without the clearing it is hopeless —
about 1800 stops per scenario instead of 120.

    union over 13 scenarios                 93/93  =  100%

**This is per function, which is an optimistic measure.** A function counts as
covered if it is entered once, whatever branches inside it ran. `Panel_Update`
counts after one pass although only one of its twelve screens executed, and
`Outputs_UpdateP4` counts without any relay having been switched. 100 % of
functions is not 100 % of behaviour — see **Block coverage** below for the
number that is not flattering.

Getting from the first measurement (76 %) to here needed seven more scenarios —
the clock editor, the fragrance editor, the Duft screen, the fault screen, the
defaults loader, the factory relay test and a service menu walk that actually
edits parameters. Three needed state seeded after the initialisation table has
run rather than key presses: `UiState = 0xFF` for the fault screen, `UiState =
7` for the defaults loader, and `RunMode = 1` for the relay test.

The service menu needed something more. Its keys must be injected after
`Panel_ReadKeys_PCF8574` has cleared the edge bit, but `P3.4` must be driven
low after `Watchdog_ServiceAndCheck` has raised the port again — two different
moments in the same pass. The harness therefore stops twice per pass, at
`ControlLoop` and at `Loop_WaitTickAndDivide`.

### 8. Key_ToggleHelper had its arming condition inverted (fixed)

The service menu's output tests never came on. The original arms on the FIRST
press — the test is `CountB < 4`, and `CountB` then limits how many times the
output may be re-armed before `#` resets it. The reconstruction had it as
`CountB >= 3`, read as "three presses to assert", which is both inverted and
the wrong bound.

Caught as `P4` reading `0x3F` in the original — steam and heater energised by
the test — against `0xFF` in the reconstruction.

## Checking the pins, not the memory

`make signals`. Everything above compares *state*: the bytes in RAM at a chosen
moment. State can agree while the wires disagree — a relay that pulses and
comes back before the next sample, a display frame with the digits in a
different order, an EEPROM transaction one build skips. What the machine
actually does is what leaves the chip.

So `signals.py` samples the ports on every write to them and decodes the result
the way a logic analyser on the board would:

| bus | pins | note |
|---|---|---|
| panel I²C | SCL `P1.6`, SDA `P1.7` | **inverted** by the 74HCT540 buffers — the wire is the complement of the pin |
| EEPROM I²C | SCL `P5.6`, SDA `P5.5` | driven directly |
| relays | `P4` | as a sequence of transitions |

Nothing in it knows how either build passes arguments or what its functions are
called. The two images are compared only through their pins, which is the one
interface that has to match for the hardware to behave the same. uCsim has no
I²C slaves, so every acknowledge reads back as NAK in both — the addresses, the
byte values and the framing are still real.

Three windows: start-up from `main`, steady state from pass 12, and the factory
relay test. The first two decode cleanly into traffic one can read against the
datasheets —

    START ADDR 38 W  00 47 BF 87 4F 3F  STOP        SAA1064: subaddress,
                                                    control, four digits
    START ADDR 20 W  FF  STOP                       PCF8574 LED port
    START ADDR 50 W  01  START ADDR 50 R  FF FF FF FF  STOP
                                                    the four service bytes
                                                    from the 24Cxx

The relay test needs the harness to play the jig. It cannot be reached by
writing `RunMode`: `TestMode_LoopbackDetect` runs at the top of every pass and
puts it straight back to 0. So the harness writes `P3` at each pass such that
`P3.0` will match `P3.1` after `Toggle_P3_1` flips it, alternating; after four
matching highs and four matching lows the firmware sets `RunMode = 1` by
itself, exactly as a strap on the test connector would. `P1.0`–`P1.2` then walk
the three-bit patterns that step the sequence (FIRMWARE-ANALYSIS.md §12), and
`P4` is sampled once per pass.

### 9. `~` on a bit always yields 1 (fixed)

`Toggle_P3_1` is one instruction in the original, `CPL P3.1`. The
reconstruction had `TXD = ~TXD`, which does not toggle anything: on a bit
object `~` promotes to `int`, so `~TXD` is `0xFFFE` or `0xFFFF` — both non-zero
— and the assignment back to the bit writes 1 every time. **The pin never
moved.**

Nothing in RAM shows this, which is why six months of state comparison would
not have found it. Three more sites had the same mistake, all now `!`:

| site | what stopped working |
|---|---|
| `TXD = ~TXD` | `P3.1` never toggles, so the factory test is unreachable |
| `P5_4 = ~P5_4` | the external monoflop is never re-triggered |
| `Blink_ColonOff = ~Tick_1Hz_Blink` ×3 | the colon never blinks |
| `In_ExtLightSwitchToggle = ~In_ExtLightSwitchToggle` | the external light switch latches on |

### 10. Two relay-test gates were inverted (fixed)

With the jig playing, the sequence ran in the original and stalled at step 8 in
the reconstruction. Steps 8 and 9 sit close enough to the end of
`FactoryTest_RelaySequence` to branch **straight to the exit**, where steps 0–7
branch to the next test — so their conditional jumps read the other way round.
Reading them in the shape of the earlier ones inverts all six conditions.

### 11. The step wrap was one pass late (fixed)

`step == 10 → step = 1` is the function's common tail at `CODE:1B97`, reached
by the path that has just incremented the step. The reconstruction had hoisted
it to a guard at the top of the function, which leaves the machine on step 10
for one extra pass. The waveform showed it as a single sample's disagreement
out of 78.

### Block coverage

`make branches`. The honest version. It counts **basic blocks** — every
straight-line run between one branch target and the next — instead of whole
functions, so a conditional whose two arms were never both taken shows up.
The blocks come from Ghidra's own `BasicBlockModel`
(`ghidra_scripts/DgBlocks.java`), and the Keil runtime is excluded as before.
It runs every scenario in the repository, about sixty of them, and takes
several minutes.

    union over all scenarios and the jig       924 / 961 blocks  =  96 %
    of the 37 not reached, provably unreachable          24
    so, of the blocks that CAN run                924 / 937  =  99 %

Against 100 % of functions. That gap is the point of measuring it.

Thirteen rounds took it there, and the second is worth more than the number:

| | blocks | one-sided |
|---|---|---|
| first measurement | 645 = 67 % | |
| the factory jig instead of writing `RunMode` | 724 = 75 % | |
| **the isolated inputs made** | 772 = 80 % | 123 |
| the regulator, the scheduler, the service options | 810 = 84 % | 111 |
| the editors held to their clamps | 834 = 87 % | 104 |
| fault injection, jig variants, mode toggles | 854 = 89 % | 81 |
| the editors in both directions, the output tests | 860 = 89 % | 80 |
| the service menu walked to its output tests | 877 = 91 % | 74 |
| the relay test's third-test rejections | 887 = 92 % | 74 |
| run-on timers, manual mode, editor timeouts | 898 = 93 % | 71 |
| the long tail: timeouts, wraps, taps | 911 = 95 % | 47 |
| 16-bit carries, clamps, service timeouts | 917 = 95 % | 44 |
| edit buffers seeded at their boundaries | 924 = 96 % | 37 |

**The isolated inputs.** `Auto_EvaluateSchedule` returns at its first line
unless `P1.1` *Muenz* is made, so with it open the machine makes no steam, the
regulator never runs, and a third of the control code is unreachable. That is
not a quirk of the harness: it is exactly why the red shorting link across
*Muenz* is fitted on this machine (§28 of the analysis). `hwsim.Machine` now
defaults to `p1_low = 0x03` — Muenz bridged, water and safety chain closed —
which is this machine as it actually stands. The inputs have to be driven at
`Loop_WaitTickAndDivide`, after the watchdog has released them with
`P1 |= 0x0F` and before `Inputs_SampleAll` reads them at the top of the next
pass; driving them at `ControlLoop` is one pass too late and changes nothing
at all.

**Timers are fast-forwarded, decisions are not.** The regulator recomputes
every `HEAT_PERIOD` = 400 passes, which is ten seconds, and a uCsim session
runs out of speed long before that. So those scenarios poke `Heat_CycleCount`
to 399 every twenty passes. A poke here only advances a counter the firmware
would have reached on its own; none of them sets a flag or takes a branch on
the firmware's behalf.

**The editors need a key HELD, not tapped.** Their arithmetic — the wraps and
the clamps — only runs under the 100 ms fast repeat, so those scenarios hold
an arrow down for a hundred and seventy passes and let `Key_FastRepeatTick`
drive the value into its limit.

**Two scenarios deliberately hang.** Corrupting the relay shadow, or a request
pair, fails the IEC 60730 plausibility check, and the firmware then spins
writing `P4 = 0xFF` and never refreshes the watchdog — on real silicon the
part resets. `run_live` catches the harness timeout and keeps what it
collected: the firmware stopping there is the behaviour under test.

### State coverage

`make states`. Block coverage says how much code ran; this says which **states**
the two dispatchers were ever asked to handle. They are not the same question:
a switch case can be entered and still leave most of its body unexecuted, and a
state can be reached without contributing a block of its own. So both variables
are read where they are consumed — `UiState` at the entry to `Ui_Dispatch`,
`ScreenNum` at the entry to `Panel_Update` — over every scenario here.

    UiStateValue      8 of 8 reached
    ScreenNumValue   11 of 12 reached

| | | | | |
|---|---|---|---|---|
| `UiState` | Normal 8893 | ClockEdit 763 | SetpointEdit 505 | ProgrammeEdit 1194 |
| | FragranceAmount 29 | DuftScreen 23 | LoadingDefaults 273 | ErrorDisplay 207 |
| `ScreenNum` | Dashes 284 | Clock 6979 | ClockBlink 1869 | Temperature 461 |
| | TemperatureBlink 573 | Fault 355 | **Nibbles NEVER** | NibblesU 442 |
| | Value 795 | ProgFragranceOn 44 | ProgFragranceOff 44 | ValueBlink 52 |

No value outside either enum was ever seen, which is worth knowing on its own:
neither dispatcher is ever handed something its enum does not name.

The one gap, `ScreenNum_Nibbles` (0x06), is **not a hole in the harness**. Every
instruction in the ROM that writes IRAM `0x5D` was enumerated: seventeen
immediates carrying 1, 2, 3, 4, 5, 7, 8, 9, 0x0A and 0x0B, and three computed
writes, each preceded by `CLR A` and so storing `Dashes`. Nothing stores 6. The
case is unreachable code — a renderer wired into the dispatcher and never
selected. See FIRMWARE-ANALYSIS.md §30.

`FactoryTestStepValue` was checked the same way and all eleven of its values are
reached, `Restart` included — it exists only for the few instructions between
`FinalOff` incrementing the step and the tail wrapping it back to 1.

### What is still dark, and why

37 blocks, and **twenty-four of them cannot run at all**. Those are worth
separating out, because no scenario will ever reach them:

* **ten** in `FactoryTest_RelaySequence` — each case inlines
  `FactoryTest_Step++` as a 16-bit increment, and the carry into the high byte
  is its own block. The function's guard rejects any step at or above 10
  *before* the increment, so the low byte can never reach 0xFF and the carry
  can never run. `19C6 19F9 1A2C 1A5F 1A92 1AC5 1AF8 1B2B 1B6C 1B91`.
* **three** in `Panel_Update`, all consequences of `ScreenNum` only ever
  holding 0x00–0x0B minus 0x06: the dead `ScreenNum_Nibbles` case body at
  `16DA`, its jump-table entry at `167D`, and the switch's out-of-range exit
  at `1661`, which tests `ScreenNum >= 0x0C`.
* **four** in `Outputs_UpdateP4`, all of them the `Req_P4_1_Unused` relay.
  Every use of that request pair in the ROM only ever *clears* it, in
  `Outputs_AllOff`; nothing asks for P4.1 on, so neither the pin's on-arm
  (`1E5B`, `1E61`) nor its shadow bit (`1EE1`, `1EE6`) has an input that
  reaches it.
* **two** in `TestMode_LoopbackDetect` (`1900`, `1914`) — the high-byte
  carries of the two 16-bit loopback counters, which reset at 8 and at 4/4,
  so neither low byte can wrap. The same shape as the ten above.
* **three** in `Panel_BuildIndicatorFlags` (`0B0C`, `0B18`, `0B1E`) — the
  "an arrow tap shows the fragrance amount" tail. Tracing the flow rather
  than reading the C: `0B06` onwards is reached only when `Keys` is exactly
  1 or 2, because every other value has already returned at `0ACD`, and the
  tests there ask whether it is 4 or 8 with the edge bit set. The original's
  own structure excludes it, and the reconstruction reproduces that
  faithfully — the same `if` after the same early `return`.
* **one** in `RTC_SetTimeOfDay` (`04D1`) — the arm that sets the M48T02's
  ST bit and parks the crystal. The ROM has exactly one call to that
  function, at `CODE:0B91`, and the instruction before it is `CLR 0x30`,
  clearing the `stopOscillator` argument. **The firmware can stop the clock
  and never does.**
* **one** in `Key_Abluft_AndFanRunOn` (`0697`) — its `if (RunMode == 1)`
  guard, which parks the run-on timers during the factory test. `ControlLoop`
  calls `FactoryTest_RelaySequence` and returns the moment `RunMode` is 1, so
  `Ui_Dispatch`, and therefore this function, is only ever entered with
  `RunMode` at 0. The author defended against a state the dispatcher already
  excludes.

Most of the twenty-four are artefacts of how the values are typed and
dispatched. Three are not, and are the more interesting for it: the
`RunMode` guard, the oscillator stop, and the arrow-tap tail — capabilities
the author wrote and then wired out of reach.

The remaining **13 blocks, 90 bytes**, are reachable. Over half is the
programme editor's own clamping — `Prog_EditOnTime` and `Prog_EditOffTime`,
52 bytes — and the rest are single blocks scattered one per function.

**Seeding a buffer at its boundary** is what got the last round. Which key
sequence lands on a particular carry or clamp turned out to be very hard to
predict — several scenarios that looked as though they must fire did not,
and reading the source did not explain why. So those scenarios seed the edit
buffer *at* the limit every few passes while the editor is open and the key
is held. The firmware still does its own arithmetic and still chooses its
own branch; only the starting value is supplied, which is the same rule the
rest of the harness follows.

Two techniques got most of the last round, and both are worth knowing:

* **Timeouts are reached by advancing `KeyHoldCount`, not by waiting.** The
  editors give up after fifteen seconds, which is six hundred passes — far
  beyond what a uCsim session can sit through. Seeding the counter past the
  threshold reaches the same branch without pressing anything.
* **`ControlLoop`'s entry block was never being recorded.** It is the
  synchronisation breakpoint, so it is deliberately left armed and never
  entered into the covered set — while obviously executing on every single
  pass. One of the blocks reported missing was a flaw in the measurement
  rather than a gap in the scenarios; the drivers now seed the covered set
  with their own sync points.


## Giving the firmware something to talk to

`make hw`. Everything above runs the firmware in a dead world: no I²C slave
ever acknowledges, the ADC is stuck at zero and the clock never moves. That is
a fair comparison — it is the same dead world for both images — but it leaves
whole paths unexecuted. `hw.py` models the missing parts and `hwsim.py`
attaches them to a live uCsim session. The firmware is not patched and knows
nothing about it.

| part | model |
|---|---|
| panel keys | PCF8574 input ports at `0x21` (bits 0–1) and `0x20` (bits 0–7) |
| EEPROM | a 24Cxx at `0x50` on P5, at the pin level — SCL `P5.6`, SDA `P5.5`, one wire both ways |
| NTC | `ADDAT` reloaded on every `DAPR` write, from an inverted model of the firmware's own linearisation |
| RTC | the M48T02 registers at XDATA `0x07F8`, stepped one second every 40 passes |

Three things that had to be got right:

**The RTC rate needs no guess.** `Loop_WaitTickAndDivide` divides by 4 and then
by 10 to make its 1 Hz flag, so one main-loop pass is exactly 25 ms and one
second is exactly 40 passes.

**The NTC model inverts the firmware's own curve.** 40 samples are summed and
the sum divided by 10, so a steady code gives `Temp_Linearised = 4 × ADDAT`
before linearisation; `hw.addat_for()` searches the 256 codes for the one whose
result lands closest to a wanted temperature, and hits it exactly at 20.0,
45.0, 60.0 and 70.0 °C.

**A key is now pressed by pulling a pin low**, the way a key does, instead of by
writing the `Keys` variable behind the driver's back. `Panel_ReadKeys_PCF8574`'s
own debounce, edge and hold logic runs for the first time — and the setpoint
editor below is driven entirely through it.

### Where the model stops, and why

The panel is modelled at the **byte** level, not the pin level: at each
`I2C_Stop` inside the key scan the harness writes the byte the addressed slave
would have returned into `I2C_RxByte` and clears `Panel_I2C_AckBit`. Decoding
the bus pin by pin instead costs about 1100 stops per pass, and uCsim has a
wall at roughly 1.5 s of wall-clock time per session after which a command
costs about 111 ms instead of 2.8 (see **The wall** below) — so the pin model
ran out of budget after twenty passes. Nothing is lost by the substitution: `signals.py` already
compares the panel bus pin for pin in both images, acknowledge framing
included, so the one layer short-circuited here is the one layer verified
elsewhere. The EEPROM runs once at start-up and is cheap, so it keeps its pin
model.

### The wall

Every measurement here is shaped by one property of uCsim, so it is worth
stating exactly. On a quiet machine, one sparse breakpoint, 3000 passes:

     250 passes    0.69s     2.8 ms/pass
     500 passes    1.38s     2.7 ms/pass
     750 passes    4.98s    14.4 ms/pass     <- the cliff
    1000 passes   32.58s   110.4 ms/pass
    3000 passes  254.89s   111.6 ms/pass     <- and flat for ever after

A fortyfold drop, to a value stable within one per cent. Three things are
known about it:

* **It is the age of the process, not the work it has done.** An `s51` left
  idle for six seconds before its first `run` is at 111 ms/pass from the very
  first one. A fresh one doing the same work is at 2.8.
* **`reset` does not clear it**, so it is not accumulated simulator state.
* **It is not CPU contention, and no scheduling policy touches it.** Measured
  with nothing else running; `taskpolicy` and `caffeinate -i -s` make no
  difference. An earlier guess that a stray `s51` spinning on a core explained
  it was wrong — that stray was real, and made rounds eleven to thirteen two
  to three times slower than they should have been, but the wall is there
  without it.

In the slow phase the process sits at 0.1 % CPU, so it is waiting rather than
computing — something with about a 100 ms timeout. What that something is, I
do not know.

The practical consequence runs through the whole harness: **a fresh process is
fast for its first 1.5 s, which is about 500 sparse passes.** That is why each
scenario gets its own `Machine`, why scenarios stay in the low hundreds of
passes, and why long timers are seeded rather than waited out.

### What it shows

Eight scenarios, 120–210 passes each, two seconds of wall time apiece. All
agree. Three of them reach states nothing else here has reached:

    idle, sensor open     Temperature 65535, ErrorCode 5, ScreenNum 5,
                          digits 40 71 3F 6D  =  -F05
    clock crosses 08:00   digits BF FF 3F 3F  =  08:00, from 07:59:57
    setpoint editor       Nvram_Setpoint 480 -> 490

That last line is the one worth pausing on. Two presses of the arrow key and
one of `#`, delivered as contact closures on a PCF8574, raised the stored
setpoint by 1.0 °C in both images — the editor driven end to end through the
key scan, the UI, and the write to battery-backed RAM.

### Where it stands
    IRAM   42 differ - none unexplained
    XDATA  10 differ - none unexplained
    P4      matches exactly, in every scenario

    scenarios  13, all watched values agree (102 values)
    coverage   93 of 93 functions = 100%, 924 of 961 blocks = 96%
               (99% of the 937 blocks that can run at all)
    pins       panel I2C, EEPROM I2C and P4 identical in all three windows
    modelled   8 scenarios with live I2C, NTC and RTC - all agree

Every remaining difference is transient state, a deliberate exemption, or the
two builds not executing the same number of cycles.

Eleven defects in the reconstruction have been found by running it, four of
them IRAM collisions - the stack, the parameter slots, the bit variables and
the boolean temporaries - and every one of those linked without a warning. The common cause is worth stating once more:
**`__at` declarations reserve nothing from SDCC's allocator.** It will place
its own storage on top of the firmware's, quietly, and only running the code
shows it.

The last three were found only at the pins, and they are a different lesson:
a reconstruction can hold exactly the right bytes in exactly the right places
and still drive the hardware wrongly. Comparing memory is necessary and it is
not sufficient.

There is a deeper point underneath. The original fits its locals into the same
`0x08`–`0x7C` space as its globals because BL51 *overlays* them along the call
tree (see FIRMWARE-ANALYSIS.md §18). SDCC's overlaying is weaker, so a faithful
reconstruction has less room than the original had, and where its locals and
stack live has to be decided deliberately rather than left to the linker.

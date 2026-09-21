# DG-Plus V3.00 steam generator — firmware analysis

Binary: `DG-Plus V3.00- NTC #7F61 12.03.01.bin`, 32 KiB EPROM, code occupies `0x0000–0x2790`
(~10.1 KiB), rest is `0x00` padding. MD5 `500c1b1a659f8810c11d1572d6615460`.
Built with Keil C51 (the reset stub at `0x25B2` is the standard `?C_START` init-table interpreter;
`main` is at `0x0223`).

Device family: Hoesch *Dampferzeuger COMFORT Plus 4500/6000/9000/18000*, base board
art. no. 136052, power module 136053, control panel 136054.

**Goal of this analysis: add an external interface for steam on/off, light on/off, fan on/off
and temperature setpoint.** The short answer is in [§13](#13-how-to-add-the-external-interface).

---

## 1. Correction applied to the Ghidra database

The program was loaded as generic `8051:BE:16`, whose SFR symbol table comes from an Atmel
USB-8051 derivative. That mislabels most of the registers this firmware actually uses.
Corrected in the database (script `~/ghidra_scripts/FixC515.java`, 113 symbols):

| Address | Was labelled | Siemens C515 |
|---|---|---|
| `0xD8` | CCON | **ADCON** (A/D control) |
| `0xD9` | CMOD | **ADDAT** (A/D result) |
| `0xDA` | CCAPM0 | **DAPR** (A/D reference / start) |
| `0xE8` | HIFLG | **P4** (the relay port) |
| `0xF8` | (F8) | **P5** |
| `0xB1` | IEN1 | SYSCON |
| `0xC0` | FIFLG | IRCON |
| bit `0xAE` | EC | **WDT** (IEN0.6) |
| bit `0xBE` | PC | **SWDT** (IEN1.6) |

Bit-level maps for P4, P5, ADCON, IEN0, IEN1, IRCON, T2CON and PSW were rewritten too.
Registers that do not exist on the C515 are now named `rsv_xx` so they cannot mislead again.

**A later pass caught six the first one missed** (`DgFixCCAP.java`). `0xE9`–`0xEE` were still
carrying `CL` and `CCAP0L`–`CCAP4L`, the low halves of the Atmel/Philips programmable counter
array. The plain C515 has no PCA, and the *high* halves at `0xF9`–`0xFE` had already been
marked reserved — so the original pass renamed one half of a nonexistent peripheral and left
the other. They are now `rsv_e9`–`rsv_ee`.

Two independent checks agree: nothing in the image references them (zero hits across 100 %
CODE coverage, §19), and SDCC's own `mcs51/sab80515.h` leaves `0xE9`–`0xEE` undeclared. An
audit of the whole SFR space against that header (`DgSfrAudit.java`) now shows **no** register
named here that it does not also name, apart from `SYSCON` at `0xB1` — a genuine C515 addition
over the 80515, and unreferenced by this firmware. 94 labels, 51 of them reserved.

A second script `~/ghidra_scripts/DgAnnotate.java` renamed 43 functions and added 26 plate
comments. `DumpListing.java` writes the whole listing to `/tmp/dg_listing.txt`.

---

## 2. Hardware map

**CPU** Siemens C515, 8051 core, external bus in use.
Timer 0 in mode 2, reload `0x05` → a tick every 251 machine cycles; ISR at `0x0138`
(reached by the `LJMP` at the Timer 0 vector `0x000B`).

### Ports

| Pin | Direction | Function |
|---|---|---|
| `P1.0` | in | digital input, debounced (`Input_Debounce_P1_0` → flag `0x24`); gates `Heater_Regulate` |
| `P1.1` | in | digital input, debounced (`Input_Debounce_P1_1` → `IRAM[0x46]`); gates `Auto_EvaluateSchedule` |
| `P1.2` | in | digital input, edge-toggled (`Input_Edge_P1_2` → flag `0x23`); XORed into the **light** output |
| `P1.3` | in | **I²C SDA read-back** |
| `P1.4`, `P1.6` | out | **I²C SCL** (two lines, driven identically, inverting drivers) |
| `P1.5`, `P1.7` | out | **I²C SDA** (two lines, driven identically, inverting drivers) |
| `P3.0` | in | **loopback input** — sampled against `P3.1` to enter the factory relay test |
| `P3.1` | out | toggled every control pass; strap it to `P3.0` to enter the factory test |
| `P3.4` | in | **Normal / Service selection** — LOW = service mode (confirmed, §13) |
| `P3.5` | out | strobe, pulsed inside the Timer 0 ISR region |
| `P4.0–P4.7` | out | **the eight relay outputs**, active low |
| `P5.4` | out | toggled once per main-loop pass — external monoflop / safety-relay retrigger |
| `P5.5` | in/out | **second I²C bus: SDA** (24Cxx EEPROM) |
| `P5.6` | out | **second I²C bus: SCL** |
| `AN0` | in | **NTC cabin temperature sensor** |

The doubled SCL/SDA pairs match the two panel connections (`Anzeige 1` / `Anzeige 2`)
on the terminal strip — two panel buses driven in parallel, sharing the `P1.3` return line.

### Memory blocks

The 8051 loader only creates CODE, the register banks, INTMEM, SFR and BITS; XDATA is
board-specific so it is left to the analyst. It has now been added, so the program has ten
blocks:

| block | space | range | |
|---|---|---|---|
| `CODE` | CODE | `0000`–`7FFF` | 32 KiB EPROM |
| `REG_BANK_1`…`4` | INTMEM | `00`–`1F` | only bank 0 is ever selected |
| `INTMEM` | INTMEM | `20`–`FF` | bit-addressable area, variables, stack from `7D` |
| **`XDATA`** | **EXTMEM** | **`0000`–`07FF`** | **the 2 KiB TimeKeeper NVRAM** |
| `SFR` | SFR | `80`–`FF` | corrected to the C515 map (§1) |
| `BITS` / `SFR-BITS` | BITS | `00`–`7F` / `80`–`FF` | |

`XDATA` is uninitialised, read/write, **volatile**, and sized to 2 KiB because that is what the
part provides and all the firmware ever addresses.

### External memory

There are **three** distinct memories, on three distinct interfaces:

| Device | Interface | Holds |
|---|---|---|
| M48T02-class TimeKeeper NVRAM, 2 KiB | external bus, `MOVX` | working RAM, user settings, real-time clock |
| 24Cxx EEPROM at I²C `0x50` | bit-banged on `P5.5`/`P5.6` | four service parameters (§13) |
| panel SAA1064 + PCF8574s | bit-banged on `P1.3`–`P1.7` | display, LEDs, keys |


XDATA `0x0000–0x07FF` is a **2 KiB battery-backed TimeKeeper NVRAM, M48T02 class** —
the *"Eprom Time Keeper"* on the wiring diagram. It holds both the working variables and the
persisted settings, and its top eight bytes are the real-time clock. This is why programmed
times survive a power cut (manual: "mindestens 3 Monate").

| XDATA | Meaning |
|---|---|
| `0x0000` | relay shadow image, 1 = off |
| `0x0006` | config: non-zero selects hysteresis mode for `P4.4` |
| `0x0009` | complement of the relay shadow |
| `0x000A` | signed temperature calibration trim, 0.1 °C |
| `0x000B` | `Dead_SkippedServiceParam` — allocated, never accessed (§18) |
| `0x000C:0D` / `0x000E:0F` | `Light_TimerA` / `Light_TimerB` — the automatic light timeout |
| `0x0010` | `Prog_EditIndex`, the programme being edited, 1…4 |
| `0x0011` | `Prog_EditStep` — 1 = on-time, 0 = off-time, 2 = fragrance |
| `0x0012:0013` | setpoint edit buffer |
| `0x0014:0015` | clock edit buffer |
| `0x0016:0017` | `Fragrance_Amount`, the working copy, default 50 |
| `0x0018:0019` | `Prog_TimeFloor` — the overlap guard, see below |
| `0x001A:001B` | fragrance-amount edit buffer |
| `0x001C–0x001F` | the four display digits (segment-coded) |
| `0x0020–0x0022` | the three LED bytes |
| `0x0020` / `0x0021` / `0x0022` | the three LED bytes, for slaves `0x22` / `0x21` / `0x23` |
| `0x0023:24` / `0x002B:2C` | loopback low / high sample counters |
| `0x0025:26` | `RunMode` — 1 selects the factory relay test |
| `0x0027:28` | `FactoryTest_Step` |
| `0x002D:2E` | ADC accumulator, `0x002F` sample counter |
| `0x0030:31` | linearised temperature before trim |
| `0x0029:2A` / `0x0032:33` | `Dead_*` — allocated, never accessed (§18) |
| `0x0034…37` | `WriteOnly_TempPrevAsLong` — written once per measurement, never read |
| `0x0790` | 1 = automatic mode active |
| `0x07A0 + 5n` | programme *n* (n = 0…3): on-time hi/lo, off-time hi/lo, fragrance flag |
| `0x07C0:C1` | fragrance dose, default 50 |
| `0x07F0:F1` | **temperature setpoint, 0.1 °C, default `0x01E0` = 48.0 °C** |
| `0x07F8` | RTC control: bit 7 WRITE, bit 6 READ |
| `0x07F9` | seconds (bit 7 = ST) |
| `0x07FA–0x07FF` | minutes, hours, day, date, month, year (BCD) |

---

## 3. The control panel is a plain I²C bus

This is the important finding for your goal. `P1.4–P1.7` bit-bang standard I²C
(`I2C_Start_SendAddr` `0x183E`, `I2C_WriteByte_GetAck` `0x17F4`, `I2C_ReadByte` `0x17A1`,
`I2C_Stop` `0x1857`). Four ordinary slaves hang off it:

| Slave | Device | Use |
|---|---|---|
| `0x38` | **SAA1064** | 4-digit LED display. Written as `0x00, 0x47, d0, d1, d2, d3`. Control `0x47` = dynamic 4-digit mode, both digit pairs on, 12 mA segment current. |
| `0x20` | **PCF8574** | written `0xFF`, then read → **8 key inputs** |
| `0x21` | **PCF8574** | written `~XDATA[0x21]` (LEDs), read → **2 more key inputs** (mask `0x03`) |
| `0x22` | **PCF8574** | written `~XDATA[0x20]` → LEDs |
| `0x23` | **PCF8574** | written `~XDATA[0x22]` → LEDs |

Everything is active low, both LEDs and keys.

`Panel_ReadKeys_PCF8574` (`0x15B8`) accepts a key value only after two identical scans and
only if nothing NACKed, and counts how long a key is held in `IRAM[0x5B:0x5C]` — that is the
"tap versus hold" distinction the manual describes. It leaves:

* `IRAM[0x3A]` = the 8 key bits from slave `0x20`
* `IRAM[0x39]` = the 2 key bits from slave `0x21`, **plus bit 7 set on the scan where the key
  state changed**

so the rest of the firmware tests `IRAM[0x39] == 0x80` for "just pressed" and
`IRAM[0x39] == 0x00` for "still held". **All ten keys are identified in [§10](#10-keys--all-ten-confirmed).**

---

## 4. Relay outputs and the safety scheme

`Outputs_UpdateP4` (`0x1E48`) is the only place `P4` is written, and it is worth understanding
before you interfere with anything. Each output is held as a **pair of complementary bits** in
bit-addressable IRAM, and the pin is driven low (relay on) **only** when `on == 1 && off == 0`.

`P4` is a 5 V logic port and drives nothing directly. The chain is

```
P4.x  ->  inverting driver (P4 is active low)  ->  relay coil K10x on the base board
      ->  fuse F10x  ->  terminal X10x  ->  the 230 V load
```

with `K101 Dampf / F101 / X101`, `K102 Abluft / F102 / X102`, `K103 Zuluft / F103 3.15 AT / X103`,
`K104 Licht / F104 / X104`, `K105 Extern / F105 / X105`. The fragrance pump runs on 24 V~ and
the cabin light on 12 V via its own transformer, so those terminals are low voltage; the three
heater phases are switched further downstream in the power module (art. no. 136053).

| Pin | on-flag | off-flag | Driven by | Drives |
|---|---|---|---|---|
| `P4.0` | `0x0E` | `0x28` | `Out_P4_0_FragrancePump` | fragrance dosing pump (24 V~) |
| `P4.1` | `0x21` | `0x10` | never set | unused |
| `P4.2` | `0x00` | `0x19` | `Out_P4_2_OptionRelay` | **K105 Extern**, best reading — §24 |
| `P4.3` | `0x27` | `0x18` | `Out_P4_3_Light` | K104, cabin light |
| `P4.4` | `0x04` | `0x1E` | `Heater_Regulate` | **K103 Zuluft**, best reading — §24 |
| `P4.5` | `0x22` | `0x11` | `Out_P4_5_Abluft` | **K102 Abluft** (confirmed, §10) |
| `P4.6` | `0x25` | `0x14` | `Out_P4_6_SteamEnable` | steam master enable |
| `P4.7` | `0x06` | `0x20` | `Heater_Regulate` | **K101, heating contactor** |

Any single corrupted RAM bit breaks the pair and forces the pin high, i.e. the relay off.
On top of that, `Watchdog_ServiceAndCheck` (`0x019A`) runs once per main-loop pass and, before
it refreshes the watchdog, verifies:

1. all eight flag pairs are still complementary;
2. `XDATA[0x0000] == ~XDATA[0x0009]` (shadow image and its inverse);
3. `XDATA[0x0000] == P4` read back from the port — the pins really are where the software
   thinks they are.

On any mismatch it spins at `0x0210` writing `P4 = 0xFF` (everything off) and stops refreshing
the watchdog, so the C515 resets. It also toggles `P5.4` every pass, which is almost certainly
retriggering an external monoflop in series with the relay supply.

### Why every output is two bits, not one

The standard is **IEC 60730-1 Annex H** — *Automatic electrical controls, requirements for
electronic controls* — which is what EN 60335 pulls in for household appliances. (It is IEC,
not IEEE; worth knowing if you go looking for it.) Annex H grades control software A, B or C.
**Class B** applies to controls whose failure could cause an unsafe condition but not directly
a hazard to life, which is where a 9 kW element boiling water in an occupied cabin sits.

Class B does not ask you to prevent memory faults. It asks you to **detect** them, and to fail
safe when they happen. Annex H tabulates acceptable measures per component; for variable memory
the recognised ones are a periodic RAM self-test, or **redundant storage with comparison**. This
firmware takes the second route, and applies it at three levels.

**A single bit has no redundancy.** If one flag held each relay, then any event that flips
it — a soft error, EMI on the bus, a wild pointer, a stack overrun, a brown-out mid-write —
changes the output, and nothing downstream can tell the difference between a corrupted bit and
a legitimate command. The relay simply comes on.

A complementary pair stores one bit of information in two bits, so only two of the four states
are legal:

| on | off | meaning |
|---|---|---|
| 1 | 0 | legally on |
| 0 | 1 | legally off |
| 0 | 0 | **corrupt** |
| 1 | 1 | **corrupt** |

That buys two distinct things, and the two macros in the reconstruction are exactly those two
questions asked of the same pair:

```c
#define RELAY_ON(on, off)   ((on) && !(off))    /* should this be energised? */
#define PAIR_OK(on, off)    ((on) != (off))     /* is this pair still intact? */
```

**`RELAY_ON` is the fail-safe half.** It is deliberately not `on`, and not `!off` — it demands
the one legal on-state. Both corrupt states therefore read as *off*. The output fails safe
without anything having to notice the fault first, which matters because detection runs once
per pass and a fault can happen between passes.

**`PAIR_OK` is the detection half.** `Watchdog_ServiceAndCheck` tests all eight pairs and, on
any mismatch, stops refreshing the watchdog so the CPU resets — rather than limping on with a
known-corrupt image. Note the two predicates are independent: `RELAY_ON` false does not mean
corrupt (it is the normal off state), and `PAIR_OK` true does not mean on. You need both.

**The same idea is then applied twice more, at wider granularity:**

* `Relay_Shadow` and `Relay_ShadowInv` are a byte-level complementary pair — the same encoding
  covering all eight outputs at once, which catches a fault that hit the shadow rather than the
  flags.
* `Relay_Shadow == P4` reads the port **back** and compares. That is the Annex H plausibility
  check on the I/O itself, and it is the only test that can catch a fault outside the CPU — a
  driver that has failed short, or a pin that is not doing what the register says.

Together they cover the flags, the summary of the flags, and the hardware the summary claims to
describe.

**One observation about the bit allocation.** No pair has both halves in the same byte:

| | on | off | | | on | off |
|---|---|---|---|---|---|---|
| `P4.0` | `21.6` | `25.0` | | `P4.4` | `20.4` | `23.6` |
| `P4.1` | `24.1` | `22.0` | | `P4.5` | `24.2` | `22.1` |
| `P4.2` | `20.0` | `23.1` | | `P4.6` | `24.5` | `22.4` |
| `P4.3` | `24.7` | `23.0` | | `P4.7` | `20.6` | `24.0` |

So a corruption that takes out a whole byte — a stray `MOV` to a direct address, a stack
smash — cannot flip both halves of any pair coherently. It always breaks a pair, and is always
detected. Whether that was designed or fell out of BL51's allocation order cannot be proved:
eight pairs scattered over six bytes would avoid all collisions by chance about a quarter of
the time. Either way the property holds for this build.

### The four states, named

The reconstruction carries a decoder for the pair, `RelayPairState` in
`src/dgplus.h`, encoded as `(on << 1) | off`:

| value | on | off | name | |
|---|---|---|---|---|
| 0 | 0 | 0 | `RELAY_FAULT_BOTH_CLEAR` | corrupt |
| 1 | 0 | 1 | `RELAY_OFF` | legal |
| 2 | 1 | 0 | `RELAY_ENERGISED` | legal |
| 3 | 1 | 1 | `RELAY_FAULT_BOTH_SET` | corrupt |

Naming the two illegal states is the point of it: they are what the whole
scheme exists to catch, and they are otherwise nameless. Restating the two
predicates over the decoded state is also the clearest way to see that they
ask different questions:

```
RELAY_ON(on, off)  ==  (state == RELAY_ENERGISED)
PAIR_OK(on, off)   ==  (state == RELAY_ENERGISED || state == RELAY_OFF)
```

One state of four versus two of four, and neither implies the other. Both
faults read as off through `RELAY_ON` — the fail-safe direction — and both are
rejected by `PAIR_OK`, which is what makes them detectable.

It is a decoder, for reading a pair out of a memory dump or a probe. It is
**not** the storage type, and the pair must never be packed into a single
2-bit field: both halves would land in the same byte, all four encodings would
become equally valid bit patterns, and the atomic `SETB`/`CLR` would give way
to read-modify-write. Being a type and a macro, it costs nothing — the
compiled image is unchanged by its presence.

### Two request idioms, not one

Applying a setter macro to the reconstruction turned up a distinction worth
recording. The ROM writes a relay request in two different ways:

```c
/* 45 sites - a literal request, ON first */
Req_P4_6_Steam_On  = 1;
Req_P4_6_Steam_Off = 0;

/* 6 sites, all in Out_DirectFromFlags - OFF first, ON derived by READING BACK */
Req_P4_6_Steam_Off = !SteamDemand;
Req_P4_6_Steam_On  = !Req_P4_6_Steam_Off;
```

The second form evaluates the want-flag once and then derives the other half
from the bit it has just written, so the pair is complementary by construction
even if the source were to change between the two reads. The first evaluates a
constant twice, which cannot go wrong.

It is one idiom per context, cleanly split - every literal request uses the
first, every service-mode request uses the second - which is more likely a
different coding session than a considered decision. But it is observable, and
substituting a single macro for both changes the compiled output, which is how
it came to light.

### The same idea in NVRAM, applied differently

`Nvram_AutoModeFlag` (`0x0790`) and `Nvram_AutoModeFlagInv` (`0x0791`) are a
complementary pair too, and `NVRAM_ValidateAll` checks them exactly as the relay
pairs are checked:

```c
ok = (flag == 1 && inv == 0) || (flag == 0 && inv == 1);
```

Same Annex H measure, same encoding. But the **mechanism differs in two ways that
matter**, and it is worth not assuming it behaves like the relay pairs:

| | relay pairs | auto-mode pair |
|---|---|---|
| storage | bit-addressable IRAM, volatile | battery-backed NVRAM |
| written | every pass | only when the mode changes |
| verified | **every pass**, before each watchdog refresh | **once**, at power-on |
| read | always through `RELAY_ON`, which rejects both faults | directly, as `flag == 1` |

Counting the uses makes the second row concrete: the pair is written together at
three sites, read together at exactly **one** — the start-up check — and read as
a lone `Nvram_AutoModeFlag` at six more. So the redundancy is **not** in the
read path. A corruption after start-up is believed until the next reset.

That is a defensible design rather than an oversight, because the threat models
are different. The relay flags sit in volatile RAM and are rewritten constantly;
what threatens them is a transient upset between two passes, so they are checked
between every pair of passes. The NVRAM flag has to survive power cycles and, per
the manual, months of storage on a lithium cell; what threatens *it* is bit rot, a
failing battery, or a write torn by a power loss — all of which are present at
power-on and are exactly what a power-on check catches. Re-checking it every 25 ms
would cost two MOVX reads per pass and detect almost nothing extra.

The consequence is still worth stating plainly: **the auto-mode flag is protected
at power-on, not continuously.** If you are adding an external interface that can
write it, validate the pair yourself rather than assuming the firmware will notice.

`Nvram_ValidFlag` (`0x0007`) is *not* part of this scheme, despite sitting nearby
and looking similar — it holds `1` or `0xFF`, not a complement. It is typed as a
`UiState`; see §30.

This is textbook Class B design for an appliance that boils water. **Do not defeat it** — and
in particular, do not "simplify" an output to a single flag, and do not write `P4` from
anywhere but `Outputs_UpdateP4`. Either change removes the detection and the fail-safe
direction at once.

---

## 4a. Corrections log

The sections below were written as things were discovered, so several of them originally said
something that later work disproved. Each claim has now been fixed **where it is first made**,
and this is the record of what changed, so the corrections are not lost.

Every name-to-address pairing in this document has been checked mechanically against the
Ghidra symbol table — 104 claims, all agreeing — and the C reconstruction has been checked the
same way: 359 absolute-address declarations and 98 function names, all agreeing.

| was | is | how it was settled |
|---|---|---|
| Normal/Service is panel wire 13, green | jumper `S101` on the base board | the wiring diagram draws it on the board side; the board photo shows the jumper |
| `P4.4` drives the water solenoid | `P4.4` is **K103 Zuluft**; the water valve is not MCU-driven at all | the wiring diagram puts the Magnetventil on the WCS 1.0 level unit |
| `Anzeige 1`/`2`, *Licht*, *Muenz* and *Pumpe* are all unwired | *Pumpe* is wired, *Muenz* carries a shorting link, only `Anzeige` and *Licht* are free | re-read of the terminal strip at higher magnification, plus the owner |
| the Leistungsmodul is a passive snubber network | three Sharp `S21ME4` photo-triac SSRs | a sharp photograph replaced a blurred one |
| bit 15 of `Keys` is the auto-repeat phase | it is an **edge** flag — set on the scan where the state changed | reading `Panel_ReadKeys_PCF8574` while writing the reconstruction |
| the `0x1A` divider is ÷10, 5 s high / 5 s low | it is **÷11**, 5 s low / 6 s high | its compare does `SETB CY` before `SUBB #10`, subtracting 11 |
| `Nvram_ValidFlag` is a validity flag | it is a saved `UiState` | four accesses in the whole ROM; the only read feeds `UiState` directly |
| `Temp_Scratch` at IRAM `0x30` | `Dead_Iram30` — nothing references it | exhaustive reference scan |
| `XDATA[0x000B]` is a fifth service parameter | a parameter that was **dropped**, `Dead_SkippedServiceParam` | init-table record order versus what the loader reads |

Section 14, a second list of open questions, has been merged into §5; its number is
retired rather than reused, so every other cross-reference still points where it did.

Stale symbol names from earlier passes — `MAYBE_ControlLoop`, `Out_P4_2_FromFlag0b`,
`Out_P4_5_FromFlag02`, `FUN_1964`, `Keys_S20`/`Keys_S21`, `Temp_PrevAsLong`,
`Dead_ServiceParam5` — have been replaced throughout with the names the database actually
holds.

---

## 5. What is still open

Everything here needs a meter or a probe. Static analysis has taken the firmware as far as it
goes; what is left is about the machine, not the code.

1. **What `P4.2` physically drives.** Best reading is **K105 Extern**: §24 argues `P4.4` is
   K103 Zuluft, since it is held on for exactly as long as the regulator runs, and §11 shows
   `P4.2` is a service-enabled output operated by the `#` key — which is what an auxiliary
   terminal is for. Not proven.

   Resolve it on the **low-voltage side, never at X103/X105**: a logic probe on the C515
   `P4.2` pin or on the relay coil. `P4` is active low, so the pin that goes **low** is the
   one that is on.

2. **Which of the panel conductors 13–18 carries what**, and with it whether *both* I²C buses
   run down the cable or only bus A. Five isolated channels exist (§25). If all five reach the
   panel the cable is 2 supply + 5 signal + 1 spare; if only bus A does, three are spare. The
   code cannot distinguish them. A continuity check from terminals 13–18 to `P1.3`–`P1.7`
   settles it in a few minutes (§24, §28).

3. **What the three `S21ME4` SSRs in the Leistungsmodul switch** (§27). Their rating is far
   below the heater current and there are no heatsinks, so they are not carrying the elements;
   a hybrid contact-protection arrangement is the best fit but is unproven. Needs a meter on
   the board, not another photograph.

4. **The 48 orphaned bytes at `CODE:0x175F`–`0x178E`** (§19). Nothing in the image references
   them — no `MOV DPTR,#imm` points there, and scanning every 16-bit word finds nothing in
   range. Plausibly a chase animation for the LED matrix, but that is a guess and unprovable
   from the image alone.

None of these block the interface work in §13.

### Settled since this list was first written

* **`P1.0` and `P1.1`.** Both were "best readings" from what they gate. The board silkscreen
  labels terminals 23–24 *Wasser* and 21–22 *Muenz* (§22), and §28 found the shorting link
  across *Muenz* and what it does. Confirmed.
* **`P4.5` is K102 Abluft** — the Abluft key toggles flag `0x02`, which is `P4.5` (§10).
* **`FactoryTest_RelaySequence` really is a factory test.** It is reachable only with a
  `P3.1 → P3.0` loopback fitted on a test connector (§12), and all ten steps and their input
  gates have since been recovered from the listing.

---

## 6. Temperature path and setpoint

`Temp_AcquireAndLinearise` (`0x23E6`), ADC channel AN0, `DAPR = 0x06` (measurement window
compressed onto the upper ⁵⁄₈ of V<sub>AREF</sub>, which is where the NTC divider sits).

It sums 40 samples of `ADDAT`, then `v = sum / 10` (four times the mean) and applies a
four-segment piecewise-linear NTC curve, all in 0.1 °C:

| range of *v* | temperature |
|---|---|
| ≤ 590 | `0.7·v − 82` |
| 591 – 700 | `0.8·v − 139` |
| 701 – 825 | `1.05·v − 315` |
| ≥ 826 | `1.4·v − 603` |

The result is quantised to 0.5 °C and then **inverted**: `XDATA[0x30:31] = 700 − t`, so a higher
ADC reading means a lower temperature. Finally the signed trim `XDATA[0x0A]` is added.

Plausibility window **1 … 700** (0.1 … 70.0 °C). Outside it the reading becomes `0xFFFF` and
error code `IRAM[0x45] = 5` → display **F:05**. That corresponds to roughly ADC < 29 or > 232,
i.e. sensor open, shorted, or the wrong NTC type — matching the manual exactly.

`Heater_Regulate` (`0x1C2D`) is a time-proportional PI loop: period 400 main-loop passes,
integral term stepped ±1 per period and clamped to 0…50, on-time `= 8 × (setpoint + integral −
actual)`. `P4.7` is additionally blocked unless `actual < setpoint + 5.0 °C`.

### The setpoint limits

Edit buffer `XDATA[0x0012:0x0013]`, adjusted in **0.5 °C steps**, clamped at `0x0D16` / `0x0D2C`:

```
CODE:0d16  CLR CY
CODE:0d17  MOV DPTR,#0x13
CODE:0d1a  MOVX A,@DPTR
CODE:0d1b  SUBB A,#0x26      ; 0x0226 = 550 = 55.0 C
CODE:0d1d  MOV DPTR,#0x12
CODE:0d20  MOVX A,@DPTR
CODE:0d21  SUBB A,#0x02
CODE:0d23  JC   0x0d2c
CODE:0d25  MOV A,#0x02       ; clamp to
CODE:0d27  MOVX @DPTR,A
CODE:0d28  INC DPTR
CODE:0d29  MOV A,#0x26       ; 55.0 C
CODE:0d2b  MOVX @DPTR,A
CODE:0d2c  ...               ; lower clamp to 0x0064 = 100 = 10.0 C
```

So the **firmware already allows 10.0 – 55.0 °C**, even though the manual documents 50 °C as
the maximum. No firmware patch is needed to reach the higher setpoint — only the ability to
drive the keys, which §13 provides.

**These limits are not to be raised.** Widening the clamp is out of scope for this project by
decision, not by difficulty: the bound is the one thing standing between a key-injection bug
and an unbounded setpoint, and the heater's only other protection is a hardware STB at 135 °C
that the firmware can neither observe nor override (§27). The four immediates at `0x0D1B`,
`0x0D21`, `0x0D25` and `0x0D29` are recorded here to document where the bound lives, not as a
patch target.

### Error codes

| Display | Set at | Meaning |
|---|---|---|
| **F:03** | `0x0652` in `Auto_EvaluateSchedule` | automatic mode selected but all four programmes are empty |
| **F:05** | `0x259D` in `Temp_AcquireAndLinearise` | temperature outside 0.1 … 70.0 °C |
| **F:06** | `0x012A`, `0x042C` (RTC paths) | NVRAM / clock data lost → `NVRAM_LoadFactoryDefaults` |

---

## 7. Timebase

`Timer0_ISR` (`0x0138`) is the only interrupt in the firmware. Timer 0 runs in mode 2 with
reload `0x05`, overflowing every 251 machine cycles; the ISR divides by 100 and sets flag `0x1D`.

`Loop_WaitTickAndDivide` (`0x014F`) is the last call in `main`, and it **blocks at `0x0194`
until that flag appears**. So the entire main loop runs at a fixed one pass per tick. It also
runs three cascaded dividers:

| flag | divider | period | purpose |
|---|---|---|---|
| `0x1B` | ÷4 | ~100 ms | key auto-repeat phase — tap versus press-and-hold |
| `0x08` | ÷10 | ~1 s | the blink clock; also mirrored on pin **`P3.5`** |
| `0x1A` | **÷11** | ~11 s | 5 s low / 6 s high — the temperature ↔ clock alternation |

**The third divider is ÷11, not ÷10 like the two above it.** Its compare does `SETB CY`
before `SUBB #10`, which subtracts 11, where the other two do `CLR CY`. So the alternation is
not the symmetric 5/5 an earlier revision of this table claimed: the counter runs 1…11, the
flag is set at 5 and cleared at 11, giving **5 s low and 6 s high on an 11 s period**. Whether
that asymmetry was intended cannot be recovered — but it is the odd one out of the three.

The crystal is **12 MHz**, inferred rather than measured: that makes the tick
25 100 µs ≈ 25.1 ms, so the alternation's **low** phase is exactly 200 ticks ≈ 5 s, which is
the "im Wechsel von 5 Sekunden" the manual specifies. Everything else follows:

* heater PWM period, 400 passes → **10 s** (a sensible time-proportional cycle for a contactor)
* temperature recomputed every 41 passes → **≈ 1 s**
* watchdog refresh and the `P5.4` monoflop toggle → every **25 ms**

## 8. Display

Four digits in `XDATA[0x1C…0x1F]`, written straight to the SAA1064. `XDATA[0x1C]` is the
leftmost. Bit 7 is the decimal point; on digits 0 and 1 the two DPs together form the colon.

**`SevenSegFont` at `CODE:0x1745`**, 16 entries, `bit0 = a … bit6 = g`:

```
3F 06 5B 4F 66 6D 7D 07 7F 6F   '0'..'9'
77 7C 39 5E 79 71               'A' 'b' 'C' 'd' 'E' 'F'
```

Glyphs built inline elsewhere: `0x40` = `-`, `0x63` = **degree sign**, `0x73` = `P`,
`0x06` = `I`, `0x3E` = `U`, `0xC0` = `-` with DP.

`Panel_Update` (`0x1658`) switches on the screen number `IRAM[0x5D]`:

| # | renderer | shows |
|---|---|---|
| 0 | `Disp_ShowDashes` | `-- --` |
| 1 / 2 | `Disp_RenderClock_HHMM` | clock; **2** blinks the colon |
| 3 / 4 | `Disp_RenderTemperature` | `NN.N°`; **4** blinks (setpoint edit) |
| 5 | `Disp_RenderNibbles`, then digit0 = `-`, digit1 = `F` | **the `F:xx` fault display**, blanked on the other half of the blink |
| 6 | `Disp_RenderNibbles` | |
| 7 | `Disp_RenderNibbles`, digit0 = `U` | |
| 8 | `Disp_Render4Digit` | 4-digit decimal with colon |
| 9 | literal `00 73 00 06` | `P … I` — programme runs **with** fragrance |
| 10 | literal `00 73 00 3F` | `P … 0` — programme runs **without** fragrance |
| 11 | `Disp_Render4Digit_BlankLeading` | blinking |

Screens 9 and 10 are exactly the `I` / `0` the manual describes in §13.4.6.

`Disp_RenderTemperature` divides by 100 then 10, sets the DP on digit 1 and hard-codes the
degree sign in digit 3 — so 48.0 °C reads `48.0°`. `Disp_RenderNibbles` renders the value as
four nibbles, which is how the error code from `IRAM[0x45]` becomes `F:03` / `F:05` / `F:06`.

Colon blinking is done at `0x172C`: if flag `0x2A` is set, bit 7 is stripped from digits 0
and 1. The blinking screens load `0x2A` from the ~1 Hz flag `0x08`.

## 9. Panel LEDs

`Panel_PackLeds` (`0x1501`) builds three bytes, all **inverted on the way out** — LEDs are
active low.

### The programme indicators are a 4 × 3 matrix

Columns 1–4 are the four steam programmes; the three rows are **steam ON time**,
**steam OFF time** and **fragrance**.

| | prog 1 | prog 2 | prog 3 | prog 4 |
|---|---|---|---|---|
| **row 1** — ON time | `0x20`.0 | `0x20`.1 | `0x20`.2 | `0x20`.3 |
| **row 2** — OFF time | `0x20`.4 | `0x20`.5 | `0x20`.6 | `0x20`.7 |
| **row 3** — fragrance | `0x21`.4 | `0x21`.5 | `0x21`.6 | `0x21`.7 |

Both bytes come from `LedBitTable` at `CODE:0x1755`, a 1-of-N decoder
(`00 01 02 04 08 10 20 40 80 FF`):

* `XDATA[0x20] = LedBitTable[IRAM[0x47]]` — index 1–4 selects row 1, **index 5–8 selects
  row 2**
* `XDATA[0x21] = (LedBitTable[IRAM[0x48]] & 0x0F) << 4` — index 1–4 selects row 3
* index 9 → `0xFF`, used by the service menu to light everything

The proof that rows 1 and 2 share `XDATA[0x20]` is the `ADD A,#0x4` at **`0x1076`** in
`Prog_DriveMatrixAndDispatch`: the OFF-time step adds 4 to the programme number before the
table lookup, moving the indicator into the upper nibble.

`Prog_DriveMatrixAndDispatch` (`0x101D`) selects the row from `XDATA[0x0011]`:

| step | parameter | index | row | handler |
|---|---|---|---|---|
| 1 | ON time | `prog` | 1 | `Prog_EditOnTime`, then sets step 0 |
| 0 | OFF time | `prog + 4` | 2 | `Prog_EditOffTime` |
| 2 | fragrance | `prog` (into `0x48`) | 3 | `Prog_EditFragrance`, then next programme, step 1 |

At `0x10A6` both indices are cleared on alternate halves of the ~1 Hz flag `0x08`, so the
selected LED **blinks** — the manual's "obere LED … blinkt", then middle, then bottom.

**`XDATA[0x0018:0019]` = `Prog_TimeFloor`** is the running lower bound that makes overlapping
programmes impossible. One value is carried through the whole programming walk:

Addresses below are the instruction that writes the floor, not the function entry.

| step | write site | what happens to the floor |
|---|---|---|
| `Key_Automatik_EnterProgramming` | `0x09C1` | floor = 0 |
| `Prog_EditOnTime`, on `#` | `0x0D74` | floor = the ON time just confirmed |
| `Prog_EditOffTime`, every pass | `0x0F80` | OFF time clamped **up** to the floor |
| `Prog_EditFragrance`, on `#` (`0x0FDB`) | floor = this programme's OFF time, then next programme |
| `Prog_EditOnTime`, every pass (`0x0E4E`) | ON time clamped **up** to the floor |

So an OFF time can never precede its own ON time, and a programme can never start before the
previous one ends. Both editors additionally snap the value to the floor once it reaches
`0x05A0` = 1440 minutes, so times cannot wrap past midnight.

This is the mechanism behind two statements in the manual: "die Ausschaltzeit des jeweils
vorangegangenen Dampfprogramms [erscheint] als Einschaltzeit des nächsten Dampfprogramms", and
"ein Überschneiden von zwei aufeinanderfolgenden Dampfprogrammen ist ausgeschlossen" — including
§13.4.7's promise that it still holds when a time is changed after the fact, because the clamp
runs on every pass of the editor rather than only on confirmation.

While a programme is actually *running*, `Panel_BuildIndicatorFlags` (`0x09D3`) instead puts
the active programme number into `IRAM[0x47]` (row 1) and, if that programme uses fragrance,
into `IRAM[0x48]` (row 3).

### The function LEDs

| bit | LED |
|---|---|
| `XDATA[0x21]`.3 | Hand / manual |
| `XDATA[0x21]`.2 | Automatik |
| `XDATA[0x21]`.1:0 | **forced to 0 — these are the two key inputs** |
| `XDATA[0x22]`.0 / .1 | flags `0x07` / `0x0F` |
| `XDATA[0x22]`.2 | Licht |
| `XDATA[0x22]`.3 | Duft |
| `XDATA[0x22]`.5 / .6 | flags `0x1F` / `0x0C` |

## 10. Keys — all ten confirmed

Eight keys on slave `0x20` (→ `IRAM[0x3A]`) and two on slave `0x21` (→ `IRAM[0x39]`).
`IRAM[0x39]` bit 7 marks the scan on which the state **changed**, so the firmware tests
`0x39 == 0x80` for "just pressed" and `0x39 == 0x00` for "still held".

| slave | bit | key | evidence in the code |
|---|---|---|---|
| `0x20` | 0 `0x01` | **Temperatur** | `0x096F` table → `0x0996 Setpoint_BeginEdit` |
| `0x20` | 1 `0x02` | **Uhrzeit** | `0x096F` table → clock set; `0x0AD5` calls the RTC |
| `0x20` | 2 `0x04` | **↑ (left position) = increase** | `Setpoint_Edit` maps it to **+5**; `Clock_Edit` maps it to **hours** |
| `0x20` | 3 `0x08` | **↓ (right position) = decrease** | `Setpoint_Edit` maps it to **−5**; `Clock_Edit` maps it to **minutes** |
| `0x20` | 4 `0x10` | **Licht** | `0x0785`: `CJNE A,#0x10` then `CPL` flag `0x0A` at `0x078D` |
| `0x20` | 5 `0x20` | **Duft** | `0x0792`; and `0x1008` toggles the programme's fragrance byte |
| `0x20` | 6 `0x40` | **Abluft** | `0x06A3`: `CJNE A,#0x40` then toggles flag `0x02` → `P4.5` |
| `0x20` | 7 `0x80` | **Raute `#`** | the confirm entry in every editor table; advances `IRAM[0x2B]` |
| `0x21` | 0 `0x01` | **Automatik** | `0x096F` table → `0x09B2`, enters programming mode |
| `0x21` | 1 `0x02` | **Hand** | `0x067A`: `CJNE A,#0x82` (edge \| bit 1) then toggles flag `0x05` |

The arrow direction is confirmed twice over and matches the manual: "mittels **linker**
Pfeil-Taste eine **höhere** … mittels **rechter** Pfeil-Taste eine **niedrigere**".

Holding **Temperatur** or **Uhrzeit** makes its own LED blink from flag `0x1B` —
"LED über dieser Taste beginnt zu blinken" of §13.3.1 / §13.3.2.

**Service combination:** key code `0x8C` (`#` together with both arrows) held for about
80 scans reaches `0x22D1`, which clears `XDATA[0x05]`, `XDATA[0x06]` and **`XDATA[0x0A]`, the
temperature calibration trim**, and sets `XDATA[0x08] = 0x0F`. Worth knowing before you press
things at random.

## 11. Service mode and the EEPROM

**`P3.4` pulled LOW selects service mode.** `Ui_Dispatch` (`0x11F0`) opens with
`JNB 0x17, …`: when the debounced `P3.4` flag is set, the entire normal UI is replaced by
`Service_MenuStateMachine`. The same flag gates `Out_DirectFromFlags`, which drives every
relay straight from its key flag. This is the `Normal` / `Service` selection on the panel
cable (wire 13, green, labelled *Service* on the wiring diagram) — previously a guess, now
confirmed from the code.

A **24Cxx EEPROM at I²C address `0x50`** hangs off a second, completely separate bit-banged
bus on `P5.5` (SDA) / `P5.6` (SCL). Unlike the panel bus these pins are driven directly, not
through inverting buffers. `Eep_LoadServiceParams` (`0x20DA`) reads four bytes at start-up:

| EEPROM | → XDATA | range | meaning |
|---|---|---|---|
| 1 | `0x08` | 0 … 30 | fragrance-pump dose time (`FragrancePump_DoseTimer`, drives `P4.0`) |
| 2 | `0x05` | 0 / 1 | enables the `#` key to toggle **`P4.2`** from the normal display |
| 3 | `0x06` | 0 / 1 | enables hysteresis mode for **`P4.4`** in `Heater_Regulate` |
| 4 | `0x0A` | −100 … +100 | **temperature calibration trim, ±10.0 °C in 0.5 °C steps** |

The service-menu index `IRAM[0x2B]` doubles as the EEPROM word address, so pressing `#` in
item *n* writes that byte to EEPROM address *n*. Items 1–3 use the generic ±1 editor
`Service_EditByteParam`; item 4 is `Service_EditTempTrim`, which shows the **live measured
temperature** on screen 4 while you adjust — i.e. it is designed to be trimmed against a
reference thermometer.

That also answers what `P4.2` is *for*: an output enabled by a service option and operated
with the `#` key. Which physical relay it is (K103 Zuluft or K105 Extern) is still the one
open measurement.

## 12. The factory relay test

`ControlLoop` calls `Toggle_P3_1` (`0x1DCF`, literally `CPL P3.1`) every pass, then
`TestMode_LoopbackDetect` (`0x18EE`) samples `P3.0`. If `P3.0` follows `P3.1` — the two pins
strapped together on a test connector — matching high and low counters both reach 4 and
`XDATA[0x25:0x26]` is set to 1. `ControlLoop` then routes to `0x1964` **instead of** the
normal control chain, which steps through the relays one at a time.

So the sequence at `0x1964` is a production test that cannot be reached accidentally; it
needs a `P3.1 → P3.0` loopback. Earlier marked unverified — now settled.

Each of the ten steps is gated on a three-bit pattern presented on `P1.0`–`P1.2`, which is
how the jig advances it. Every step first calls `Outputs_AllOff` + `Outputs_UpdateP4`, so only
one relay is ever energised at a time until step 8:

| step | at | `P1.2` `P1.1` `P1.0` | energises |
|---|---|---|---|
| 0 `AllOff` | `0x19A0` | 1 1 1 | nothing — the resting state |
| 1 `Steam` | `0x19CF` | 1 1 0 | `P4.6` steam enable |
| 2 `Abluft` | `0x1A02` | 1 0 1 | `P4.5` Abluft |
| 3 `P4_4` | `0x1A35` | 0 1 1 | `P4.4` K103 Zuluft |
| 4 `Light` | `0x1A68` | 1 1 0 | `P4.3` light |
| 5 `Option` | `0x1A9B` | 1 0 1 | `P4.2` option relay |
| 6 `Pump` | `0x1ACE` | 0 1 1 | `P4.0` fragrance pump |
| 7 `Heater` | `0x1B01` | 1 1 0 | `P4.7` heater |
| 8 `AllOn` | `0x1B33` | 1 0 1 | all seven together |
| 9 `FinalOff` | `0x1B74` | 0 1 1 | nothing, then wrap to step 1 |

The pattern cycles `110`, `101`, `011` three times over, so the jig needs one three-position
input and no memory of where it is.

Two details of the coding are easy to get wrong, and both were got wrong in the first
reconstruction before `sim/signals.py` caught them at the pins. Steps 8 and 9 sit close enough
to the end of the function to branch **straight to the exit**, where steps 0–7 branch to the
next test — so their conditional jumps read the other way round, and copying the earlier
shape inverts all six conditions. And the `step == 10 → step = 1` wrap at `0x1B97` is the
function's common tail, reached by the path that has *just* incremented the step, so the wrap
happens in the same pass rather than the next one.

## 13. How to add the external interface

Three routes, in increasing order of effort.

### 13a. Steam and light: use the terminals that already exist

The manual (§12.6) documents potential-free inputs for **Dampf Ein/Aus** (the coin-op input)
and **Licht Ein/Aus** on the main terminal strip. The firmware confirms them: `P1.2` XORs into
the light output exactly like a two-way switch, and `P1.1` gates the steam scheduler.

Two relay or optocoupler outputs on those terminals give you steam and light with **no changes
to anything**. This is the safe, reversible half of the job. Note the manual's warning:
*keine Fremdspannung anlegen* — dry contacts only.

The two inputs behave **differently**, and this is the single most useful thing to get right:

* **`P1.1` (*Muenz*, terminals 21–22) is a level enable, not a toggle.** Open forces
  `SteamDemand = 0` on every pass of the control loop, in both auto and manual mode. In this
  machine the pair is bridged by a red shorting link (§28) — that link is the reason the unit
  makes steam. Swap it for your relay contact and you have unambiguous external steam on/off,
  with no state to keep track of.
* **`P1.2` (*Licht*, terminals 19–20) is a genuine changeover.** It **XORs** into the light
  output rather than forcing it, so the external contact is a toggle. After a power cycle or a
  panel key press the mapping between contact state and lamp state can invert. If the add-on
  also listens to the LED traffic (§13b) it can see the actual state and correct itself with one
  extra toggle; without that feedback it is open-loop and will occasionally be out of phase.

That leaves the fan and the temperature.

### 13b. Fan and temperature: injection on the panel keys — recommended

The keys are nothing but contacts pulling PCF8574 inputs low. So you do **not** need to talk
I²C to press a key: wire an open-drain output (or a small optocoupler / MOSFET) **in parallel
with each key contact** you care about, on slave `0x20` bits 0–7 and slave `0x21` bits 0–1.
An ESP32 or similar then "presses" the fan key directly, and drives the temperature by the same
sequence a person would — hold the temperature key, step with the arrows, confirm with `#`.

At the same time, put the ESP32's I²C pins on the bus **as a listener only** and decode the
writes to `0x38`: that gives you the live display (temperature, clock, `F:xx`) and, from the
writes to `0x21`/`0x22`/`0x23`, every panel LED — so you know whether steam, light, fan,
fragrance and automatic mode are currently on. That closes the loop: step the setpoint, read
the display back, stop when it matches.

Because the C515 is the only master, this arrangement never contends for the bus.

Note the second panel connector (`Anzeige 2` on the terminal strip, and the duplicated SCL/SDA
pairs in the firmware): you can most likely hang the add-on there instead of splicing into the
existing panel cable. **Both `Anzeige` ports are confirmed unwired in this machine** (§28), so the screws
are free — but they are *write-only* (§25: bus B has no return optocoupler), which makes them a
display tap only. Key injection still has to happen at the panel's own key contacts. Verify with
a meter which of terminals 3–6 / 7–10 are +, −, SCL and SDA before relying on it.

### 13c. Full panel emulation

Replace the panel entirely and have your own board answer as `0x20`–`0x23` and `0x38`. Cleanest
result, but you become responsible for every key and LED, and you lose the original panel.
Only worth it if you want to redesign the user interface as well.

### What I would *not* do

Patch the firmware to add a serial interface. The UART pins (`P3.0`/`P3.1`) are already used as
GPIO, there is free code space but no free I/O, you would need an EPROM programmer, and — most
importantly — every output passes through the redundant-flag scheme and the watchdog check in
§4. Any new code path that writes `P4` outside `Outputs_UpdateP4` will trip the safety check
and reset the CPU. Key injection sidesteps all of this and keeps the original safety behaviour
completely intact.

---

## 15. Function index

All 103 functions in the ROM are named; nothing is left as `FUN_*`.

**Start-up and timebase**

`0x25B2` _RESET · `0x0223` main · `0x000E` Timer0_Init · `0x0138` Timer0_ISR · `0x014F` Loop_WaitTickAndDivide · `0x0027` NVRAM_ValidateAll · `0x0100` RTC_CheckValid_SetF06 · `0x019A` Watchdog_ServiceAndCheck · `0x23D7` ADC_Init

**Control loop and outputs**

`0x1DD2` ControlLoop · `0x1FE8` Panel_And_Outputs_Update · `0x1C2D` Heater_Regulate · `0x1E48` Outputs_UpdateP4 · `0x1E01` Outputs_AllOff · `0x1BAB` Out_P4_6_SteamEnable · `0x1BDB` Out_P4_5_Abluft · `0x1BE8` Out_P4_3_Light · `0x1BFA` Out_P4_0_FragrancePump · `0x1C20` Out_P4_2_OptionRelay · `0x1D6A` Out_DirectFromFlags · `0x0590` Auto_EvaluateSchedule · `0x089B` FragrancePump_DoseTimer · `0x092A` Option_HashKeyTogglesP4_2

**Temperature**

`0x23E6` Temp_AcquireAndLinearise

**Clock and NVRAM**

`0x03B1` RTC_GetMinutesSinceMidnight · `0x043D` RTC_SetTimeOfDay · `0x10CE` NVRAM_LoadFactoryDefaults

**Panel bus (I²C on P1)**

`0x0003` I2C_SetSCL · `0x1799` I2C_SetSDA · `0x178F` I2C_BitDelay · `0x17A1` I2C_ReadByte · `0x17E2` I2C_WriteBit · `0x17F4` I2C_WriteByte_GetAck · `0x183E` I2C_Start_SendAddr · `0x1857` I2C_Stop · `0x15B8` Panel_ReadKeys_PCF8574 · `0x14CC` Panel_WriteDisplay_SAA1064 · `0x156F` Panel_WriteLeds_PCF8574 · `0x1501` Panel_PackLeds · `0x1658` Panel_Update · `0x09D3` Panel_BuildIndicatorFlags

**Display renderers**

`0x125D` Disp_ShowDashes · `0x126C` Disp_RenderClock_HHMM · `0x12F6` Disp_RenderTemperature · `0x1358` Disp_RenderNibbles · `0x13C3` Disp_Render4Digit · `0x1449` Disp_Render4Digit_BlankLeading

**User interface**

`0x11F0` Ui_Dispatch · `0x0946` Key_TopLevelMenu · `0x04EE` Key_FastRepeatTick · `0x0515` Key_Automatik_ShortPress · `0x09B2` Key_Automatik_EnterProgramming · `0x068B` Key_Abluft_AndFanRunOn · `0x0728` Key_Licht_AndLightTimeout · `0x0790` Key_Duft · `0x09CF` Key_Duft_BeginAmountEdit · `0x0996` Setpoint_BeginEdit · `0x0C7A` Setpoint_Edit · `0x0B4F` Clock_Edit · `0x0B87` Clock_Save · `0x0B9D` Clock_PlusHour · `0x0BC7` Clock_PlusMinute · `0x0C4C` Clock_WrapAndShow · `0x07B2` Fragrance_AmountEdit · `0x07FC` Fragrance_Plus1 · `0x0821` Fragrance_Minus1 · `0x0844` Fragrance_ClampAndShow · `0x0D54` Prog_EditOnTime · `0x0E83` Prog_EditOffTime · `0x0FB9` Prog_EditFragrance · `0x101D` Prog_DriveMatrixAndDispatch · `0x10B1` Error_DisplayAndAck

**Digital inputs**

`0x18A0` Input_Debounce_P1_0 · `0x186C` Input_Debounce_P1_1 · `0x1887` Input_Debounce_P3_4 · `0x18B9` Input_Edge_P1_2 · `0x18DB` Inputs_SampleAll · `0x1DCF` Toggle_P3_1 · `0x18EE` TestMode_LoopbackDetect · `0x1964` FactoryTest_RelaySequence

**EEPROM bus (I²C on P5) and service menu**

`0x1FEF` Eep_SetSCL · `0x1FFA` Eep_SetSDA · `0x2005` Eep_ReadSDA · `0x2011` Eep_ReadByte · `0x204A` Eep_WriteBit · `0x205C` Eep_WriteByte_GetAck · `0x2093` Eep_Start_SendAddr · `0x20AC` Eep_Stop · `0x20C1` Eep_WriteByteAt · `0x20DA` Eep_LoadServiceParams · `0x2248` Service_MenuStateMachine · `0x217A` Service_EditByteParam · `0x21F4` Service_EditTempTrim · `0x2119` Key_ToggleHelper

**Keil C51 runtime**

`0x263E` Keil_LoadViaGenericPtr · `0x2659` Keil_AddToViaGenericPtr · `0x267D` Keil_Mul16 · `0x2691` Keil_UDiv16 · `0x26E6` Keil_SDiv16 · `0x271C` Keil_Add8To16AtDptr · `0x2732` Keil_Store32Xdata · `0x273E` Keil_SwitchDispatch · `0x2764` Keil_SwitchDispatch16

## 16. Variable map

All global bit flags and IRAM byte variables are named in the database (50 flags, 92 bytes).
Ghidra had labelled `0x08`–`0x1F` as `BANK1_R0`…`BANK3_R7`, which was misleading: **`RS0`/`RS1`
are never written anywhere in the ROM**, so only bank 0 is ever selected and `0x08`–`0x1F` are
ordinary globals.

16-bit quantities are stored **big-endian** (high byte at the lower address). They are now
**typed** in the database — `short` for counters and values, and a `xdata_ptr` typedef (a
2-byte pointer whose target space is set to `EXTMEM`) for the eleven NVRAM pointers — so they
appear under a single name rather than as `_Hi` / `_Lo` pairs. No `_Hi` / `_Lo` labels remain.

### Bit flags — IRAM `0x20`–`0x26`, bit addresses `0x00`–`0x37`

Every relay is a complementary pair; the pin is driven on only when `_On == 1 && _Off == 0`
(§4).

| bit | name | bit | name |
|---|---|---|---|
| `0x0E` / `0x28` | `Req_P4_0_Pump_On` / `_Off` | `0x04` / `0x1E` | `Req_P4_4_On` / `_Off` |
| `0x21` / `0x10` | `Req_P4_1_Unused_On` / `_Off` | `0x22` / `0x11` | `Req_P4_5_Abluft_On` / `_Off` |
| `0x00` / `0x19` | `Req_P4_2_Option_On` / `_Off` | `0x25` / `0x14` | `Req_P4_6_Steam_On` / `_Off` |
| `0x27` / `0x18` | `Req_P4_3_Light_On` / `_Off` | `0x06` / `0x20` | `Req_P4_7_Heater_On` / `_Off` |

What the UI asks for, before `Outputs_UpdateP4` turns it into a pin:

`0x05 SteamDemand` · `0x02 Want_Abluft` · `0x0A Want_Light_Panel` · `0x0B Want_OptionRelay` ·
`0x12 Want_FragrancePump` · `0x03 Want_Heater_ServiceMode` · `0x13 Want_P4_4_ServiceMode` ·
`0x1C Prog_FragranceEnabled`

The eight panel LEDs — one per non-arrow key, which is why there are exactly eight:

| bit | LED | set by |
|---|---|---|
| `0x01` | `Led_Hand` | `Panel_BuildIndicatorFlags`, when steam runs in manual mode |
| `0x07` | `Led_Temperatur` | `Setpoint_Edit` — blinks from the 1 Hz flag while editing |
| `0x09` | `Led_Automatik` | tracks NVRAM `0x0790` |
| `0x0C` | `Led_Raute` | on while `RauteLedFlashTimer` runs — the "LED leuchtet kurz auf" |
| `0x0D` | `Led_Duft` | `Key_Duft` |
| `0x0F` | `Led_Uhrzeit` | `Clock_WrapAndShow` — blinks while editing |
| `0x1F` | `Led_Abluft` | follows `Want_Abluft` |
| `0x26` | `Led_Licht` | follows the panel-XOR-wall-switch result |

Inputs: `0x15 In_P3_0_Loopback` · `0x17 In_ServiceModeSelected` ·
`0x23 In_ExtLightSwitchToggle` · `0x24 In_P1_0_SafetyChain` · `0x2B In_P1_2_EdgeState`

Timebase: `0x1D Tick_25ms` · `0x1B Tick_100ms_RepeatPhase` · `0x08 Tick_1Hz_Blink` ·
`0x1A Tick_5s_Alternate` · `0x2A Blink_ColonOff`

Control and scratch: `0x2C Heat_HystA` · `0x2D Heat_HystB` · `0x29 DuftScreenActive` ·
`0x2F ToggleHelper_Result` · `0x30 Scratch_Bool` · `0x31 I2C_SendNackOrBit` ·
`0x32 Eep_BitValue` · `0x33 Panel_I2C_BitValue`

### IRAM byte variables

| addr | name | addr | name |
|---|---|---|---|
| `0x08` | `KeyRepeat_SubCount` | `0x45` | **`ErrorCode`** (3, 5, 6 → `F:xx`) |
| `0x09` | `AutoKeyHold` (short) | `0x46` | `P1_1_DebounceState` |
| `0x0B` | `PumpDoseCount` (short) | `0x47` | `LedMatrixIdx_Row1or2` |
| `0x11` | `Defaults_StepCount` | `0x48` | `LedMatrixIdx_Row3` |
| `0x12` | `AbluftRunOnA` (short, 3 min) | `0x4D` | **`Setpoint`** (short, 0.1 °C) |
| `0x14` | `AbluftRunOnB` (short, 10 min) | `0x51` | **`Temperature`** (short, 0.1 °C) |
| `0x16:17` | `KeysNew_S21/S20` | `0x58` | `UiState` |
| `0x18:19` | `KeysStable_S21/S20` | `0x5A` | `Panel_I2C_AckBit` |
| `0x1A:1B` | `KeysPrev_S21/S20` | `0x5B` | `KeyHoldCount` (short) |
| `0x27` | `Tick_SubCount` | `0x5D` | `ScreenNum` |
| `0x28`/`0x29`/`0x2A` | `Div_1Hz` / `Div_5s` / `Div_FastRepeat` | `0x5E`…`0x65` | the four input debounce pairs |
| `0x2E` | `RauteLedFlashTimer` | `0x66` | `Heat_CycleCount` (short, period 400) |
| `0x2F` | `I2C_ShiftScratch` | `0x68` | `Heat_OnTime` (short) |
| `0x32` | `I2C_RxByte` | `0x6C` | `Heat_Integral` (short, 0…50) |
| `0x35:36` | `DispValue` | `0x6E` | `Heat_Error` (short) |
| `0x39:3A` | **`Keys`** — one 16-bit value | `0x70` | `Heat_Target` (short) |
| | slave `0x21` high, `0x20` low, bit 15 = changed | `0x72`/`0x73` | `ToggleHelper_CountA/B` |
| | | `0x78` | `Service_MaxValue` |

Thirteen `Ptr_*` variables, all typed `xdata_ptr`, hold pointers into the TimeKeeper NVRAM and are set up at the top of
whichever routine uses them. The address after each arrow is what the pointer *holds*, not
where the pointer lives: `Ptr_Setpoint` → `0x07F0`, `Ptr_Prog` → `0x07A0 + 5n`,
`Ptr_AutoMode` → `0x0790`, `Ptr_Nvram0791`, `Ptr_FragAmount` → `0x07C0`, and one each for the
seven RTC registers `Ptr_RtcCtl`, `Ptr_RtcSec`, `Ptr_RtcMin`, `Ptr_RtcHour`, `Ptr_RtcDay`,
`Ptr_RtcDate`, `Ptr_RtcMonth`, `Ptr_RtcYear`.

`IRAM[0x0D]` is `FragrancePeriod` (short) and `IRAM[0x30]` is `Dead_Iram30` — the latter was
briefly labelled `Temp_Scratch` on no evidence; neither byte is ever referenced, so it belongs
with the dead variables in §18.

Note that the same numeric value means different things in different instruction forms:
`SETB 0x12` is bit `0x12` (which lives in IRAM `0x22`), while `MOV 0x12,#0x1C` is IRAM byte
`0x12`. Ghidra keeps these in separate `BITS` and `INTMEM` spaces, so the names do not collide.

XDATA variables are named too — 62 symbols in Ghidra's `EXTMEM` space, listed in §2. The
decompiler resolves `MOV DPTR,#imm` / `MOVX` pairs into `EXTMEM` references, so these names do
show up in the C output.

## 17. The Keil C51 initialisation table — CODE `0x024E`–`0x03B0`

### How it is reached

`_RESET` at `0x25B2` is the standard Keil `?C_START`:

```
25B2  MOV  R0,#0x7F        ; clear IDATA 0x7F down to 0x01
25B4  CLR  A
25B5  MOV  @R0,A
25B6  DJNZ R0,0x25B5
25B8  MOV  SP,#0x7C        ; stack runs from 0x7D upward
25BB  LJMP 0x25F9
25F9  MOV  DPTR,#0x024E    ; <- the initialisation table
25FC  ...                  ; interpreter loop
25BE  LJMP 0x0223          ; when the table ends: main()
```

So IDATA is already zeroed before the table runs; the table exists to apply the *declared*
initial values, which is why most of its records still write zero — Keil emits a record for
every initialised variable regardless of whether the value happens to be 0.

The table occupies **`0x024E`–`0x03B0`**, 355 bytes, and is terminated by the `0x00` at
`0x03B0`. `RTC_GetMinutesSinceMidnight` begins immediately after at `0x03B1`. The 8-byte
bit-mask table `01 02 04 08 10 20 40 80` that the bit records index through `MOVC A,@A+PC`
sits just above the interpreter at `0x25F1`–`0x25F8`.

### Record format

Each record starts with a control byte. Bits 5:0 are a count; if bit 5 is set the count is
16-bit and one further byte follows. Bits 7:6 select the record type:

| `ctl & 0xC0` | type | payload | handler |
|---|---|---|---|
| `0x00` | IDATA byte fill | 1-byte destination, then *count* data bytes | `0x25C1`, stores with `MOV @R0,A` |
| `0x80` | PDATA byte fill | as above | `0x25C1`, stores with `MOVX @R0,A` |
| `0x40` | XDATA block | 2-byte big-endian destination, then *count* data bytes | `0x261B`, `MOVX @DPTR,A` |
| `0xC0` | bit fill | *count* bit addresses, one byte each | `0x25D3` |

Types `0x00` and `0x80` share the same handler and are told apart by the carry left over from
the `ADD A,A` at `0x2615`.

Only records of type `0x40` appear with an extended count in this firmware, and only for the
four-byte blocks; every other record has a count of 1 or 2.

### The bit-record trap

The bit handler computes the byte address as `0x20 + (bitaddr >> 3)` and the mask as
`masktable[bitaddr & 7]`, then branches on carry at `0x25E5` to choose between

```
25E7  CPL A ; ANL A,@R0     ; clear the bit
25EB  ORL A,@R0             ; set the bit
```

It is tempting to read that carry as coming from the record type, but it does not — it is
clobbered in between by the `CLR CY` / `RLC A` at `0x25DC`–`0x25DD`, so **the carry is bit 7 of
the bit address**. Every bit address in this table is below `0x80`, so every `0xC0` record
*clears* its bit. Reading it the other way round would suggest the firmware lights every LED
and asserts every relay request at power-on, which it plainly does not.

### Power-on state

Almost every record writes zero. These are the ones that do not:

| variable | value | why it matters |
|---|---|---|
| `UiState` (`IRAM[0x58]`) | 1 | start on the normal display |
| `AbluftRunOnB` (`IRAM[0x14]`) | `0x5DC0` = 24000 | the 10-minute fan run-on starts already **expired** |
| `Nvram_ValidFlag` (`XDATA[0x0007]`) | 1 | assume valid until `NVRAM_ValidateAll` says otherwise |
| `Prog_EditIndex` (`XDATA[0x0010]`) | 1 | programme 1 |
| `Prog_EditStep` (`XDATA[0x0011]`) | 1 | start the programming walk on the ON time |
| `Fragrance_Amount` (`XDATA[0x0016]`) | `0x0032` = 50 | the documented default dose |
| `Temp_Linearised` (`XDATA[0x0030]`) | `0x01E0` = 480 | 48.0 °C, so the first pass has a plausible reading |

An earlier revision of this table listed only the first, third and fourth. The seven above
are the complete set: the table was re-parsed from the ROM by `sim/geninit.py`, which walks
all 105 records and ends exactly on the `0x00` at `0x03B0`.
| `Prog_EditStep` (`XDATA[0x0011]`) | 1 | the on-time step |
| `Fragrance_Amount` (`XDATA[0x0016:17]`) | 50 | the documented factory dose |
| `AbluftRunOnB` (`IRAM[0x14:15]`) | `0x5DC0` = 24000 | starts already expired — 10 min at 25 ms |
| `Temp_Linearised` (`XDATA[0x0030:31]`) | `0x01E0` = 480 | **the cabin reads 48.0 °C at power-on** |

That last one is deliberate rather than accidental. For the first second, until 40 ADC samples
have been averaged, the controller believes the cabin sits at exactly 48.0 °C — the same as the
factory setpoint — so the heater cannot demand anything on the first pass through
`Heater_Regulate`.

The table is also a complete inventory of the firmware's globals: every variable with static
storage appears here exactly once. That is how the remaining unnamed variables in §16 were
found, and how the dead ones in §18 were confirmed to be dead.

In the Ghidra database the region is now defined as a byte array labelled `C51_InitTable`
rather than left partly disassembled as code, with the format notes above as a plate comment.

### A caveat on pointer types

Ghidra's plain `pointer` resolves into the space the data itself lives in, so a `pointer` at
`INTMEM:2C` reads as `INTMEM:0000` — wrong, because these variables hold **XDATA** addresses.
The database therefore uses a `xdata_ptr` typedef with its address-space setting forced to
`EXTMEM`, and the thirteen `Ptr_*` variables now resolve correctly. Worth knowing before adding
any further pointer types to this program.

### Applied to memory

The table has also been **executed against the database** (`~/ghidra_scripts/DgApplyInit.java`),
so IRAM and XDATA now hold the state `main()` is entered with rather than all zeros. The script
reproduces the interpreter exactly: it first performs `_RESET`'s clear of IDATA `0x01`–`0x7F`,
then walks the records and applies each IDATA fill, XDATA block and bit clear.

It applied 71 IRAM bytes, 47 XDATA bytes and 30 bit clears, leaving exactly nine non-zero
locations:

```
IRAM  0x14 = 0x5D   AbluftRunOnB_Hi        XDATA 0x0011 = 0x01  Prog_EditStep
IRAM  0x15 = 0xC0   AbluftRunOnB_Lo        XDATA 0x0017 = 0x32  Fragrance_Amount_Lo
IRAM  0x58 = 0x01   UiState                XDATA 0x0030 = 0x01  Temp_Linearised_Hi
XDATA 0x0007 = 0x01 Nvram_ValidFlag        XDATA 0x0031 = 0xE0  Temp_Linearised_Lo
XDATA 0x0010 = 0x01 Prog_EditIndex
```

Those are precisely the nine the hand decode above predicts, which is a useful independent
check on both.

**Why this is safe.** Ghidra's decompiler substitutes stored bytes as constants only for memory
it believes cannot change. Every RAM block here is marked read/write — and `XDATA` is
additionally volatile — so nothing is folded: `main()` still *reads* `RunMode_Hi` rather than
seeing a literal `0`, and `Heater_Regulate` still compares `Temperature_Hi` against
`Setpoint_Hi`. Both were re-decompiled to confirm this after the values were written. If you
ever add an initialised **read-only** block to this program, expect the opposite behaviour.

Bit flags are not written into Ghidra's separate `BITS` space; they live physically in IRAM
`0x20`–`0x26`, and those bytes carry the cleared values.

### Full decode

| at | target | name | value |
|---|---|---|---|
| `024E` | XDATA `0x0008` | `Opt_PumpDoseTime` | `00` |
| `0252` | XDATA `0x0005` | `Opt_HashTogglesP4_2` | `00` |
| `0256` | XDATA `0x0006` | `Opt_P4_4_Hysteresis` | `00` |
| `025A` | XDATA `0x000B` | `Dead_SkippedServiceParam` | `00` |
| `025E` | XDATA `0x000A` | `TempCalTrim` | `00` |
| `0262` | IRAM `0x46` | `P1_1_DebounceState` | `00` |
| `0265` | IRAM `0x39…0x3A` | `Keys` (one 16-bit value) | `00 00` |
| `0269` | IRAM `0x5B…0x5C` | `KeyHoldCount` | `00 00` |
| `026D` | bit `0x17` | `In_ServiceModeSelected` | cleared |
| `026F` | bit `0x24` | `In_P1_0_SafetyChain` | cleared |
| `0271` | bit `0x23` | `In_ExtLightSwitchToggle` | cleared |
| `0273` | bit `0x15` | `In_P3_0_Loopback` | cleared |
| `0275` | bit `0x16` | `Dead_Bit16` | cleared |
| `0277` | IRAM `0x51…0x52` | `Temperature` | `00 00` |
| `027B` | IRAM `0x35…0x36` | `DispValue` | `00 00` |
| `027F` | IRAM `0x5D` | `ScreenNum` | `00` |
| `0282` | IRAM `0x47` | `LedMatrixIdx_Row1or2` | `00` |
| `0285` | IRAM `0x48` | `LedMatrixIdx_Row3` | `00` |
| `0288` | bit `0x09` | `Led_Automatik` | cleared |
| `028A` | bit `0x01` | `Led_Hand` | cleared |
| `028C` | bit `0x07` | `Led_Temperatur` | cleared |
| `028E` | bit `0x0F` | `Led_Uhrzeit` | cleared |
| `0290` | bit `0x26` | `Led_Licht` | cleared |
| `0292` | bit `0x0D` | `Led_Duft` | cleared |
| `0294` | bit `0x1F` | `Led_Abluft` | cleared |
| `0296` | bit `0x0C` | `Led_Raute` | cleared |
| `0298` | bit `0x02` | `Want_Abluft` | cleared |
| `029A` | bit `0x05` | `SteamDemand` | cleared |
| `029C` | bit `0x0A` | `Want_Light_Panel` | cleared |
| `029E` | bit `0x13` | `Want_P4_4_ServiceMode` | cleared |
| `02A0` | bit `0x03` | `Want_Heater_ServiceMode` | cleared |
| `02A2` | bit `0x1C` | `Prog_FragranceEnabled` | cleared |
| `02A4` | bit `0x12` | `Want_FragrancePump` | cleared |
| `02A6` | bit `0x0B` | `Want_OptionRelay` | cleared |
| `02A8` | bit `0x08` | `Tick_1Hz_Blink` | cleared |
| `02AA` | bit `0x1A` | `Tick_5s_Alternate` | cleared |
| `02AC` | bit `0x1B` | `Tick_100ms_RepeatPhase` | cleared |
| `02AE` | XDATA `0x0001…0x0004` | `—` | `00 00 00 00` |
| `02B5` | IRAM `0x45` | `ErrorCode` | `00` |
| `02B8` | IRAM `0x58` | `UiState` | `01  **= 1**` |
| `02BB` | XDATA `0x0007` | `Nvram_ValidFlag` | `01  **= 1**` |
| `02BF` | IRAM `0x2B` | `—` | `00` |
| `02C2` | IRAM `0x2E` | `RauteLedFlashTimer` | `00` |
| `02C5` | IRAM `0x4D…0x4E` | `Setpoint` | `00 00` |
| `02C9` | IRAM `0x30…0x31` | `Temp_Scratch` | `00 00` |
| `02CD` | IRAM `0x2F` | `I2C_ShiftScratch` | `00` |
| `02D0` | IRAM `0x32` | `I2C_RxByte` | `00` |
| `02D3` | IRAM `0x59` | `Dead_Iram59` | `00` |
| `02D6` | IRAM `0x5A` | `Panel_I2C_AckBit` | `00` |
| `02D9` | IRAM `0x53` | `Dead_Iram53` | `00` |
| `02DC` | IRAM `0x28` | `Div_1Hz` | `00` |
| `02DF` | IRAM `0x29` | `Div_5s` | `00` |
| `02E2` | IRAM `0x2A` | `Div_FastRepeat` | `00` |
| `02E5` | XDATA `0x001A…0x001B` | `Fragrance_EditBuf` | `00 00` |
| `02EA` | XDATA `0x0016…0x0017` | `Fragrance_Amount` | `00 32  **= 50**` |
| `02EF` | XDATA `0x0014…0x0015` | `Clock_EditBuf` | `00 00` |
| `02F4` | XDATA `0x0012…0x0013` | `Setpoint_EditBuf` | `00 00` |
| `02F9` | XDATA `0x0010` | `Prog_EditIndex` | `01  **= 1**` |
| `02FD` | XDATA `0x0011` | `Prog_EditStep` | `01  **= 1**` |
| `0301` | XDATA `0x0018…0x0019` | `Prog_TimeFloor` | `00 00` |
| `0306` | XDATA `0x000C…0x000D` | `Light_TimerA` | `00 00` |
| `030B` | XDATA `0x000E…0x000F` | `Light_TimerB` | `00 00` |
| `0310` | IRAM `0x12…0x13` | `AbluftRunOnA` | `00 00` |
| `0314` | IRAM `0x14…0x15` | `AbluftRunOnB` | `5D C0  **= 24000**` |
| `0318` | bit `0x29` | `DuftScreenActive` | cleared |
| `031A` | IRAM `0x09…0x0A` | `AutoKeyHold` | `00 00` |
| `031E` | IRAM `0x0B…0x0C` | `PumpDoseCount` | `00 00` |
| `0322` | IRAM `0x0F…0x10` | `—` | `00 00` |
| `0326` | IRAM `0x11` | `Defaults_StepCount` | `00` |
| `0329` | IRAM `0x1C…0x1D` | `—` | `00 00` |
| `032D` | IRAM `0x1E…0x1F` | `—` | `00 00` |
| `0331` | IRAM `0x16…0x17` | `KeysNew_S21 / KeysNew_S20` | `00 00` |
| `0335` | IRAM `0x18…0x19` | `KeysStable_S21 / KeysStable_S20` | `00 00` |
| `0339` | IRAM `0x1A…0x1B` | `KeysPrev_S21 / KeysPrev_S20` | `00 00` |
| `033D` | IRAM `0x5E` | `P1_1_Prev` | `00` |
| `0340` | IRAM `0x5F` | `P1_1_Last` | `00` |
| `0343` | IRAM `0x60` | `P3_4_Prev` | `00` |
| `0346` | IRAM `0x61` | `P3_4_Last` | `00` |
| `0349` | IRAM `0x62` | `P1_0_Prev` | `00` |
| `034C` | IRAM `0x63` | `P1_0_Last` | `00` |
| `034F` | IRAM `0x64` | `P1_2_Prev` | `00` |
| `0352` | IRAM `0x65` | `P1_2_Last` | `00` |
| `0355` | bit `0x2B` | `In_P1_2_EdgeState` | cleared |
| `0357` | bit `0x2E` | `—` | cleared |
| `0359` | bit `0x2C` | `Heat_HystA` | cleared |
| `035B` | bit `0x2D` | `Heat_HystB` | cleared |
| `035D` | IRAM `0x6E…0x6F` | `Heat_Error` | `00 00` |
| `0361` | IRAM `0x6C…0x6D` | `Heat_Integral` | `00 00` |
| `0365` | IRAM `0x70…0x71` | `Heat_Target` | `00 00` |
| `0369` | XDATA `0x0023…0x0024` | `Loopback_LowCount` | `00 00` |
| `036E` | XDATA `0x002B…0x002C` | `Loopback_HighCount` | `00 00` |
| `0373` | XDATA `0x0025…0x0026` | `RunMode` | `00 00` |
| `0378` | XDATA `0x0027…0x0028` | `FactoryTest_Step` | `00 00` |
| `037D` | XDATA `0x0029…0x002A` | `Dead_TestCounter` | `00 00` |
| `0382` | IRAM `0x66…0x67` | `Heat_CycleCount` | `00 00` |
| `0386` | IRAM `0x68…0x69` | `Heat_OnTime` | `00 00` |
| `038A` | IRAM `0x6A…0x6B` | `Dead_HeatVar` | `00 00` |
| `038E` | bit `0x2F` | `ToggleHelper_Result` | cleared |
| `0390` | IRAM `0x72` | `ToggleHelper_CountA` | `00` |
| `0393` | IRAM `0x73` | `ToggleHelper_CountB` | `00` |
| `0396` | XDATA `0x0034…0x0037` | `WriteOnly_TempPrevAsLong` | `00 00 00 00` |
| `039D` | XDATA `0x0032…0x0033` | `Dead_TempVar` | `00 00` |
| `03A2` | XDATA `0x002D…0x002E` | `Adc_Accum` | `00 00` |
| `03A7` | XDATA `0x002F` | `Adc_SampleCount` | `00` |
| `03AB` | XDATA `0x0030…0x0031` | `Temp_Linearised` | `01 E0  **= 480**` |
| `03B0` | — | *terminator* | `00` |

## 18. Dead variables

`XDATA[0x000B]`, `[0x0029:2A]` and `[0x0032:33]` are zero-initialised by the C51 startup table
and then **never read or written again**. I checked this exhaustively rather than by eye:

* none of them appears as a `MOV DPTR,#imm` anywhere in the ROM;
* tracing DPTR through every one of the 606 `MOVX @DPTR` sites (472 resolve to a literal
  address, some via `INC DPTR` chains) never lands on them;
* the other 112 sites load DPTR from one of the thirteen `Ptr_*` register pairs, and **every
  one of those pairs is loaded with high byte `0x07` without exception** — so they can only
  ever reach the TimeKeeper page `0x0700`–`0x07FF`.

Keil allocates XDATA in declaration order, so the neighbours say which module each belonged to:

| dead variable | sits between | so it belonged to |
|---|---|---|
| `0x000B` | the four EEPROM service parameters `0x05`, `0x06`, `0x08`, `0x0A` | the service-parameter module |
| `0x0029:2A` | `FactoryTest_Step` and `Loopback_HighCount` | the loopback / factory-test module |
| `0x0032:33` | `Temp_Linearised` and `WriteOnly_TempPrevAsLong` | the temperature module |

`0x000B` is the interesting one, and the record order says something sharper than "a fifth
parameter". The first five records of the init table are, in order:

```
024E  XDATA[0x08] = 0    Opt_PumpDoseTime
0252  XDATA[0x05] = 0    Opt_HashTogglesP4_2
0256  XDATA[0x06] = 0    Opt_P4_4_Hysteresis
025A  XDATA[0x0B] = 0    <- this one, FOURTH
025E  XDATA[0x0A] = 0    TempCalTrim
```

C51 emits one record per initialised variable in declaration order within a module, and these
five are contiguous, so they are one module declared in that order. The addresses do *not*
ascend, which is why record order is the better guide to declaration order than the addresses.

`Eep_LoadServiceParams` then reads EEPROM bytes 1–4 into `0x08`, `0x05`, `0x06`, `0x0A` —
declaration positions 1, 2, 3 and **5**. It skips position 4 and lets EEPROM byte 4 feed
`TempCalTrim` instead. The service menu likewise offers only four items and never writes
EEPROM address 5.

So this is not a parameter waiting at EEPROM byte 5; it is a parameter that was **dropped**,
leaving its declaration behind while the EEPROM layout was compacted around it. If another
firmware version turns up, compare how many bytes *its* loader reads. The weaker alternative
is that some unrelated variable of the same module was simply declared between the parameters.

`IRAM[0x30:31]` is dead as well — initialised by the C51 table, never referenced.

One bit flag is dead too: **bit `0x16`** (`IRAM[0x22].6`) is cleared by the init table at
`0x0275`, alongside the four real input flags, and is never referenced again.

### IRAM `0x53`, `0x59`, `0x6A:6B`

Same story, same method. None of the four appears as a direct operand in any instruction, and
the only indirect IRAM accesses in the ROM are the `_RESET` clear loop, the init-table fill,
and the IDATA branch of `Keil_LoadViaGenericPtr` / `Keil_AddToViaGenericPtr` — which is never
taken, because their only caller (`Service_EditByteParam`) always passes memtype 2 (XDATA).
The stack starts at `0x7D` and never reaches down here either.

`0x6A:6B` is the informative one. The heater regulator owns six consecutive 16-bit slots, and
the third is empty:

| | |
|---|---|
| `0x66:67` | `Heat_CycleCount` |
| `0x68` | `Heat_OnTime` (short) |
| **`0x6A:6B`** | **unused** |
| `0x6C:6D` | `Heat_Integral` |
| `0x6E` | `Heat_Error` (short) |
| `0x70` | `Heat_Target` (short) |

A declared-but-unused sixth term in a controller that ended up as PI — a derivative term, or a
second integrator, dropped before release.

`0x53` sits between `Temperature` and `Ptr_RtcDate`, and `0x59` between `UiState` and
`Panel_I2C_AckBit`. Single-byte holes; the neighbourhood says which module declared them but
not what they were for.

### IRAM `0x77`, `0x79`, `0x7A` — a different kind of unused

These three have zero references (checked against Ghidra's reference manager, not by grep),
but they are **not** dead declared variables like the ones above. They are gaps in Keil's
**overlaid local-variable area**, which occupies `0x72`–`0x7C`.

BL51 analyses the call tree and gives functions that can never be live simultaneously the same
addresses. The evidence is in the reference counts:

| | | |
|---|---|---|
| `0x74:75` | 17 refs | `Auto_EvaluateSchedule`, `Clock_PlusMinute`, `NVRAM_ValidateAll`, `Key_ToggleHelper`, `Service_EditByteParam` — **five unrelated functions** |
| `0x76` | 9 refs | `RTC_SetTimeOfDay`, `Service_EditByteParam` |
| `0x78` | 4 refs | `Service_EditByteParam` and its three callers — a parameter passed in memory |
| `0x7B`, `0x7C` | 2 refs each | `Eep_WriteByteAt` |
| **`0x77`, `0x79`, `0x7A`** | **0 refs** | nothing |

The clinching detail is that **none of `0x74`–`0x7C` appears in the C51 initialisation table**.
Overlaid locals are not initialised; only declared globals are. So these three were never
declared in the source at all — the linker simply never had to assign them, because the largest
overlay group in this band did not need that many bytes.

They are labelled `OverlayGap_77`, `OverlayGap_79`, `OverlayGap_7A`.

The stack starts above the band: `_RESET` sets `SP = 0x7C`, so the first `PUSH` writes `0x7D`
and nothing here is ever touched by the stack.

`XDATA[0x0034…37]` (`WriteOnly_TempPrevAsLong`) is a near miss: `Temp_AcquireAndLinearise`
stores a sign-extended 32-bit copy of the previous temperature there on every measurement
(`0x2400`, via `Keil_Store32Xdata`), but nothing ever reads it back. Leftover from development.

## 19. Is the memory map complete?

Yes, with three named exceptions. Measured rather than assumed:

### CODE — 32 KiB

| range | status |
|---|---|
| `0x0000`–`0x2790` | **10 129 / 10 129 bytes accounted for, 100 %** — every byte is either an instruction inside one of the 103 named functions, or defined data |
| `0x2791`–`0x7FFF` | verified byte-for-byte to be `0x00` padding |

The defined data is: the 7-segment font (`0x1745`), the LED 1-of-N decoder (`0x1755`), the
orphaned block (`0x175F`), the C51 initialisation table (`0x024E`–`0x03B0`), and 18 Keil switch
tables, all labelled `TBL_*`.

Getting to 100 % turned up one real defect: Ghidra had an instruction boundary one byte late at
`0x0D90`, hiding the `LJMP 0x0E4E` that actually starts at `0x0D8E`. Fixed.

### IRAM — 256 bytes

| range | status |
|---|---|
| `0x00`–`0x07` | bank 0 registers R0–R7 (no bank switching exists, §16) |
| `0x08`–`0x7C` | globals — 98 named; `0x0F`, `0x10`, `0x1C`–`0x1F` are dead |
| `0x72`–`0x7C` | the Keil **overlaid** local area — `0x77`, `0x79`, `0x7A` are gaps in it (§18) |
| `0x7D`–`0xFF` | stack, from `SP = 0x7C` |

### Bit space — 128 bits in IRAM `0x20`–`0x2F`

`0x00`–`0x33` are the flags: 51 named, plus `Dead_Bit16` and `Dead_Bit2E`. `0x34`–`0x7F`
(IRAM `0x26.4`–`0x2F.7`) are unused.

### SFR

Corrected to the real C515 map in §1; registers that do not exist on this part are named
`rsv_xx`.

### XDATA — the 2 KiB TimeKeeper NVRAM

| range | status |
|---|---|
| `0x0000`–`0x0037` | working variables, 65 named (some dead, §18) |
| `0x0038`–`0x078F` | **1880 bytes the firmware never touches** — nearly 92 % of the NVRAM is unused |
| `0x0790`–`0x07FF` | persisted settings and the RTC registers |

The persisted area now carries real types rather than loose bytes:

| address | type | |
|---|---|---|
| `0x07A0`, `0x07A5`, `0x07AA`, `0x07AF` | `SteamProgramme` | `word on_time; word off_time; byte fragrance` |
| `0x07C0` | `word` | `Nvram_FragranceAmount` |
| `0x07F0` | `word` | `Nvram_Setpoint` |
| `0x07F8`–`0x07FF` | `byte` × 8 | the M48T02 clock registers |

The 16-bit fields are plain `word`s and read correctly because the program is big-endian.
Working variables in `0x0000`–`0x0037` are deliberately left as separate `_Hi` / `_Lo` bytes:
the firmware does all its 16-bit arithmetic byte-wise, so that is what the decompiler shows
either way, and merging them would only make the data view prettier while hiding how the code
actually works.

55 of the 68 XDATA symbols have incoming references. The 13 that do not are the NVRAM
locations reached only through the `Ptr_*` register pairs — Ghidra cannot follow
`MOV DPL,dir` / `MOV DPH,dir` — plus the dead variables in §18.

### The three exceptions

1. **`CODE:0x175F`–`0x178E`, 48 orphaned bytes.** Nothing references them: no `MOV DPTR,#imm`
   points there, and scanning every 16-bit word in the image finds only two values in range,
   both coincidental byte pairs inside instructions (`0x0AEE` is `JNZ` followed by `MOV`,
   `0x1D6B` is `JNB In_ServiceModeSelected,…`). Decoded as display frames they trace a single
   lit segment right around the perimeter of the four digits — a "busy" animation, most likely
   for the heat-up phase, left behind when whatever drove it was removed. **Plausible but
   unprovable**, since there is no code to check it against.
2. **The dead variables** in §18 — allocated, initialised, never used.
3. **Three facts that need a meter**, not more reading: which relay `P4.2` drives, and which
   terminals `P1.0` and `P1.1` land on.

Everything else in the image is identified.

## 20. Function prototypes and local variables

### Prototypes

Keil C51 passes arguments in registers, so every function needed **custom storage** rather than
a calling convention (the 8051 spec only offers `__stdcall`/`__thiscall`, neither of which
describes this). The language does provide composite registers — `R6R7`, `R4R5`, `R4R5R6R7`,
`R2R1`, `ACC`, `AB`, `DPTR` — which makes the signatures clean.

**17 functions genuinely take arguments:**

| function | signature |
|---|---|
| `Keil_Mul16` | `short (short a @R6R7, short b @R4R5) -> R6R7` |
| `Keil_UDiv16` / `Keil_SDiv16` | `(dividend @R6R7, divisor @R4R5) -> R6R7`, remainder left in `R4R5` |
| `Keil_Add8To16AtDptr` | `void (word *dst @DPTR, byte addend_hi @ACC, byte addend_lo @B)` |
| `Keil_Store32Xdata` | `void (dword *dst @DPTR, dword value @R4R5R6R7)` |
| `Keil_LoadViaGenericPtr` | `byte (byte memtype @R3, ushort addr @R2R1) -> ACC` |
| `Keil_AddToViaGenericPtr` | `void (byte delta @ACC, byte memtype @R3, ushort addr @R2R1)` |
| `Keil_SwitchDispatch` / `…16` | `void (byte caseValue @ACC)` / `(keysLow @ACC, keysHigh @B)` |
| `I2C_WriteByte_GetAck` | `void (byte value @R7)` |
| `I2C_Start_SendAddr` | `void (byte slaveAddr @R7, byte readFlag @R5)` |
| `Eep_ReadByte` | `byte () -> R7` |
| `Eep_WriteByte_GetAck` | `void (byte value @R7)` |
| `Eep_Start_SendAddr` | `void (byte slaveAddr @R7, byte readFlag @R5)` |
| `Eep_WriteByteAt` | `void (byte wordAddr @R7, byte value @R5)` |
| `Service_EditByteParam` | `void (byte memtype @R3, ushort addr @R2R1, byte minValue @R5)` |
| `Key_ToggleHelper` | `void (byte arg7 @R7, byte arg5 @R5, byte arg3 @R3)` |

The other **85 are `void f(void)`**. That matters: the decompiler had invented `param_1`,
`param_2` for many of them purely from register state left over in the caller, which read as
though the function took arguments when it does not.

The payoff is immediate — `Keil_Mul16` now decompiles to a one-liner:

```c
short Keil_Mul16(short a,short b) { return a * b; }

void Eep_WriteByteAt(byte wordAddr,byte value)
{
  Eep_SavedR7 = wordAddr;
  Eep_SavedR5 = value;
  Eep_Start_SendAddr(0x50,0);
  Eep_WriteByte_GetAck(Eep_SavedR7);
  Eep_WriteByte_GetAck(Eep_SavedR5);
  Eep_Stop();
}
```

Results that a prototype cannot express — carry-flag returns from `Key_FastRepeatTick`,
`Eep_WriteByte_GetAck` and `Eep_ReadSDA`, the ACK that `I2C_WriteByte_GetAck` leaves in
`Panel_I2C_AckBit`, and the remainder `Keil_UDiv16` leaves in `R4R5` — are recorded as plate
comments instead.

### Locals

33 locals renamed across 21 functions, in the places where the decompiler's variable stands
for a real value: the two key bytes in `Panel_ReadKeys_PCF8574`, `sampleNow` / `sampleBefore`
in the four input debouncers, the digit and product temporaries in the display renderers, the
BCD parts in `RTC_GetMinutesSinceMidnight`, and so on. For example:

```c
void Input_Debounce_P1_0(void)
{
  byte sampleBefore = P1_0_Last;
  P1_0_Prev = P1_0_Last;
  byte sampleNow = P1;
  P1_0_Last = ~sampleNow & 1;
  if (P1_0_Last == sampleBefore) In_P1_0_SafetyChain = P1_0_Last == 1;
}
```

**What was deliberately left alone.** Most remaining `bVar*` / `cVar*` are not source
variables at all — they are the decompiler modelling the carry and borrow of `SUBB` chains,
which is how the 8051 does every 16-bit comparison. Inventing names for those would imply a
structure the original C did not have.

Likewise the `in_R1`, `in_R6R7` and similar inputs on `Prog_EditOnTime`, `Prog_EditOffTime`,
`Prog_EditFragrance`, `Clock_Edit`, `Setpoint_Edit` and `Key_TopLevelMenu` are **correct**:
those are jump-table targets entered mid-flow from `Prog_DriveMatrixAndDispatch` and friends,
so they really do inherit live register state. They are not missing parameters.

### One wart of the Ghidra 8051 model

Direct addresses `0x00`–`0x07` *are* R0–R7 of bank 0 on the hardware, but Ghidra keeps
`INTMEM:07` and the register `R7` as separate storage. Keil exploits the aliasing constantly —
`MOV R3,0x07` reads the value a callee just returned in R7 — so the decompiler shows
`SevenSegFont[BANK0_R7]` where the source said `SevenSegFont[quotient]`. Nothing in the
database can fix that; it is worth recognising when reading any function that calls
`Keil_UDiv16` or `Keil_Mul16`.

## 21. What else the manual gives us

A second pass over *Dampferzeuger COMFORT Plus 4500/6000/9000/18000*, D-01.2003, reading the
sections that are not about plumbing.

### Timeouts — all four confirmed in the code

`KeyHoldCount` (`IRAM[0x5B:0x5C]`) counts scans in which the debounced key state did **not**
change, so with nothing pressed it doubles as an idle timer. It saturates at `0xFFFF`. Every
threshold compared against it corresponds to a figure the manual states:

| constant | passes | time | manual | code |
|---|---|---|---|---|
| `0x0028` | 40 | 1 s | "dauerdrücken für schnellen Vorlauf" | `Key_FastRepeatTick` |
| `0x0050` | 80 | 2 s | tap vs. hold on the Automatik key | `Key_Automatik_ShortPress`, and the `0x8C` service combo at `0x22D2` |
| `0x00C8` | 200 | 5 s | "nach 5 Sekunden wird der zuletzt eingegebene Wert automatisch gespeichert" | `Fragrance_AmountEdit` |
| `0x0258` | 600 | **15 s** | "wird innerhalb von 15 Sekunden keine Taste betätigt, springt die Anzeige wieder in den Normalbetrieb zurück" | `Clock_Edit_IdleTimeout` `0x0B73`, `Setpoint_Edit_IdleTimeout` `0x0C9E` |

The 15 s case also matches the manual's sharper claim that the pending value is *discarded*:
the timeout only forces `UiState = 1`, and nothing but the `#` key ever writes the edit buffer
to NVRAM.

### The 10-minute heater delay is not a timer

Manual §13.5 and manual §14 step 10 both say the heater comes on "nach ca. 10 Minuten". **There is no such
timer in the firmware.** `Heater_Regulate` is gated by `In_P1_0_SafetyChain` (`P1.0`) and
nothing else. So the ten minutes is simply how long the vessel takes to fill — which is good
independent evidence that **`P1.0` is the water-level probe**, upgrading that from a guess
(§5) to a well-supported reading.

### "Externe **Wechsel**-Schalter Licht und Dampf"

The system schematic labels the external switches as *changeover* switches, not simple
contacts. That is exactly the XOR in `Out_P4_3_Light` — panel flag XOR `In_ExtLightSwitchToggle`
— and confirms the wall switch and the panel key behave as a two-way pair (§4, §13a).

### The panel cable is 8 × 0.25 mm²

§4.6 lists the *Bedientableau* as **8 conductors**, matching wires 11–18 on the wiring diagram.
The firmware needs at most seven of them:

| | |
|---|---|
| 2 | supply (+, −) — wires 11 white / 12 brown |
| 4 | the two I²C pairs — `P1.6`+`P1.4` SCL, `P1.7`+`P1.5` SDA |
| 1 | SDA read-back — `P1.3` |

**Corrected:** an earlier version of this table put *Normal / Service* on wire 13 (green). It is
not on the cable at all — it is jumper `S101` on the base board (§22, §24).

That leaves **at least one spare conductor**, and possibly three: seven signals is the count
only if *both* I²C buses run down this cable. If only bus A reaches the panel — which is all the
panel needs, since it is the only device with keys — then five conductors carry traffic and
three are spare. §28 shows the cable is the only thing plugged into the panel side of the
board, which makes the second bus having nowhere else to go the more likely reading.

### Sensor and panel run on 10 V

The wiring diagram marks both the *Temperaturfühler* and the panel LEDs as
*Kleinspannung 10 V*. The NTC divider is fed from 10 V and scaled into the C515's reference
range, which is the context for `DAPR = 0x06` compressing the conversion window onto the upper
⁵⁄₈ of V<sub>AREF</sub> (§6).

### There is no operating-hour counter

Manual §14 recommends descaling "nach ca. 50 Betriebsstunden" with a table of intervals by water
hardness. Nothing in the firmware counts operating hours — no such variable exists in IRAM,
XDATA or the NVRAM map. It is advice to the operator, not a machine function. Worth knowing
before hunting for a service counter to reset.

### Auto mode really does lock out the Hand key

§13.4.2: "Ist die automatische Dampfproduktion aktiviert … ist kein manuelles Ein-/Ausschalten
der Dampfproduktion mittels Hand-Taste möglich." Confirmed: the Hand-key test at `0x067A`
sits inside `Auto_EvaluateSchedule`'s **manual-mode** branch, reached only when
`Nvram_AutoModeFlag != 1`.

### Accessories worth knowing

*Ventilator, NW 100, 22 W / 220 V* (art. 6838) is the extractor behind `K102 Abluft`;
*Zuluft-Gebläse* is art. 683303 behind `K103`. There is also a **Notrufschalter, 24 V**
(art. 681120) in the catalogue — an emergency-call switch, and the most plausible customer for
`K105 Extern`, though the manual never connects the two explicitly. That remains one of the
open bench items in §5.

## 22. The board photo — `cache_26755988.jpg`

A file that had been sitting in the project folder all along. It is a 800×600 photo of the
**Basisplatine Plus, Id-Nr. 136 052** — the exact board this firmware runs on — and it settles
most of what was left open.

### Terminal strip X111

| terminals | silkscreen | goes to | wired in this unit? |
|---|---|---|---|
| 1–2 | **Pumpe** | fragrance dosing pump, 24 V~ → `P4.0` | yes (brown + black) |
| 3–6 | **Anzeige 1** | 4-wire auxiliary display port | **no** |
| 7–10 | **Anzeige 2** | 4-wire auxiliary display port | **no** |
| 11–18 | **Bedienteil** | the 8-wire control panel cable | yes, all 8 |
| 19–20 | **Licht** | external light changeover switch → `P1.2` | **no** — open |
| 21–22 | **Muenz** | coin timer / external steam contact → `P1.1` | **shorting link** (red wire) |
| 23–24 | **Wasser** | water level → `P1.0` | yes |
| 25–26 | **Temperatur** | the NTC | yes |

The right-hand column is from the installed board, `IMG_0950.jpeg` — see §28.

Mains outputs on the opposite edge, each with its own fuse and varistor: `X101 Dampf F101`,
`X102 Abluft F102`, `X103 Zuluft F103`, `X104 Licht F104`, `X105 Extern F105`, plus an
unpopulated **`F106 Reserve`**.

### What this resolves

* **`P1.0` is the water level.** Terminals 23–24 are labelled *Wasser*, and `Heater_Regulate`
  is gated by that flag alone with no start-up timer — which is why the manual's "heater comes
  on after about 10 minutes" is just fill time. Two independent lines of evidence agreeing.
* **`P1.1` is the coin/external steam contact** (*Muenz*) and **`P1.2` the external light
  switch** (*Licht*). Both were "best reading" in §5; both are now labelled on the board.
* **`P3.4` is the Normal/Service selection.** The board carries a jumper **`S101`** silkscreened
  `Normal` / `Service` right beside the terminal strip. The firmware has exactly one
  service-mode input and the board exactly one such jumper.
* **The NVRAM is an ST `M48T02-120PC1` TIMEKEEPER SRAM** with integral lithium battery —
  previously inferred from the register protocol, now read off the chip.

### Why the firmware drives two SCL and two SDA pins

Because there are **three** display/panel connectors, not one: `Bedienteil` (8 terminals) plus
`Anzeige 1` and `Anzeige 2` at 4 terminals each — exactly enough for +, −, SCL, SDA. The
firmware runs two independent I²C buses with identical traffic and one shared input on `P1.3`,
so **Anzeige 1 and 2 are display repeaters** mirroring whatever the main panel shows.

**This is the best place to attach the external interface** (§13b). It is a purpose-built,
4-terminal port carrying the full display and LED traffic, so a listener needs no splicing into
the panel cable and no second master on the bus. §28 confirms both `Anzeige` ports are
physically empty in this machine — the spare capacity is not merely designed in, it is sitting
there unused.

### The EPROM label convention

The EPROM in the photo is labelled `DG-Basis V1.02 / 11.12.97 / #88F4` — an older firmware
than ours. That is the same `<name> <version> / <date> / #<checksum>` convention as the
filename `DG-Plus V3.00- NTC #7F61 12.03.01`, which confirms the meaning of `#7F61` (see §23).

### Still open

`P4.2` and `P4.4`. With the board read, the likeliest assignment is now `P4.4 = K103 Zuluft`
(it is held on for as long as the regulator runs, which is what a supply-air blower should do)
and `P4.2 = K105 Extern` (a service-enabled output toggled by the `#` key is exactly what an
auxiliary terminal is for). Neither is proven, and the water solenoid may not be MCU-driven at
all — the wiring diagram puts it behind the `WCS 1.0 Niveau` unit.

## 23. The `#7F61` in the filename is a checksum

It is the **16-bit sum of every byte in the image**:

```
sum(all 32768 bytes) & 0xFFFF = 0x7F61
```

(The same value results from summing only `0x0000`–`0x2790`, since the rest is `0x00`.) Neither
a CRC-16/CCITT nor a CRC-16/IBM over any range produces it. The board photo shows the same
convention on the physical EPROM label, `#88F4` for `DG-Basis V1.02`.

**The firmware never verifies it.** Every `MOVC` in the image is accounted for — font lookups,
`LedBitTable`, the init-table interpreter, the CODE branch of `Keil_LoadViaGenericPtr`, and the
two switch dispatchers — and none of them walks the ROM. Because CODE coverage is 100 % (§19),
that is a sound negative rather than a failure to find one.

**So a patched ROM would need no checksum fixup.** The sum is a production and labelling
convention only; nothing in the machine would reject an image whose bytes no longer add up to
`0x7F61`. That is a fact about the firmware, not a recommendation.

**No ROM patch is planned, and the setpoint clamp in particular is off the table.** The
55.0 °C upper limit at `CODE:0x0D16`/`0x0D2C` stays as it is — see §7. Every function this
project set out to add is reachable from outside the microcontroller: the *Muenz* terminals for
steam, the *Licht* terminals for light, the `Anzeige` port for read-back, and the panel key
contacts for the fan and the setpoint (§13, §28). The ROM is documentation here, not a
deliverable.

If some *other* change ever does become necessary, recompute the sum and rename the file to
match, purely so the label stays honest — and re-read §4 first, because any new code path that
writes `P4` outside `Outputs_UpdateP4` will trip the redundant-flag check and reset the CPU.

## 24. The 8-wire panel cable

From the *Anschluss Bedienteil* box of the wiring diagram (page 13), which `pdftotext` mangles
but renders cleanly as an image. The eight conductors are drawn as **two groups**:

| terminal | colour | |
|---|---|---|
| 11 | weiss | **+** } supply for the Bedientableau |
| 12 | braun | **−** } |
| 13 | grün | |
| 14 | gelb | |
| 15 | grau | six signal conductors |
| 16 | rosa | |
| 17 | blau | |
| 18 | rot | |

Only the supply pair is annotated. The six signal wires are listed by colour with no function
given, and **the firmware cannot tell us which is which** — it only tells us what must be
present. See §25: the link is optocoupled, so SDA out and SDA in are separate conductors.

### What the firmware requires on this cable

`SCL`, `SDA`, and the SDA read-back path. The C515 drives two SCL pins (`P1.6`, `P1.4`) and two
SDA pins (`P1.7`, `P1.5`) with **identical** data, and reads SDA back on `P1.3`.

The reason for the doubling is now clear from the slave addressing. The SAA1064's I²C address is
strap-selected from only four values and the firmware only ever writes `0x38`; two displays on
one bus would both be `0x38` and could not be addressed separately. Running a **second, parallel
bus** with the same traffic gets you extra displays showing the same content for free — which is
exactly what the `Anzeige 1` and `Anzeige 2` ports are, at 4 terminals each (+, −, SCL, SDA).

So the most likely split is:

* **bus A** → `Bedienteil`: display, LEDs **and keys**, with SDA read back on `P1.3`
* **bus B** → `Anzeige 1` / `Anzeige 2`: display only, write-only, no read-back needed

That accounts for 3–5 of the six signal wires depending on whether both buses also run to the
main panel. **The remaining conductors are not determined by the code.** A continuity check from
terminals 13–18 to the C515 pins settles it in a few minutes; guessing from the colour order
would be invention.

### Two things the rendered diagram settles

* The **Normal/Service switch is drawn on the base-board side**, beside terminals 21–26 — not as
  a conductor in the panel cable. That matches jumper `S101` in the board photo and corrects the
  guess in §21 that it was wire 13 (green).
* The heater chain is `X101 Dampf → STB 135 °C → Heizschütz`, and the **fresh-water Magnetventil
  is driven from the WCS 1.0 level unit** (Artikel-Nr. 122425), *not* from the microcontroller.
  So no `P4` bit is the water valve — which makes **`P4.4 = K103 Zuluft`** the better reading, as
  it is held on for exactly as long as the regulator runs.

## 25. The installed board — `IMG_0950.jpeg`, `IMG_2344.jpeg`

Two close-ups of the board **in the actual machine**, and the EPROM label reads
`DG-Plus / V3.00 - NTC / #7F61 12.03.01` — this is the unit the binary came from, not just a
board of the same type.

### Parts identified

| ref | part | |
|---|---|---|
| U100 | **Infineon `SAB-C515-LN`**, date code 0328 | the CPU, ROM-less variant — hence the external EPROM |
| U102 | ST EPROM, `DG-Plus V3.00 - NTC #7F61 12.03.01` | our binary |
| — | ST **`M48T02-120PC1`** TimeKeeper | the NVRAM (§22) |
| U101 | `74HCT573` | address latch for the external bus — the P0 demux |
| U105, U108 | **2 × `74HCT540D`** | octal **inverting** buffers |
| U109 | **`ULN2003A`** | 7-channel Darlington sink array |
| V100, V103–V106 | **5 × `SFH6106-2`** | optocouplers, panel side |
| V101, V102, V120 | 3 × another optocoupler type | input side |

### Every hardware inference from the firmware now has silicon behind it

**Why `P4` is active low.** The chain is `P4.x → 74HCT540 (inverting) → ULN2003A → relay coil`.
A ULN2003 channel conducts on a HIGH input and the 540 inverts, so `P4.x = 0` energises the
relay — exactly the polarity `Outputs_UpdateP4` implements. Seven ULN channels for the seven
driven `P4` bits; **`P4.1`, the one this firmware never sets, is the spare channel**.

**Why the I²C software writes the complement.** The same 74HCT540 inverting buffers drive
`P1.4`–`P1.7`. The inverting drivers I deduced from `MOV C, ~bit` are real parts.

**Why there are two buses, and why one is write-only.** There are exactly **five** SFH6106
optocouplers on the panel side, which splits as:

| bus | channels | |
|---|---|---|
| A | SCL out, SDA out, **SDA in** = 3 | → `Bedienteil`, the one with the keys |
| B | SCL out, SDA out = 2 | → `Anzeige 1` / `Anzeige 2` |

Bus B has **no return channel**. That independently confirms the read-back analysis: the
`Anzeige` ports are display repeaters and physically cannot report keys.

**Why there are exactly three isolated inputs.** Three optocouplers of a different type, for
the three terminal pairs *Licht*, *Muenz*, *Wasser* — i.e. `P1.2`, `P1.1`, `P1.0`. The count
matches the firmware's three debounced inputs exactly.

### A correction to §24

Because an optocoupler is unidirectional, **SDA out and SDA in must be separate conductors** on
the panel cable. What runs down those eight wires is not bidirectional I²C — it is a
three-signal unidirectional variant per bus. Any interface built onto this cable has to respect
that: you cannot simply pull a shared SDA low.

For an add-on, the `Anzeige` ports remain the right attachment point (§13b, §22) — but note
they are **write-only**, so they are a listening tap only. Injecting key presses still has to
happen on the `Bedienteil` side or at the panel's own key contacts.

## 26. The control panel

*Bedientableau*, Artikel-Nr. 136054, from the figure in manual §13.1 combined with the
firmware. It is a dumb I²C peripheral — no microcontroller of its own, just a display driver,
four I/O expanders and the optocouplers for the isolated link.

### Physical layout

```
   ≋ steam                          1     2     3     4
   (Automatik) (Hand)          I    O     O     O     O
                               0    O     O     O     O
                               🌹   O     O     O     O
                 [ 8 8 : 8 8 ]
   (Temperatur) (Uhrzeit)  (↑)  (↓)
   (Licht) (Duft)
   (Abluft) (◇ Raute)                        HOESCH Design
```

Each key has its LED at the **upper left** of the key. The two arrow keys are the **only ones
without an LED** — which is precisely why the firmware has eight function-LED flags and not ten.

The matrix row labels printed on the panel are **`I`** (steam ON time), **`0`** (steam OFF time)
and a **rose** (fragrance), matching §13.4.4–13.4.6.

### Complete device map

| slave | direction | contents |
|---|---|---|
| `0x38` SAA1064 | out | 4 digits, `88:88`; colon = the DPs of digits 1 and 2; degree sign is a literal segment pattern in digit 4 |
| `0x20` PCF8574 | **in** | 8 keys |
| `0x21` PCF8574 | out + **in** | 6 LEDs (matrix row 🌹 on bits 4–7, Hand bit 3, Automatik bit 2) **and 2 keys on bits 1:0** |
| `0x22` PCF8574 | out | 8 LEDs — matrix row `I` on bits 0–3, row `0` on bits 4–7 |
| `0x23` PCF8574 | out | 6 LEDs — Temperatur, Uhrzeit, Licht, Duft, Abluft, Raute on bits 0,1,2,3,5,6; **bits 4 and 7 unused** |

20 LEDs (12 matrix + 8 function) and 10 keys — exactly what the figure shows. Two spare LED
outputs remain on `0x23`.

### The key bits are in physical reading order

| bit | key | | bit | key |
|---|---|---|---|---|
| `0x20`.0 | Temperatur | | `0x20`.4 | Licht |
| `0x20`.1 | Uhrzeit | | `0x20`.5 | Duft |
| `0x20`.2 | **↑** | | `0x20`.6 | Abluft |
| `0x20`.3 | **↓** | | `0x20`.7 | Raute |
| `0x21`.0 | Automatik | | `0x21`.1 | Hand |

Left to right, top to bottom, exactly as the keys are printed. Every one of those was derived
independently from the code before the figure was consulted, so the agreement is a real check
rather than a fitted result.

It also explains the PCB partition: slave `0x21` owns the whole top group — the Hand and
Automatik keys *and* their LEDs *and* the fragrance matrix row — while `0x20` takes the eight
keys of the lower three rows.

### On the arrow keys

The panel prints **↑** and **↓**. The manual's *"linke Pfeil-Taste"* / *"rechte Pfeil-Taste"*
refers to their left/right **positions**, not to their symbols: the left key is ↑ = increase,
the right key is ↓ = decrease. Both the setpoint editor (+5 / −5) and the clock editor
(hours / minutes) confirm it.

### Confirmed against the running panel

`IMG_3160.JPG` shows the panel in service, displaying **`30.0°`** — two digits, decimal point
on the second, one decimal, degree sign in the fourth position. Exactly what
`Disp_RenderTemperature` builds, including the literal `0x63` segment pattern for the degree
sign. In that photo the Licht and Abluft LEDs are lit and the rest are dark, and the two arrow
keys visibly have no LED of their own.

### What a replacement panel needs

A SAA1064 at `0x38`, PCF8574s at `0x20`, `0x21`, `0x22`, `0x23`, all **active low**, behind
three optocoupled signals (SCL, SDA out, SDA in — §25). The firmware polls keys and rewrites
the display and all three LED bytes every 25 ms pass, so a replacement has to answer reads on
`0x20`/`0x21` promptly but never needs to initiate anything.

## 27. The Leistungsmodul (Artikel-Nr. 136053)

**Corrected.** I first read this module from a blurred background shot and an ambiguous
schematic and concluded it was a passive snubber network. A sharp photo (`IMG_0945.jpeg`) shows
that is wrong: it is an **active switching stage**.

### What is actually on the board

Silkscreen *Leistungsmodul Id-Nr. 136 053 HOESCH*, label `104 006 08/02`. Three identical
per-phase sections, each containing:

| ref | part | |
|---|---|---|
| `V211`, `V221`, `V231` | **Sharp `S21ME4`** | photo-triac / solid-state relay, zero-cross |
| `V202`, `V203`, … | **`S10K625`** | 10 mm varistor, 625 V AC |
| `C252`, `C253`, … | MKP `X2`, 440 V AC | with `R211`/`R221`/`R231` — an RC snubber |
| `C254`, `C255`, `C256` | `10n Y2` | interference suppression |
| `R212`, `R222`, `R232` | | |

### `US` resolved

The board silkscreens the terminals **`L1_EIN` / `L1_AUS`**, `L2_EIN` / `L2_AUS`,
`L3_EIN` / `L3_AUS` — German *ein* in, *aus* out. What the wiring diagram renders as `L1US` is
simply `L1_AUS` with the underscore lost. Three phases in, three switched phases out.

### What it switches — unresolved

The `S21ME4` is a small photo-triac, rated far below the 6.5 – 26 A per phase that a
4.5 – 18 kW heater draws, and there are **no power semiconductors and no heatsinks** on the
board. So the SSRs cannot be carrying the steady heater current on their own. Two readings fit
the parts present, and I cannot choose between them from photographs:

* a **hybrid switch** — the SSRs bridge the `Heizschütz` contacts only across the make/break
  transient so the contactor never arcs, with the snubber and varistor absorbing what is left;
* the SSRs switch something much smaller, such as contactor coils, and the `EIN`/`AUS`
  labelling refers to the coil feed per phase group.

The first fits the parts better — a zero-cross SSR plus snubber plus varistor across a contact
is the classic arc-suppression arrangement, and it explains why a device of that rating is
adequate. Settling it needs a meter on the board, not another photograph.

### It is still nothing to do with the firmware

No control line runs from the base board to the module. The complete chain is:

```
P4.7 → 74HCT540 → ULN2003A → K101 "Dampf" → X101
     → STB 135 °C limiter → Heizschütz
     → L1/L2/L3 through the Leistungsmodul → L1_AUS/L2_AUS/L3_AUS → Heizstäbe
```

So the entire influence of this firmware over 4.5 – 18 kW of heating is **one bit, `P4.7`**,
time-proportional over a 10 s period, in series with a mechanical limiter it can neither
observe nor override. No phase control, no soft start, no current feedback. Worth remembering
before contemplating any change to `Heater_Regulate`.

The same module serves all four models — 4500/6000/9000 with base board 136052, the 18000 with
134233 — so whatever it does, it does identically at every power rating.

## 28. What is actually plugged in — X111 as installed

`IMG_0950.jpeg` shows the whole terminal strip of the installed machine at an angle where every
screw is readable. Most of it is empty.

| terminals | silkscreen | wires present |
|---|---|---|
| 1–2 | **Pumpe** | 2 — brown + black |
| 3–6 | Anzeige 1 | **none** |
| 7–10 | Anzeige 2 | **none** |
| 11–18 | **Bedienteil** | **8** — weiss, braun, grün, gelb, grau, rosa, blau, rot |
| 19–20 | Licht | **none** — left open |
| 21–22 | Muenz | a red **shorting link**, 21 to 22 |
| 23–24 | **Wasser** | wired |
| 25–26 | **Temperatur** | wired (blue, brown) |

Calibration note: terminal indices here are counted from the moulded seams between the
terminal-block segments (2\|3, 10\|11, 18\|19) and from the strip's right-hand end cap, not
from the silkscreen digits, which sit at a different parallax to the screws. The conductors all
lean left as they descend, so a wire's screw is at or slightly right of where it is seen lower
down.

Terminals 3–10 are unambiguously empty: eight consecutive bare screws, with the Pumpe pair
wired immediately to their left and the Bedienteil cable immediately to their right, in the same
high-magnification crop.

The red conductor looping below terminals 18–22 is **a shorting link across 21 and 22** — both
of its ends land on the *Muenz* pair. That is why it forms a U with slack: it is a jumper, not a
cable going anywhere. (I first misread it as possible slack on wire 18, *rot*.)

### The `Muenz` link is what makes this machine produce steam at all

`P1.1` is not a toggle. `Input_Debounce_P1_1` @`CODE:186c` computes `P1_1_Prev = ~P1 & 2` and
promotes it to `P1_1_DebounceState = P1_1_Prev | 1` only once two consecutive samples agree.
With the contact **open** the debounce state never leaves `0`, and `Auto_EvaluateSchedule`
(`0x0590`) opens, at `CODE:0633`, with

```c
if (P1_1_DebounceState == 0) SteamDemand = 0;
```

so an open *Muenz* input forces steam demand to zero on **every** pass, in auto mode and in
manual mode alike. It is a hard enable, not a request: with 21–22 open this machine makes no
steam whatsoever, no matter what the panel says.

The red link is therefore the standard way of commissioning the unit without a coin timer —
permanently assert the enable. Worth knowing before anyone "tidies up" a stray-looking wire.

**And it is the ideal attachment point for external steam control.** Pull the link, put a relay
or optocoupler contact across 21–22 in its place, and you have real on/off: closed = the machine
behaves exactly as it does today, open = steam inhibited at the manufacturer's own designed-in
interlock, upstream of the scheduler and with the entire `Outputs_UpdateP4` safety scheme (§4)
untouched. No toggle-phase problem, because unlike `P1.2` this input is a level.

### `Licht` open means the panel key has sole control

With 19–20 open, `In_ExtLightSwitchToggle` stays `0` and `Out_P4_3_Light` @`CODE:1be8` reduces
to `Req_P4_3_Light_On = Want_Light_Panel`. The XOR branch has never been exercised in this
machine. A dry contact added across 19–20 activates it — and there it really is a changeover,
so the add-on wants the LED read-back (§13b) to know which phase it is in.

### This confirms the panel does everything

The reading is right and the photo settles it: with `Anzeige 1` and `Anzeige 2` empty,
the *Bedienteil* cable is the **only** thing on the panel side of the board. Those eight
conductors therefore carry, by elimination:

* the panel supply (10 V, §21) — wires 11 weiss / 12 braun, the only pair the wiring diagram
  annotates
* the I²C traffic that drives the SAA1064 display and the LED expanders
* the key read-back — `P1.3`, the one isolated return channel (§25)

There is nothing else left for the panel to be fed from, and nothing else for those wires to do.

It also validates the colour order §24 took from the wiring diagram: the wires enter 11→18 in
exactly the sequence weiss, braun, grün, gelb, grau, rosa, blau, rot.

### What it does *not* settle

Whether **both** I²C buses run down the cable or only bus A. Five isolated channels exist
(§25); if all five go to the panel the cable is 2 + 5 + 1 spare, if only bus A goes there it is
2 + 3 + 3 spare. With the `Anzeige` ports unwired the second bus has no consumer either way, so
the firmware's duplicate traffic is simply going nowhere in this installation. A continuity
check from terminals 13–18 to `P1.3`–`P1.7` decides it in a few minutes; the code cannot.

### Why this matters for the external interface

It turns §13 from "find somewhere to tap in" into "use the empty screws":

| want | where | cost |
|---|---|---|
| read display + LEDs | X111 **3–6** or **7–10** (`Anzeige`), listen only | free screws, no modification |
| **steam on/off** | X111 **21–22** (*Muenz* → `P1.1`) | **replace the red link** with your contact — a true level enable |
| light on/off | X111 **19–20** (*Licht* → `P1.2`), dry contact | free screws — but it is a toggle, needs LED feedback |
| fan on/off, setpoint | parallel contacts on the panel keys (§13b) | requires opening the panel |

Three of the four functions need nothing cut and nothing soldered — two free terminal pairs and
one link swapped for a relay contact. Only the fan and the setpoint still require getting inside
the *Bedientableau*. The display tap is what closes the loop for the light toggle, since it
reports the resulting state back.

One caution: `Anzeige` is a 10 V port, not 3.3 V logic, and it is the isolated side of the
optocouplers. Level-shift it and do not assume its ground is the ESP32's.

### Also worth noting

* **The fragrance pump is fitted** — terminals 1–2 carry a brown and a black conductor. So
  `P4.0`, the *Duft* key and the per-programme fragrance flag (§9) are all live in this machine.
  An earlier revision of this section claimed the opposite; the two wires were misread as
  shadow at low magnification.
* An earlier revision of this section also claimed *Licht* and *Muenz* were unwired. *Licht* is;
  *Muenz* is not — it carries the shorting link above.
* The second I²C bus has **no consumer at all** in this installation, since both `Anzeige` ports
  are empty. The firmware clocks out the duplicate traffic regardless — it is not conditional on
  anything — so the signals are present at the buffer outputs whether or not a display is
  listening.

## 29. The Keil switch-dispatch tables

`Keil_SwitchDispatch` (`0x273E`) and `Keil_SwitchDispatch16` (`0x2764`) are the C51 runtime's
`switch()` helpers. Both are called with `LCALL`, then immediately **pop their own return
address** into `DPTR` — so the jump table is the bytes that follow the call, inline in the code
stream, and control never returns to the call site.

### Entry format

| | `Keil_SwitchDispatch` | `Keil_SwitchDispatch16` |
|---|---|---|
| entry | 3 bytes: `target_hi, target_lo, case8` | 4 bytes: `target_hi, target_lo, case_hi, case_lo` |
| compared against | `A` | `case_hi` vs `B`, `case_lo` vs `A` |
| terminator | `0x0000` target, then the 2-byte default | same |

Targets are big-endian, like every other 16-bit value the Keil build emits. The scan walks
entries until it reads a zero target word, then advances two bytes and jumps to the default.

### The selector is the key state

Every 16-bit call site loads `MOV A, Keys_S20` / `MOV B, Keys_S21`, so the case value is
`Keys` — the two panel key bytes of §11 as one 16-bit value, slave `0x21` high and slave `0x20`
low. That makes the tables directly readable: `0x0004` is ↑, `0x0008` is ↓, `0x0080` is `#`,
`0x0100` is Automatik.

**Bit 15 is an edge flag.** `Panel_ReadKeys_PCF8574` clears it at the top of every scan and sets
it only on the scan where the debounced key state *changed*, so `0x8004` means "↑ has just been
pressed" and `0x0004` means "↑ is still held" — which is why `Setpoint_Edit` has a handler for
each. An earlier revision of this section guessed the bit was the auto-repeat phase; reading
`Panel_ReadKeys_PCF8574` settles it, and the auto-repeat is a separate mechanism driven by
`KeyHoldCount` in `Key_FastRepeatTick`.

**Case `0x0000` means no key is pressed**, and it is the strongest confirmation the tables are
read correctly: in `Clock_Edit` it routes to `0x0B73` and in `Setpoint_Edit` to `0x0C9E`, which
§21 had already identified as the two 15-second idle timeouts from the manual, by a completely
separate route.

### State in the database

11 tables, 54 cases: one 8-bit table in `Service_MenuStateMachine` (12 cases) and ten 16-bit
tables. Target slots and defaults are `pointer`, selectors are `byte` or `word`, and every
entry carries a reference to its target. Verified by `DgSwitchAudit` (structure, targets,
references) and `DgSwitchAudit2` (types and sizes): all targets and defaults are instruction
starts, no table over- or under-runs, and each table's last byte abuts the next instruction.

Terminator words are typed `pointer` even though they are zero; Ghidra suppresses the null
reference, so this creates no spurious xref to the reset vector.

**One trap worth recording.** Re-creating the table data makes auto-analysis create *functions*
at the case bodies it can reach — eight of them here, four adopting existing label names and
four as `FUN_CODE_*`. They are not wrong exactly (a case body inherits the original caller's
return address, so it does behave like a tail call, and ten such bodies are already functions
by deliberate choice), but it is an unrequested model change that moves the function count.
`DgRevertAutoFuncs.java` puts them back to labels.

## 30. `UiState` and `ScreenNum` as enums

IRAM `0x58` is the screen selector, and it is now a 1-byte Ghidra enum, `/Dampfsauna/UiState`,
applied to the variable and equated onto all 20 immediates that touch it.

| value | name | screen |
|---|---|---|
| `0x01` | `UiState_Normal` | normal display; the whole handler chain runs |
| `0x02` | `UiState_ClockEdit` | `Clock_Edit` — the Uhrzeit key |
| `0x03` | `UiState_SetpointEdit` | `Setpoint_Edit` — the Temperatur key |
| `0x04` | `UiState_ProgrammeEdit` | `Prog_DriveMatrixAndDispatch` — the Automatik key |
| `0x05` | `UiState_FragranceAmount` | `Fragrance_AmountEdit` |
| `0x06` | `UiState_DuftScreen` | `Key_Duft` |
| `0x07` | `UiState_LoadingDefaults` | `NVRAM_LoadFactoryDefaults` — error F:06, or the `0x8C` combo |
| `0xFF` | `UiState_ErrorDisplay` | `Error_DisplayAndAck` — error F:03 |

### The set is closed — 0 never occurs

Eighteen sites write a literal, covering every value above. The nineteenth, at `CODE:11ea`,
is computed: `MOV DPTR,#0x7 ; MOVX A,@DPTR ; MOV 0x58,A`, i.e. `UiState = Nvram_ValidFlag`.
That looked like it could introduce a value outside the table, but `Nvram_ValidFlag` is only
ever assigned `1` or `0xFF` — six sites, all literal. So the computed write yields
`UiState_Normal` or `UiState_ErrorDisplay` and nothing else, and **`UiState` never takes the
value 0**, which matters because `Ui_Dispatch` has no case for 0 and would silently do nothing.

### `Nvram_ValidFlag` is a `UiState`, not a flag

That also reveals what `Nvram_ValidFlag` really is, and the evidence is stronger than the
values merely matching. There are exactly **four** accesses to `XDATA[0x0007]` in the ROM:

| | | |
|---|---|---|
| `CODE:0124` | write | `0xFF` |
| `CODE:0134` | write | `1` |
| `CODE:0435` | write | `0xFF` |
| `CODE:11E6` | **read** | next instruction is `MOV 0x58,A` |

Its only two values are `UiState_Normal` and `UiState_ErrorDisplay`, and its only read feeds
`UiState` directly. **Nothing ever tests it**, so despite the name it is not a validity flag:
it is the state to **resume into** when the 120-tick `NVRAM_LoadFactoryDefaults` sequence
finishes — show the error, or return to the normal screen — after which it is set back to
`UiState_Normal`. The two are kept in step at every write site (`UiState = UiState_LoadingDefaults`
alongside `Nvram_ValidFlag = UiState_ErrorDisplay`).

It is therefore **typed as the `UiState` enum** in the database and in both headers, and the
four writes are equated, so the sequence now decompiles as:

```c
Nvram_ValidFlag = UiState_ErrorDisplay;
UiState         = UiState_LoadingDefaults;
...
UiState         = Nvram_ValidFlag;          /* resume */
Nvram_ValidFlag = UiState_Normal;
```

Nor is it really persistent, despite living in the battery-backed NVRAM: §17 shows the C51
init table writes `1` into it on every reset. It is there because the M48T02 **is** this
machine's entire XDATA space — every variable lands in it whether or not it needs to survive
a power cut — and its address sits inside the service-parameter declaration block of §18.

The name has been left alone rather than corrected to something like `Pending_UiState`,
so that it still matches the Ghidra database and the earlier sections.

### How the dispatch is implemented

`Ui_Dispatch` @`CODE:11f0` does **not** use the Keil switch helpers of §29. It tests `0xFF` with
`INC A ; JZ`, then `ADD A,#0xFE` to rebase 1..7 onto 0..6, range-checks with `CJNE`/`JNC`, and
computes `A*3` into a table of seven `LJMP`s at `CODE:1213`. That is the C51 code generator's
dense-switch form, chosen because the labels are contiguous.

### Exports

`DgExportC` now emits every enum in the database ahead of the symbol map. The enumerators are
emitted as constants while the variables stay `unsigned char` or `unsigned int`, because the
width of a C enum is implementation-defined and these are exactly one or two bytes at a fixed
address.

That reaches the reconstruction through [`src/dgplus.h`](src/dgplus.h), which carries the same
enum and is exercised by the real build in `src/` — 93 functions compiled against it, rather
than the twenty-line self-test that used to stand in for one. A separate hand-maintained SDCC
header was removed once `src/dgplus.h` learned to emit both dialects: keeping a third copy of
the symbol map in sync by hand was a liability, and it had already fallen behind.

### `ScreenNum` — the display selector

IRAM `0x5D` is the second enum, `/Dampfsauna/ScreenNum`, 1 byte, equated onto all 19 literal
writes. `Panel_Update` @`CODE:1658` range-checks it and jumps through a 12-entry `LJMP` table
at `CODE:166b`, whose targets are now named `Screen00_Dashes` … `Screen11_ValueBlink`.

| value | name | renders |
|---|---|---|
| `0x00` | `ScreenNum_Dashes` | `-- --` |
| `0x01` | `ScreenNum_Clock` | HH:MM, steady colon |
| `0x02` | `ScreenNum_ClockBlink` | HH:MM, colon blinks at ~1 Hz |
| `0x03` | `ScreenNum_Temperature` | `NN.N` + degree sign |
| `0x04` | `ScreenNum_TemperatureBlink` | same, blinking — setpoint edit |
| `0x05` | `ScreenNum_Fault` | the `F:xx` display |
| `0x06` | `ScreenNum_Nibbles` | **never assigned** — see below |
| `0x07` | `ScreenNum_NibblesU` | `U` + value, colon |
| `0x08` | `ScreenNum_Value` | 4 digits, colon on digits 0 and 1 |
| `0x09` | `ScreenNum_ProgFragranceOn` | `P` … `I` |
| `0x0A` | `ScreenNum_ProgFragranceOff` | `P` … `0` |
| `0x0B` | `ScreenNum_ValueBlink` | 4 digits, blank-leading, blinking |
| `0x0C` | `ScreenNum_COUNT` | not a screen — the exclusive bound |

`ScreenNum_Nibbles` is dead, and this is now settled rather than asserted. Every instruction
in the ROM that writes IRAM `0x5D` was enumerated: seventeen immediates, carrying 1, 2, 3, 4,
5, 7, 8, 9, 0x0A and 0x0B, and three computed writes at `CODE:1E06`, `CODE:111D` and
`CODE:22F2` — each of which is preceded by `CLR A`, so all three store `ScreenNum_Dashes`.
**No instruction anywhere stores 6.** Independently, `sim/states.py` samples `ScreenNum` at the
entry to `Panel_Update` across every scenario in the harness and sees eleven of the twelve
values, 0x06 being the one that never appears.

Its case in `Panel_Update` is therefore unreachable code, not merely untested code: a renderer
the author wired into the dispatcher and then never selected.

`src/panel.c` **omits that case**, with a comment at the site saying so. The reconstruction is
meant to read as source, and a branch nothing can select does not. The cost is that `src/` no
longer accounts for every case in the original's dispatch table — `decompiled/dgplus.c` still
does, and the ROM is unchanged, so the switch-table audit (§29) and the block-coverage
measurement, which both run against the original, are unaffected. All four comparisons still
agree after the removal, which is what one would expect of a branch that never executes.


Names describe what each screen **renders**, which is what the code proves, rather than what
it is for, which would be inference.

**Screen 6 is dead.** It has a jump-table slot and a body (`Disp_RenderNibbles`), but no write
anywhere selects it — 19 literal writes cover every other value, and the three computed writes
at `CODE:111d`, `CODE:1E06` and `CODE:22F2` are each `CLR A ; MOV 0x5D,A`, so they only ever
produce `ScreenNum_Dashes`. It belongs with the dead variables of §18.

**`ScreenNum_COUNT` exists for the decompiler.** Without a member for 12, Ghidra fell back to
flag-style rendering and printed the bound as `ScreenNum_Value|ScreenNum_TemperatureBlink`
(8 | 4). With it, `Panel_Update` reads `if (ScreenNum < ScreenNum_COUNT)`. Worth remembering
for any future enum over a range that is also range-checked.

**One scanning trap.** Searching the listing for `0x5d` also matches `MOV 0x14,#0x5d`,
`SUBB A,#0x5d`, `XRL A,#0x5d` and `CJNE A,#0x5d` in `Key_Abluft_AndFanRunOn` — there the `0x5D`
is the *constant 93*, not the address. The equate pass therefore checks each site really is a
`MOV 0x5d,#imm` before touching it.

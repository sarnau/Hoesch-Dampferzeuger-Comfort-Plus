# Hoesch Dampferzeuger COMFORT Plus

Reverse engineering of the control firmware for the Hoesch *Dampferzeuger COMFORT Plus*
steam generator (models 4500 / 6000 / 9000 / 18000).

**[FIRMWARE-ANALYSIS.md](FIRMWARE-ANALYSIS.md)** is the write-up — 26 sections covering the
hardware, the control logic, the panel protocol and the memory map.

## The device

| | |
|---|---|
| Base board | *Basisplatine Plus*, Hoesch Id-Nr. 136 052 |
| CPU | Infineon `SAB-C515-LN` (Siemens 8051 derivative, ROM-less) |
| Firmware | `DG-Plus V3.00 - NTC`, dated 12.03.01, 32 KiB EPROM, checksum `#7F61` |
| NVRAM | ST `M48T02-120PC1` TimeKeeper — 2 KiB battery-backed SRAM + RTC |
| Config EEPROM | 24Cxx at I²C `0x50`, on a second bit-banged bus |
| Control panel | Artikel-Nr. 136 054 — SAA1064 display driver + 4 × PCF8574, optocoupled I²C |

## Contents

| | |
|---|---|
| `FIRMWARE-ANALYSIS.md` | the analysis |
| `DG-Plus V3.00- NTC #7F61 12.03.01.bin` | the firmware image |
| `ghidra_scripts/` | the scripts that reproduce the entire Ghidra annotation pass |
| `src/` | the firmware reconstructed as readable C, and a Makefile that builds it |
| `sim/` | runs both images in uCsim and compares them — RAM byte for byte, the I²C buses and relay port pin for pin, and both against modelled I²C slaves, NTC and RTC |
| `decompiled/dgplus.c` | Ghidra decompilation of all 103 functions, with the analysis comments |
| `decompiled/dgplus.h` | every named symbol as a Keil C51 declaration — the memory map in one file |
| `Dampfsauna.gpr`, `Dampfsauna.rep/` | the Ghidra project |
| `IMG_*.jpeg`, `cache_*.jpg` | board photos |
| `*.pdf` | Hoesch operating manual and Siemens C515 documentation |

## Reproducing the Ghidra database

Import the `.bin` as **8051**, base `0x0000`, then run these 44 scripts from
`ghidra_scripts/` **in order**. Later ones build on earlier ones, and several strip and
replace text that an earlier script wrote, so the order is not optional.

**1 — correct the CPU model, then name every function**

```
FixC515  DgAnnotate  DgDisplay  DgKeys  DgStatic  DgFinish  DgLabel987  DgDropMaybe
DgFinal  DgLastTwo
```

`FixC515` must be first: the default 8051 SFR map is an Atmel derivative and mislabels most of
the registers this firmware uses.

**2 — the memory map and the data**

```
DgVars   DgXdata  DgXdataBlock  DgApplyInit  DgInitTable  DgFixGap  DgDead  DgDead2
DgFloor  DgFinishTypes  DgFixScratch  DgOverlay
```

**3 — prototypes and locals**

```
DgParam0B  DgProtos  DgLocals
```

**4 — types: the SFR cleanup, the switch tables, the enums**

```
DgFixCCAP  DgSwitchFix  DgRevertAutoFuncs  DgUiStateEnum  DgValidFlagType
DgScreenEnum  DgScreenLabels  DgFactoryEnum
```

`DgRevertAutoFuncs` must follow `DgSwitchFix`: re-creating the switch-table data makes
auto-analysis create functions at the case bodies, and this undoes that. `DgValidFlagType`
must follow `DgUiStateEnum`, since it applies that enum to a second variable.

**5 — findings from the manual and the photographs**

```
DgManualXref  DgBoardPhoto  DgCable  DgHardware  DgPanel  DgPowerModule  DgPowerModule2
DgX111  DgX111b  DgX111c  DgUiComment
```

`DgPowerModule2` corrects `DgPowerModule`, and `DgX111b`/`DgX111c` each correct their
predecessor; every one of them strips the block the previous script wrote before adding its
own, so run them all rather than only the last.

### Checking the result

```
DgCoverage      -> 10129/10129 bytes, 100 %
DgSfrAudit      -> 94 SFR labels, 51 marked reserved, 43 named
DgSwitchAudit2  -> 0 anomalies
DgVerifySave    -> 103 functions, 627 symbols
```

`DgExportC` then regenerates `decompiled/`.

`decompiled/` is machine-generated and is the *evidence*: it is what Ghidra produced, carrying
every analysis comment. `src/` is the *interpretation* — hand-written C that reads like source
rather than like decompiler output. Check one against the other; they are not the same kind of
artefact.

The difference is deliberate in one place: `src/panel.c` drops the `ScreenNum_Nibbles` case,
which exists in the ROM but which no instruction can ever select (§30). A comment at the site
records what was removed and why.

### Reporting tools

The other nine scripts change nothing and can be run at any time. Four of them are the checks
above; the rest are bulk output.

```
DgCoverage  DgSfrAudit  DgSwitchAudit  DgSwitchAudit2  DgSwitchAudit3  DgVerifySave
DgExportC   DumpListing  DgBlocks
```

`DgBlocks` writes `/tmp/dg_blocks.txt` — every basic block and every conditional
branch, from Ghidra's `BasicBlockModel`. `sim/branches.py` needs it.

Twenty-one further scripts existed during the analysis and have been removed. Each answered one
question once — which instructions touch a given variable, whether a pointer is ever loaded with
something unexpected, what the switch-table case bodies contain — and every answer they produced
is written up in `FIRMWARE-ANALYSIS.md` or visible in `src/`. They were scaffolding, and the
scaffolding is not the building. Git history has them if one is ever needed again.

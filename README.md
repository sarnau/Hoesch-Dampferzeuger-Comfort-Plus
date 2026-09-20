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
| `decompiled/dgplus.c` | Ghidra decompilation of all 103 functions, with the analysis comments |
| `decompiled/dgplus.h` | every named symbol as a Keil C51 declaration — the memory map in one file |
| `Dampfsauna.gpr`, `Dampfsauna.rep/` | the Ghidra project |
| `IMG_*.jpeg`, `cache_*.jpg` | board photos |
| `*.pdf` | Hoesch operating manual and Siemens C515 documentation |

## Reproducing the Ghidra database

Import the `.bin` as **8051**, base `0x0000`, then run the scripts from `ghidra_scripts/` in
this order:

```
FixC515  DgAnnotate  DgDisplay  DgKeys  DgStatic  DgFinish  DgLabel987  DgDropMaybe
DgVars   DgXdata     DgXdataBlock  DgApplyInit  DgInitTable  DgFixGap  DgDead  DgDead2
DgFloor  DgFinishTypes  DgFixScratch  DgOverlay  DgParam0B  DgProtos  DgLocals
DgManualXref  DgBoardPhoto  DgCable  DgHardware  DgPanel
```

`DgExportC` then regenerates `decompiled/`.

`decompiled/` is machine-generated and is the *evidence*: it is what Ghidra produced, carrying
every analysis comment. `src/` is the *interpretation* — hand-written C that reads like source
rather than like decompiler output. Check one against the other; they are not the same kind of
artefact.

The remaining `Dg*` scripts are read-only reporting tools (`DgCoverage`, `DgDataAudit`,
`DgIramRefs`, `DgVarSurvey`, `DgRegs`, `DgBlockInfo`, `DgShowXdata`, `DgPtrCheck*`, `DgCheck2`,
`DgConv`, `DgVerifySave`, `DumpListing`).

## Note on third-party material

The firmware image and the Hoesch manual are Hoesch copyright; the C515 datasheet and user's
manual are Siemens/Infineon copyright. They are included here for reference in a **private**
repository. Do not make this repository public without removing them.

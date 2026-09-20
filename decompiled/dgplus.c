/* dgplus.c - decompiled firmware, DG-Plus V3.00 - NTC, #7F61, 12.03.01
 *
 * Ghidra decompiler output for all 103 functions, in address order, each
 * preceded by its analysis comment.  This is for READING: it uses Ghidra
 * idioms (undefined1, CONCAT11, sub-byte field access) and will not
 * compile.  The 8051 does all 16-bit arithmetic a byte at a time, so the
 * carry and borrow handling is explicit and noisy - see FIRMWARE-ANALYSIS.md
 * section 20 on which locals are real and which are artefacts.
 */

#include "dgplus.h"

/* ========================================================================
 * I2C_SetSCL   @ CODE:0003
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* I2C_SetSCL - drive the bit-banged I2C clock.
   CY = NOT bit 0x33 (26.3, the software bit value); written to P1.6 AND P1.4.
   Two pins carry the same level => two SCL lines (inverting open-collector
   drivers), so the level on the bus equals bit 0x33.
   Sits at the INT0 vector address but ends in RET, not RETI: external
   interrupt 0 is never enabled, the address is reused as ordinary code.
   
   Why two pins per line: the board has THREE display/panel connectors -
   Bedienteil (8 terminals) plus Anzeige 1 and Anzeige 2 (4 terminals each,
   enough for +, -, SCL, SDA).  The firmware drives two independent I2C buses
   with identical traffic and shares one input line P1.3, so Anzeige 1/2 are
   display repeaters that mirror whatever the main panel shows.
   
   Panel cable, from the 'Anschluss Bedienteil' box of the wiring diagram:
       11 weiss  +  |  supply for the Bedientableau, drawn as its own group
       12 braun  -  |
       13 gruen     |
       14 gelb      |
       15 grau      |  six signal conductors, drawn as a second group
       16 rosa      |
       17 blau      |
       18 rot       |
   The firmware needs SCL, SDA and the SDA read-back path on this cable; which of
   the six coloured wires carries what is NOT derivable from the code and needs a
   continuity check to the C515 pins.
   
   Note the Normal/Service switch is drawn on the BASE BOARD side of that box,
   beside terminals 21-26, matching jumper S101 in the board photo. It is not a
   conductor in the panel cable.
   
   The inverting drivers are real silicon: the same 74HCT540 octal inverting
   buffers that feed the relays also drive P1.4-P1.7, which is why the software
   writes the COMPLEMENT of the bit it wants on the wire.
   
   The panel link is galvanically ISOLATED by SFH6106 optocouplers, and there are
   exactly five of them (V100, V103, V104, V105, V106):
       bus A  SCL out, SDA out, SDA in   = 3   -> Bedienteil, has the keys
       bus B  SCL out, SDA out           = 2   -> Anzeige 1 / Anzeige 2
   Bus B has no return path, which independently confirms that the second bus is
   WRITE-ONLY: the Anzeige ports are display repeaters and cannot report keys.
   
   Because an optocoupler is unidirectional, SDA out and SDA in are SEPARATE
   conductors on the cable. This is not bidirectional I2C on the wire. */

void I2C_SetSCL(void)

{
  byte bVar1;
  
  bVar1 = Panel_I2C_BitValue & 1 ^ 1;
  P1_6 = bVar1;
  P1_4 = bVar1;
  return;
}



/* ========================================================================
 * Timer0_Init   @ CODE:000e
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Timer0_Init - Timer 0, mode 2 (8-bit auto-reload).
   TL0 = TH0 = 0x05 => reload after 251 machine cycles.
   TMOD: GATE0=0, C/T0=0, M1=1, M0=0.  Then TR0, EAL, ET0 set.
   ISR is reached by the LJMP 0x0138 at the Timer 0 vector (0x000B). */

void Timer0_Init(void)

{
  byte bVar1;
  
  TL0 = 5;
  TH0 = 5;
  bVar1 = TMOD;
  TMOD = bVar1 & 0xf7;
  bVar1 = TMOD;
  TMOD = bVar1 & 0xfb;
  bVar1 = TMOD;
  TMOD = bVar1 | 2;
  bVar1 = TMOD;
  TMOD = bVar1 & 0xfe;
  TR0 = 1;
  EAL = 1;
  ET0 = 1;
  return;
}



/* ========================================================================
 * NVRAM_ValidateAll   @ CODE:0027
 */

/* WARNING: Removing unreachable block (CODE,0x00e1) */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* NVRAM_ValidateAll - start-up plausibility check of the TimeKeeper contents.
   Accumulates every test into flag 0x30 and falls straight through into
   RTC_CheckValid_SetF06 at 0x0100, which raises F:06 if anything failed.
   Tests:
     - NVRAM[0x0790] and NVRAM[0x0791] must be a valid pair (1,0) or (0,1)
     - the setpoint NVRAM[0x07F0:F1] must be 100..700, i.e. 10.0 .. 70.0 C
       NOTE this is WIDER than the editor's clamp of 10.0 .. 55.0 C
     - the four programmes at 0x07A0 must be in non-overlapping ascending
       order: each programme's on-time >= the previous programme's off-time
   On failure the UI state becomes 7 -> NVRAM_LoadFactoryDefaults. */

void NVRAM_ValidateAll(void)

{
  bool bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  char cVar5;
  char cVar6;
  
  Ptr_AutoMode._0_1_ = 7;
  Ptr_AutoMode._1_1_ = 0x90;
  Ptr_Nvram0791._0_1_ = 7;
  Ptr_Nvram0791._1_1_ = 0x91;
  Ptr_Prog._0_1_ = '\a';
  Ptr_Prog._1_1_ = 0xa0;
  Ptr_Setpoint._0_1_ = 7;
  Ptr_Setpoint._1_1_ = 0xf0;
  Ptr_FragAmount._0_1_ = 7;
  Ptr_FragAmount._1_1_ = 0xc0;
  cVar6 = Nvram_AutoModeFlag;
  if (((cVar6 == '\x01') && (cVar5 = Nvram_AutoModeFlagInv, cVar5 == '\0')) ||
     ((cVar6 == '\0' && (cVar6 = Nvram_AutoModeFlagInv, cVar6 == '\x01')))) {
    bVar2 = 1;
  }
  else {
    bVar2 = 0;
  }
  bVar3 = Nvram_Setpoint._0_1_;
  bVar4 = Nvram_Setpoint._1_1_;
  if (((bVar3 < (byte)-(((bVar4 < 100) << 7) >> 7)) << 7 < '\0') ||
     (2U - (((bVar4 < 0xbd) << 7) >> 7) <= bVar3)) {
    bVar3 = 0;
  }
  else {
    bVar3 = 1;
  }
  Scratch_Bool = bVar3 & bVar2;
  Scratch16._0_1_ = 0;
  Scratch16._1_1_ = 0;
  cVar6 = '\x01';
  do {
    bVar2 = *(byte *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog);
    bVar3 = ((byte *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog))[1];
    bVar4 = Scratch16._0_1_ - (((bVar3 < (byte)Scratch16) << 7) >> 7);
    Scratch16._0_1_ = *(byte *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 2);
    Scratch16._1_1_ = *(byte *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 3);
    Scratch_Bool = bVar2 - ((((byte)Scratch16 < bVar3) << 7) >> 7) <= Scratch16._0_1_ &
                   bVar4 <= bVar2 & Scratch_Bool;
    bVar1 = 0xfa < (byte)Ptr_Prog;
    Ptr_Prog._1_1_ = (byte)Ptr_Prog + 5;
    Ptr_Prog._0_1_ = Ptr_Prog._0_1_ - ((bVar1 << 7) >> 7);
    cVar6 = cVar6 + '\x01';
  } while (cVar6 != '\x05');
  Scratch_Bool = Scratch16._0_1_ < 5U - ((((byte)Scratch16 < 0xa1) << 7) >> 7) & Scratch_Bool;
  if (-1 < (char)((Scratch_Bool ^ 1) << 7)) {
    UiState = UiState_Normal;
    Nvram_ValidFlag = UiState_Normal;
    return;
  }
  Nvram_AutoModeFlag = 0;
  Nvram_AutoModeFlagInv = 1;
  Nvram_ValidFlag = UiState_ErrorDisplay;
  UiState = UiState_LoadingDefaults;
  ErrorCode = 6;
  return;
}



/* ========================================================================
 * RTC_CheckValid_SetF06   @ CODE:0100
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* RTC_CheckValid_SetF06 - tail of the TimeKeeper plausibility check.
   On failure: NVRAM[0x0790] = 0 (leave automatic mode), NVRAM[0x0791] = 1,
   XDATA[0x0007] = 0xFF, UI state IRAM[0x58] = 7 and the error code
   IRAM[0x45] = 6  ->  display F:06, 'Programmierdaten verlorengegangen'.
   On success: IRAM[0x58] = 1 and XDATA[0x0007] = 1. */

void RTC_CheckValid_SetF06(void)

{
  byte in_ACC;
  char in_PSW;
  
  Scratch_Bool = in_ACC < 5U - (in_PSW >> 7) & Scratch_Bool;
  if ((char)((Scratch_Bool ^ 1) << 7) < '\0') {
    *(undefined1 *)CONCAT11(Ptr_AutoMode._0_1_,Ptr_AutoMode._1_1_) = 0;
    *(undefined1 *)CONCAT11(Ptr_Nvram0791._0_1_,Ptr_Nvram0791._1_1_) = 1;
    Nvram_ValidFlag = UiState_ErrorDisplay;
    UiState = UiState_LoadingDefaults;
    ErrorCode = 6;
    return;
  }
  UiState = UiState_Normal;
  Nvram_ValidFlag = UiState_Normal;
  return;
}



/* ========================================================================
 * Timer0_ISR   @ CODE:0138
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Timer0_ISR - the only interrupt in the firmware.
   Timer 0 runs in mode 2 with reload 0x05, so it overflows every 251 machine
   cycles.  The ISR divides by 100 and sets flag 0x1D, giving a tick of
   25100 machine cycles = 25.1 ms on a 12 MHz crystal.
   (The crystal is inferred: the manual specifies a 5 second alternation
   between temperature and clock, and that is exactly 200 ticks.) */

void Timer0_ISR(void)

{
  Tick_SubCount = Tick_SubCount + '\x01';
  if (99 < (byte)Tick_SubCount) {
    Tick_25ms = 1;
    Tick_SubCount = '\0';
  }
  return;
}



/* ========================================================================
 * Loop_WaitTickAndDivide   @ CODE:014f
 */

/* WARNING: Removing unreachable block (CODE,0x0199) */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Loop_WaitTickAndDivide - last call in main(), and the system timebase.
   It clears the tick flag 0x1D, advances three cascaded dividers, then BLOCKS
   at 0x0194 until the Timer 0 ISR sets 0x1D again.  So the whole main loop
   runs at a fixed 25 ms per pass.
      IRAM[0x2A] /4   -> flag 0x1B, about 100 ms : key auto-repeat phase
                                                  (tap versus press-and-hold)
      IRAM[0x28] /10  -> flag 0x08, about 1 s    : the blink clock, also
                                                  mirrored on pin P3.5
      IRAM[0x29] /10  -> flag 0x1A, about 10 s   : 5 s high / 5 s low, the
                                                  temperature <-> clock swap
   Consequences elsewhere:
      heater PWM period 400 passes            = 10 s
      temperature recomputed every 41 passes  = about 1 s
      watchdog refresh and the P5.4 monoflop toggle every 25 ms */

void Loop_WaitTickAndDivide(void)

{
  Div_FastRepeat = Div_FastRepeat + '\x01';
  if (3 < (byte)Div_FastRepeat) {
    Div_1Hz = Div_1Hz + '\x01';
    if (Div_1Hz == '\x05') {
      T1 = 1;
    }
    if (9 < (byte)Div_1Hz) {
      T1 = 0;
    }
  }
  do {
  } while( true );
}



/* ========================================================================
 * Watchdog_ServiceAndCheck   @ CODE:019a
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Watchdog_ServiceAndCheck - called once per main-loop pass.
   Safety-RAM verification before the watchdog is refreshed:
     1. the 8 relay flag PAIRS must still be complementary
        (0x0E/0x28, 0x21/0x10, 0x00/0x19, 0x27/0x18,
         0x04/0x1E, 0x22/0x11, 0x25/0x14, 0x06/0x20)
     2. XDATA[0x0000] must equal NOT XDATA[0x0009]  (shadow + inverse)
     3. XDATA[0x0000] must equal the value read back from port P4
        (the relay pins actually are where the software thinks they are)
   On any mismatch it spins at 0x0210 writing P4 = 0xFF (all relays off)
   and never refreshes the watchdog, so the C515 resets.
   On success: toggles P5.4 (external monoflop / safety relay enable),
   then the C515 watchdog refresh sequence WDT (IEN0.6) + SWDT (IEN1.6).
   Also sets P1.0-3, P3.2-4 and P5.0-3/P5.7 high (quasi-bidirectional inputs). */

void Watchdog_ServiceAndCheck(void)

{
  byte bVar1;
  char cVar2;
  byte bVar3;
  bool bVar4;
  char cVar5;
  
  bVar1 = P1;
                    /* probe */
  P1 = bVar1 | 0xf;
  bVar1 = P3;
  P3 = bVar1 | 0x1c;
  bVar1 = P5;
  P5 = bVar1 | 0x8f;
  bVar1 = Req_P4_0_Pump_On;
  if (Req_P4_0_Pump_Off != '\0') {
    bVar1 = Req_P4_0_Pump_On & 1 ^ 1;
  }
  if ((char)(bVar1 << 7) < '\0') {
    bVar1 = Req_P4_1_Unused_On;
    if (Req_P4_1_Unused_Off != '\0') {
      bVar1 = Req_P4_1_Unused_On & 1 ^ 1;
    }
    if ((char)(bVar1 << 7) < '\0') {
      bVar1 = Req_P4_2_Option_On;
      if (Req_P4_2_Option_Off != '\0') {
        bVar1 = Req_P4_2_Option_On & 1 ^ 1;
      }
      if ((char)(bVar1 << 7) < '\0') {
        bVar1 = Req_P4_3_Light_On;
        if (Req_P4_3_Light_Off != '\0') {
          bVar1 = Req_P4_3_Light_On & 1 ^ 1;
        }
        if ((char)(bVar1 << 7) < '\0') {
          bVar1 = Req_P4_4_On;
          if (Req_P4_4_Off != '\0') {
            bVar1 = Req_P4_4_On & 1 ^ 1;
          }
          if ((char)(bVar1 << 7) < '\0') {
            bVar1 = Req_P4_5_Abluft_On;
            if (Req_P4_5_Abluft_Off != '\0') {
              bVar1 = Req_P4_5_Abluft_On & 1 ^ 1;
            }
            if ((char)(bVar1 << 7) < '\0') {
              bVar1 = Req_P4_6_Steam_On;
              if (Req_P4_6_Steam_Off != '\0') {
                bVar1 = Req_P4_6_Steam_On & 1 ^ 1;
              }
              if ((char)(bVar1 << 7) < '\0') {
                bVar1 = Req_P4_7_Heater_On;
                if (Req_P4_7_Heater_Off != '\0') {
                  bVar1 = Req_P4_7_Heater_On & 1 ^ 1;
                }
                if ((char)(bVar1 << 7) < '\0') {
                  cVar5 = '\0';
                  goto LAB_CODE_01e7;
                }
              }
            }
          }
        }
      }
    }
  }
  cVar5 = -0x80;
LAB_CODE_01e7:
  if ((cVar5 < '\0') || (bVar3 = Relay_ShadowInv, bVar1 = Relay_Shadow, bVar1 != ~bVar3)) {
    cVar5 = -0x80;
  }
  else {
    cVar5 = '\0';
  }
  if ((cVar5 < '\0') || (cVar2 = Relay_Shadow, cVar5 = P4, cVar2 != cVar5)) {
    cVar5 = -0x80;
    bVar4 = true;
  }
  else {
    cVar5 = '\0';
    bVar4 = false;
  }
  Scratch_Bool = -(cVar5 >> 7);
  while (bVar4) {
    P4 = 0xff;
  }
  bVar1 = P5_4;
  P5_4 = bVar1 ^ 1;
  EAL = 0;
  WDT = 1;
  SWDT = 1;
  EAL = 1;
  return;
}



/* ========================================================================
 * main   @ CODE:0223
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* main - Keil C51, entered from _RESET via the init-table interpreter.
     Outputs_AllOff(); Timer0_Init(); ADC_Init(); FUN_20da(); FUN_0027();
     for(;;) {
         if (XDATA[0x25]==0 && XDATA[0x26]==0) Inputs_SampleAll();
         MAYBE_ControlLoop();
         MAYBE_PanelAndOutputUpdate();
         Watchdog_ServiceAndCheck();
         FUN_014f();
     } */

void main(void)

{
  char cVar1;
  
  Outputs_AllOff();
  Timer0_Init();
  ADC_Init();
  Eep_LoadServiceParams();
  NVRAM_ValidateAll();
  do {
    cVar1 = RunMode._0_1_;
    if (cVar1 == 0) {
      cVar1 = RunMode._1_1_;
    }
    if (cVar1 == 0) {
      Inputs_SampleAll();
    }
    ControlLoop();
    Panel_And_Outputs_Update();
    Watchdog_ServiceAndCheck();
    Loop_WaitTickAndDivide();
  } while( true );
}



/* ========================================================================
 * RTC_GetMinutesSinceMidnight   @ CODE:03b1
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* RTC_GetMinutesSinceMidnight - external TimeKeeper NVRAM, M48T02 class.
   Writes 0x40 (READ bit) to the control register at XDATA[0x07F8] to freeze
   the clock registers, then reads BCD hours from 0x07FB and BCD minutes from
   0x07FA and returns hours*60 + minutes in R4:R5.
   NVRAM layout (2 KB at XDATA 0x0000..0x07FF, battery backed):
       0x07F8  control   bit7 WRITE, bit6 READ
       0x07F9  seconds   bit7 = ST (oscillator stop)
       0x07FA  minutes   0x07FB hours   0x07FC day
       0x07FD  date      0x07FE month   0x07FF year
   This is the 'Eprom Time Keeper' shown on the wiring diagram, and the
   reason programmed times survive a power cut (manual: at least 3 months). */

void RTC_GetMinutesSinceMidnight(void)

{
  byte hoursBcd;
  byte hoursTensMin;
  byte minutesAcc;
  byte minutesTens;
  byte minutesUnits;
  short hourProduct;
  
  Ptr_RtcCtl._0_1_ = 7;
  Ptr_RtcCtl._1_1_ = 0xf8;
  Ptr_RtcSec._0_1_ = 7;
  Ptr_RtcSec._1_1_ = 0xf9;
  Ptr_RtcMin._0_1_ = 7;
  Ptr_RtcMin._1_1_ = 0xfa;
  Ptr_RtcHour._0_1_ = 7;
  Ptr_RtcHour._1_1_ = 0xfb;
  Rtc_Control = 0x40;
  hoursBcd = Rtc_Hours;
  Keil_Mul16((ushort)((hoursBcd & 0x30) >> 4),600);
  hourProduct = (ushort)(hoursBcd & 0xf) * 0x3c;
  hoursTensMin = (byte)hourProduct;
  minutesAcc = hoursTensMin + BANK0_R7;
  hoursBcd = ((*(byte *)CONCAT11(Ptr_RtcMin._0_1_,Ptr_RtcMin._1_1_) & 0x70) >> 4) * '\n';
  minutesTens = hoursBcd + minutesAcc;
  minutesUnits = *(byte *)CONCAT11(Ptr_RtcMin._0_1_,Ptr_RtcMin._1_1_) & 0xf;
  *(undefined1 *)CONCAT11(Ptr_RtcCtl._0_1_,Ptr_RtcCtl._1_1_) = 0;
  if (5U - (((minutesUnits + minutesTens < 0xa1) << 7) >> 7) <=
      (byte)((((char)((ushort)hourProduct >> 8) +
              (BANK0_R6 - ((CARRY1(hoursTensMin,BANK0_R7) << 7) >> 7))) -
             ((CARRY1(hoursBcd,minutesAcc) << 7) >> 7)) -
            ((CARRY1(minutesUnits,minutesTens) << 7) >> 7))) {
    ErrorCode = 6;
    UiState = UiState_LoadingDefaults;
    Nvram_ValidFlag = UiState_ErrorDisplay;
  }
  return;
}



/* ========================================================================
 * RTC_SetTimeOfDay   @ CODE:043d
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void RTC_SetTimeOfDay(void)

{
  char cVar1;
  byte bVar2;
  ushort in_R6R7;
  ushort uVar3;
  short sVar4;
  char cVar5;
  
  Ptr_RtcCtl._0_1_ = 7;
  Ptr_RtcCtl._1_1_ = 0xf8;
  Ptr_RtcSec._0_1_ = 7;
  Ptr_RtcSec._1_1_ = 0xf9;
  Ptr_RtcMin._0_1_ = 7;
  Ptr_RtcMin._1_1_ = 0xfa;
  Ptr_RtcHour._0_1_ = 7;
  Ptr_RtcHour._1_1_ = 0xfb;
  Rtc_Control = 0x80;
  cVar1 = BANK0_R6;
  bVar2 = BANK0_R7;
  uVar3 = Keil_UDiv16(in_R6R7,600);
  Scratch76 = (char)uVar3;
  sVar4 = Keil_Mul16(uVar3 & 0xff,600);
  cVar5 = bVar2 - (byte)sVar4;
  Keil_UDiv16(CONCAT11(cVar1 - ((char)((ushort)sVar4 >> 8) - (((bVar2 < (byte)sVar4) << 7) >> 7)),
                       BANK0_R3),0x3c);
  cVar5 = cVar5 + BANK0_R7 * -0x3c;
  *(byte *)CONCAT11(Ptr_RtcHour._0_1_,Ptr_RtcHour._1_1_) = Scratch76 * '\x10' + BANK0_R7 & 0x3f;
  uVar3 = Keil_UDiv16(CONCAT11(BANK0_R2,BANK0_R3),10);
  Scratch76 = (char)uVar3;
  *(byte *)CONCAT11(Ptr_RtcMin._0_1_,Ptr_RtcMin._1_1_) = cVar5 + (char)uVar3 * '\x06' & 0x7f;
  if (Scratch_Bool == '\0') {
    *(undefined1 *)CONCAT11(Ptr_RtcSec._0_1_,Ptr_RtcSec._1_1_) = 0;
  }
  else {
    *(undefined1 *)CONCAT11(Ptr_RtcSec._0_1_,Ptr_RtcSec._1_1_) = 0x80;
  }
  *(undefined1 *)CONCAT11(Ptr_RtcCtl._0_1_,Ptr_RtcCtl._1_1_) = 0;
  return;
}



/* ========================================================================
 * Key_FastRepeatTick   @ CODE:04ee
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Key_FastRepeatTick - the 'Schnellvorlauf' gate.
   Returns CY = 1 at most once every 10 main-loop passes (250 ms), and only
   once the key-hold counter IRAM[0x5B:0x5C] has reached 0x28 = 40 scans = 1 s.
   Editors call it on the 'key still held' table entry, so a tap moves one
   step and holding runs at 4 steps per second after a 1 s delay.
   
   Returns its result in CY: set when a fast-repeat step is due. */

void Key_FastRepeatTick(void)

{
  if ((KeyHoldCount._0_1_ < (byte)-((((byte)KeyHoldCount < 0x29) << 7) >> 7)) << 7 < 0) {
    Scratch_Bool = 0;
    KeyRepeat_SubCount = 0;
  }
  else {
    KeyRepeat_SubCount = KeyRepeat_SubCount + 1;
    if ((KeyRepeat_SubCount < 11) << 7 < 0) {
      Scratch_Bool = 0;
    }
    else {
      Scratch_Bool = 1;
      KeyRepeat_SubCount = 0;
    }
  }
  return;
}



/* ========================================================================
 * Key_Automatik_ShortPress   @ CODE:0515
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Key_Automatik_ShortPress - a TAP of the Automatik key toggles automatic mode.
   Counts how long the key is down in IRAM[0x09:0x0A]; on release, if the count
   was below 0x50 = 80 passes = 2 s, it flips NVRAM[0x0790]:
       1 -> 0 and NVRAM[0x0791] = 1, also clearing flags 0x05 and 0x02
       0 -> 1 and NVRAM[0x0791] = 0, but only while flag 0x05 is clear
   A press longer than 2 s falls through to Key_TopLevelMenu instead, which
   enters programming mode - exactly the manual's 'antippen' versus
   'dauerdruecken' distinction. */

void Key_Automatik_ShortPress(void)

{
  byte holdCount;
  char borrow;
  
  Ptr_AutoMode._0_1_ = 7;
  Ptr_AutoMode._1_1_ = 0x90;
  Ptr_Nvram0791._0_1_ = 7;
  Ptr_Nvram0791._1_1_ = 0x91;
  if ((((byte)Keys == 0) && (Keys._0_1_ == 1)) &&
     (AutoKeyHold._1_1_ = (byte)AutoKeyHold + 1, (byte)AutoKeyHold == 0)) {
    AutoKeyHold._0_1_ = AutoKeyHold._0_1_ + 1;
  }
  holdCount = (byte)Keys;
  if ((byte)Keys == 0) {
    holdCount = Keys._0_1_ ^ 0x80;
  }
  if (((holdCount == 0) && (AutoKeyHold._0_1_ < (byte)-((((byte)AutoKeyHold < 0x50) << 7) >> 7))) &&
     ((byte)-((((byte)AutoKeyHold == 0) << 7) >> 7) <= AutoKeyHold._0_1_)) {
    AutoKeyHold._0_1_ = 0;
    AutoKeyHold._1_1_ = 0;
    borrow = Nvram_AutoModeFlag;
    if (borrow == '\x01') {
      Nvram_AutoModeFlag = 0;
      Nvram_AutoModeFlagInv = 1;
      SteamDemand = '\0';
      Want_Abluft = 0;
    }
    else if (SteamDemand != '\x01') {
      Nvram_AutoModeFlag = 1;
      Nvram_AutoModeFlagInv = 0;
    }
  }
  if ((byte)Keys == 0 && Keys._0_1_ == 0) {
    AutoKeyHold._0_1_ = 0;
    AutoKeyHold._1_1_ = 0;
  }
  return;
}



/* ========================================================================
 * Auto_EvaluateSchedule   @ CODE:0590
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Auto_EvaluateSchedule - the four-programme 24 h timer.
     NVRAM 0x0790      1 = automatic mode active
     NVRAM 0x07A0+5n   programme n (n = 0..3), 5 bytes:
                         +0,+1  switch-on  time, minutes since midnight
                         +2,+3  switch-off time, minutes since midnight
                         +4     1 = with fragrance, 0 = without
     NVRAM 0x07F0:F1   setpoint, 0.1 C
   Reads the clock via RTC_GetMinutesSinceMidnight and, if now falls inside a
   programme, sets flag 0x05 (steam demand), loads the setpoint into
   IRAM[0x4D:0x4E] and sets flag 0x1C from the fragrance byte.
   If all four programmes are empty it sets IRAM[0x45] = 3 -> display F:03,
   clears NVRAM 0x0790 (leaves automatic mode) and sets NVRAM 0x0791 = 1.
   In manual mode (0x0790 != 1) it only loads the setpoint (0x0668). */

void Auto_EvaluateSchedule(void)

{
  bool bVar1;
  char cVar2;
  byte bVar3;
  byte in_R6;
  char cVar4;
  byte in_R7;
  byte bVar5;
  byte bVar6;
  
  Ptr_Prog._0_1_ = '\a';
  Ptr_Prog._1_1_ = 0xa0;
  Ptr_Setpoint._0_1_ = 7;
  Ptr_Setpoint._1_1_ = 0xf0;
  Ptr_AutoMode._0_1_ = 7;
  Ptr_AutoMode._1_1_ = 0x90;
  if (P1_1_DebounceState == '\0') {
    SteamDemand = 0;
  }
  else {
    cVar4 = Nvram_AutoModeFlag;
    if (cVar4 == '\x01') {
      SteamDemand = 0;
      RTC_GetMinutesSinceMidnight();
      Scratch16._0_1_ = in_R6;
      Scratch16._1_1_ = in_R7;
      Prog_EditIndex = 1;
      bVar5 = 0;
      cVar4 = '\0';
      do {
        bVar6 = *(byte *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 3);
        bVar1 = CARRY1(bVar6,bVar5);
        bVar6 = bVar6 + bVar5;
        cVar2 = *(char *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog);
        bVar3 = ((char *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog))[1];
        bVar5 = bVar6 - bVar3;
        cVar4 = (*(char *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 2) +
                (cVar4 - ((bVar1 << 7) >> 7))) - (cVar2 - (((bVar6 < bVar3) << 7) >> 7));
        if (((byte)(cVar2 - (((in_R7 < bVar3) << 7) >> 7)) <= in_R6) &&
           (in_R6 < (byte)(*(char *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 2) -
                          (((in_R7 < *(byte *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 3)) << 7)
                          >> 7)))) {
          SteamDemand = 1;
          Setpoint._0_1_ = *(undefined1 *)CONCAT11(Ptr_Setpoint._0_1_,Ptr_Setpoint._1_1_);
          Setpoint._1_1_ = ((undefined1 *)CONCAT11(Ptr_Setpoint._0_1_,Ptr_Setpoint._1_1_))[1];
          cVar2 = *(char *)CONCAT11(Ptr_Prog._0_1_ - (((0xfb < (byte)Ptr_Prog) << 7) >> 7),
                                    (byte)Ptr_Prog + 4);
          if (cVar2 == '\x01') {
            Prog_FragranceEnabled = 1;
          }
          else if (cVar2 == '\0') {
            Prog_FragranceEnabled = 0;
          }
          break;
        }
        bVar1 = 0xfa < (byte)Ptr_Prog;
        Ptr_Prog._1_1_ = (byte)Ptr_Prog + 5;
        Ptr_Prog._0_1_ = Ptr_Prog._0_1_ - ((bVar1 << 7) >> 7);
        cVar2 = Prog_EditIndex;
        Prog_EditIndex = cVar2 + '\x01';
        cVar2 = Prog_EditIndex;
      } while (cVar2 != '\x05');
      if (bVar5 == 0 && cVar4 == '\0') {
        ErrorCode = 3;
        *(undefined1 *)CONCAT11(Ptr_AutoMode._0_1_,Ptr_AutoMode._1_1_) = 0;
        *(undefined1 *)CONCAT11(Ptr_Nvram0791._0_1_,Ptr_Nvram0791._1_1_) = 1;
        UiState = UiState_ErrorDisplay;
        return;
      }
    }
    else {
      Setpoint._0_1_ = Nvram_Setpoint._0_1_;
      Setpoint._1_1_ = Nvram_Setpoint._1_1_;
      if (((char)Keys == '\0') && (Keys._0_1_ == -0x7e)) {
        if (Req_P4_6_Steam_On == '\0') {
          SteamDemand = 1;
          return;
        }
        SteamDemand = 0;
        return;
      }
    }
  }
  return;
}



/* ========================================================================
 * Key_Abluft_AndFanRunOn   @ CODE:068b
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Key_Abluft_AndFanRunOn - the exhaust-fan key and its run-on timers.
   At 0x06A1: IRAM[0x3A] == 0x40 with IRAM[0x39] == 0x80 (Abluft just pressed)
   toggles flag 0x02, which drives P4.5.  P4.5 is therefore K102 Abluft.
   The rest are two run-on counters, at the 25 ms main-loop rate:
       IRAM[0x12:0x13] up to 0x1C20 = 7200  -> 180 s  = 3 minutes
       IRAM[0x14:0x15] up to 0x5DC0 = 24000 -> 600 s  = 10 minutes
   selected by flag 0x25 (steam enable): the short one runs while steam is on,
   the long one after it stops, then the fan is switched off. */

void Key_Abluft_AndFanRunOn(void)

{
  byte bVar1;
  
  bVar1 = RunMode._0_1_;
  if (bVar1 == 0) {
    bVar1 = RunMode._1_1_;
    bVar1 = bVar1 ^ 1;
  }
  if (bVar1 == 0) {
    AbluftRunOnB._0_1_ = 0x5d;
    AbluftRunOnB._1_1_ = 0xc0;
    AbluftRunOnA._0_1_ = 0;
    AbluftRunOnA._1_1_ = 0;
  }
  if (((char)Keys == '@') && (Keys._0_1_ == -0x80)) {
    if (Req_P4_5_Abluft_On != '\0') {
      Want_Abluft = 0;
      AbluftRunOnA._0_1_ = 0x1c;
      AbluftRunOnA._1_1_ = 0x21;
      AbluftRunOnB._0_1_ = 0x5d;
      AbluftRunOnB._1_1_ = 0xc1;
      return;
    }
    Want_Abluft = 1;
    AbluftRunOnA._0_1_ = 0;
    AbluftRunOnA._1_1_ = 0;
    AbluftRunOnB._0_1_ = 0;
    AbluftRunOnB._1_1_ = 0;
    return;
  }
  if (Req_P4_6_Steam_On != '\0') {
    if (AbluftRunOnA._0_1_ < 0x1cU - ((((byte)AbluftRunOnA < 0x20) << 7) >> 7)) {
      AbluftRunOnA._1_1_ = (byte)AbluftRunOnA + 1;
      if ((byte)AbluftRunOnA == 0) {
        AbluftRunOnA._0_1_ = AbluftRunOnA._0_1_ + 1;
      }
      Want_Abluft = 1;
    }
    else {
      Want_Abluft = 0;
    }
    AbluftRunOnB._0_1_ = 0;
    AbluftRunOnB._1_1_ = 0;
    return;
  }
  if (AbluftRunOnB._0_1_ < 0x5dU - ((((byte)AbluftRunOnB < 0xc0) << 7) >> 7)) {
    AbluftRunOnB._1_1_ = (byte)AbluftRunOnB + 1;
    if ((byte)AbluftRunOnB == 0) {
      AbluftRunOnB._0_1_ = AbluftRunOnB._0_1_ + 1;
    }
    Want_Abluft = 1;
    bVar1 = (byte)AbluftRunOnB ^ 0xbe;
    if (bVar1 == 0) {
      bVar1 = AbluftRunOnB._0_1_ ^ 0x5d;
    }
    if ((bVar1 == 0) || (((byte)AbluftRunOnB == 0xbf && (AbluftRunOnB._0_1_ == 0x5d)))) {
      Light_TimerB._0_1_ = 0;
      Light_TimerB._1_1_ = 1;
    }
  }
  else {
    Want_Abluft = 0;
  }
  AbluftRunOnA._0_1_ = 0;
  AbluftRunOnA._1_1_ = 0;
  return;
}



/* ========================================================================
 * Key_Licht_AndLightTimeout   @ CODE:0728
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Key_Licht_AndLightTimeout - the cabin-light key and its automatic timeout.
   At 0x0783: IRAM[0x3A] == 0x10 with IRAM[0x39] == 0x80 (Licht just pressed)
   does CPL flag 0x0A.  Flag 0x0A is XORed with the external light-switch
   toggle (flag 0x23, from P1.2) to drive P4.3 = K104 Licht, which is why the
   panel key and the wall switch behave as a two-way pair.
   XDATA[0x0C:0x0D] and XDATA[0x0E:0x0F] time the light against steam demand
   (flag 0x05) so it follows the steam programme. */

void Key_Licht_AndLightTimeout(void)

{
  char cVar1;
  byte bVar2;
  
  cVar1 = Light_TimerA._0_1_;
  if (cVar1 == '\0') {
    cVar1 = Light_TimerA._1_1_;
  }
  if (((cVar1 == '\0') && (*(char *)CONCAT11(Ptr_AutoMode._0_1_,Ptr_AutoMode._1_1_) == '\x01')) &&
     (SteamDemand != '\0')) {
    Light_TimerA._0_1_ = 0;
    Light_TimerA._1_1_ = 1;
    Want_Light_Panel = 0;
    In_ExtLightSwitchToggle = 1;
  }
  cVar1 = *(char *)CONCAT11(Ptr_AutoMode._0_1_,Ptr_AutoMode._1_1_);
  if ((cVar1 == '\0') || (SteamDemand != '\x01')) {
    Light_TimerA._0_1_ = 0;
    Light_TimerA._1_1_ = 0;
  }
  bVar2 = Light_TimerB._0_1_;
  if (bVar2 == 0) {
    bVar2 = Light_TimerB._1_1_;
    bVar2 = bVar2 ^ 1;
  }
  if ((bVar2 == 0) && (cVar1 == '\x01')) {
    Want_Light_Panel = 0;
    In_ExtLightSwitchToggle = 0;
  }
  if (((cVar1 == '\0') || (SteamDemand == '\x01')) || (Want_Abluft != '\0')) {
    Light_TimerB._0_1_ = 0;
    Light_TimerB._1_1_ = 0;
  }
  if (((char)Keys == '\x10') && (Keys._0_1_ == -0x80)) {
    Want_Light_Panel = Want_Light_Panel ^ 1;
  }
  return;
}



/* ========================================================================
 * Key_Duft   @ CODE:0790
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Key_Duft(void)

{
  if ((char)Keys == 0x20 && Keys._0_1_ == 0x0) {
    DuftScreenActive = 1;
    DispValue._1_1_ = 1;
    ScreenNum = ScreenNum_ValueBlink;
    Led_Duft = 1;
    DispValue._0_1_ = 0x0;
  }
  if ((char)Keys == '\0' && Keys._0_1_ == '\0') {
    DuftScreenActive = 0;
    UiState = UiState_Normal;
    Prog_FragranceEnabled = 0;
  }
  return;
}



/* ========================================================================
 * Fragrance_AmountEdit   @ CODE:07b2
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Fragrance_AmountEdit - UI state 5, the 'Duftstoffmenge' 1..99 setting.
   Edit buffer XDATA[0x1A:0x1B].  Note the stored value is the COMPLEMENT of
   the displayed dose: Fragrance_ClampAndShow displays 100 - value, so the
   left arrow, which subtracts, raises the number the user sees.  That matches
   the manual ('linke Pfeil-Taste eine hoehere Foerdermenge').
       left  0x04 : -1  (tap)   / -5 with Key_FastRepeatTick
       right 0x08 : +1  (tap)   / +5 with Key_FastRepeatTick
       no key     : after 0xC8 = 200 passes = 5 s the buffer is written to
                    NVRAM[0x07C0:C1] and the UI returns to state 1.  There is
                    deliberately no '#' confirmation, as the manual says.
   Shown on screen 11 (blinking, leading zero blanked). */

void Fragrance_AmountEdit(void)

{
  Want_FragrancePump = 0;
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  if (Div_5s == '\x05') {
    Tick_5s_Alternate = 1;
  }
  if (10 < (byte)Div_5s) {
    Tick_5s_Alternate = 0;
    Div_5s = '\0';
  }
  do {
  } while ((char)((Tick_25ms & 1 ^ 1) << 7) < '\0');
  return;
}



/* ========================================================================
 * Fragrance_Plus1   @ CODE:07fc
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Fragrance_Plus1(void)

{
  char cVar1;
  
  cVar1 = Fragrance_EditBuf._1_1_;
  Fragrance_EditBuf._1_1_ = cVar1 + 1;
  if (cVar1 + 1 == 0) {
    cVar1 = Fragrance_EditBuf._0_1_;
    Fragrance_EditBuf._0_1_ = cVar1 + 1;
  }
  Fragrance_ClampAndShow();
  return;
}



/* ========================================================================
 * Fragrance_Minus1   @ CODE:0821
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Fragrance_Minus1(void)

{
  char cVar1;
  char cVar2;
  
  cVar2 = Fragrance_EditBuf._1_1_;
  Fragrance_EditBuf._1_1_ = cVar2 + -1;
  cVar1 = Fragrance_EditBuf._0_1_;
  Fragrance_EditBuf._0_1_ = cVar1 + (-1 - (((cVar2 != '\0') << 7) >> 7));
  Fragrance_ClampAndShow();
  return;
}



/* ========================================================================
 * Fragrance_ClampAndShow   @ CODE:0844
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Fragrance_ClampAndShow - clamp and render the fragrance dose.
   Adds 10, clamps to 0x0B..0x6D (11..109), subtracts 10 again, so the stored
   value is held to 1..99.  Then displays 100 - value on screen 11. */

void Fragrance_ClampAndShow(void)

{
  char borrow;
  byte clamped;
  byte scratch;
  
  clamped = Fragrance_EditBuf._1_1_;
  Fragrance_EditBuf._1_1_ = clamped + 10;
  borrow = Fragrance_EditBuf._0_1_;
  Fragrance_EditBuf._0_1_ = borrow - (((0xf5 < clamped) << 7) >> 7);
  scratch = Fragrance_EditBuf._1_1_;
  clamped = Fragrance_EditBuf._0_1_;
  if ((byte)-(((scratch < 0x6d) << 7) >> 7) <= clamped) {
    Fragrance_EditBuf._0_1_ = 0;
    Fragrance_EditBuf._1_1_ = 0x6d;
  }
  scratch = Fragrance_EditBuf._1_1_;
  clamped = Fragrance_EditBuf._0_1_;
  if (clamped < (byte)-(((scratch < 0xc) << 7) >> 7)) {
    Fragrance_EditBuf._0_1_ = 0;
    Fragrance_EditBuf._1_1_ = 0xb;
  }
  clamped = Fragrance_EditBuf._1_1_;
  Fragrance_EditBuf._1_1_ = clamped - 10;
  borrow = Fragrance_EditBuf._0_1_;
  Fragrance_EditBuf._0_1_ = borrow + (-1 - (((9 < clamped) << 7) >> 7));
  borrow = Fragrance_EditBuf._0_1_;
  clamped = Fragrance_EditBuf._1_1_;
  DispValue._1_1_ = 'd' - clamped;
  DispValue._0_1_ = -(borrow - (((100 < clamped) << 7) >> 7));
  ScreenNum = ScreenNum_ValueBlink;
  return;
}



/* ========================================================================
 * FragrancePump_DoseTimer   @ CODE:089b
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* FragrancePump_DoseTimer - drives flag 0x12, which is P4.0, the dosing pump.
   
     period  IRAM[0x0D:0x0E] = Fragrance_Amount * 40 passes = amount * 1 s
     counter IRAM[0x0B:0x0C] free-runs up to the period, then restarts
     pump is ON while counter < XDATA[0x08] (Opt_PumpDoseTime, 0..30 passes,
     i.e. up to 0.75 s per cycle)
   
   Two gates before any of that:
     - SteamDemand (flag 0x05) must be set
     - the temperature IRAM[0x51:0x52] must be >= 0x015E = 350 = 35.0 C
       (the compare at 0x08E3), which is the manual's 'Die Duftstoffdosierung
       setzt ab einer Kabinentemperatur von 35 C ein'
   
   Note the sense of the amount: the stored byte is the COMPLEMENT of the dose
   the user sees (Fragrance_ClampAndShow displays 100 - value), so a higher
   displayed dose gives a smaller stored value, a shorter period and therefore
   more frequent dosing.  Dose 99 -> period 1 s, dose 50 -> 50 s, dose 1 -> 99 s. */

void FragrancePump_DoseTimer(void)

{
  undefined1 uVar1;
  word a;
  undefined1 uVar2;
  short sVar3;
  byte doseWindow;
  
  Ptr_FragAmount._0_1_ = 7;
  Ptr_FragAmount._1_1_ = 0xc0;
  uVar1 = Nvram_FragranceAmount._0_1_;
  uVar2 = Nvram_FragranceAmount._1_1_;
  a = Nvram_FragranceAmount;
  Fragrance_Amount._0_1_ = uVar1;
  Fragrance_Amount._1_1_ = uVar2;
  Fragrance_EditBuf._0_1_ = uVar1;
  Fragrance_EditBuf._1_1_ = uVar2;
  sVar3 = Keil_Mul16(a,0x28);
  FragrancePeriod._0_1_ = (char)((ushort)sVar3 >> 8);
  FragrancePeriod._1_1_ = (byte)sVar3;
  if (SteamDemand == '\0') {
    Prog_FragranceEnabled = 0;
    return;
  }
  if ((((char)Keys == ' ') && (Keys._0_1_ == -0x80)) &&
     (*(char *)CONCAT11(Ptr_AutoMode._0_1_,Ptr_AutoMode._1_1_) == '\0')) {
    Prog_FragranceEnabled = Prog_FragranceEnabled ^ 1;
  }
  if ((Prog_FragranceEnabled != 0) &&
     (1U - ((((byte)Temperature < 0x5e) << 7) >> 7) <= Temperature._0_1_)) {
    if ((PumpDoseCount._0_1_ <
        (byte)(FragrancePeriod._0_1_ - ((((byte)PumpDoseCount < (byte)sVar3) << 7) >> 7))) << 7 <
        '\0') {
      PumpDoseCount._1_1_ = (byte)PumpDoseCount + 1;
      if ((byte)PumpDoseCount == 0) {
        PumpDoseCount._0_1_ = PumpDoseCount._0_1_ + 1;
      }
    }
    else {
      PumpDoseCount._0_1_ = 0;
      PumpDoseCount._1_1_ = 0;
    }
    doseWindow = Opt_PumpDoseTime;
    if (PumpDoseCount._0_1_ <
        (byte)(((char)doseWindow >> 7) - ((((byte)PumpDoseCount < doseWindow) << 7) >> 7))) {
      Want_FragrancePump = 1;
      return;
    }
    Want_FragrancePump = 0;
    return;
  }
  Want_FragrancePump = 0;
  PumpDoseCount._0_1_ = 0;
  PumpDoseCount._1_1_ = 0;
  return;
}



/* ========================================================================
 * Option_HashKeyTogglesP4_2   @ CODE:092a
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Option_HashKeyTogglesP4_2 - optional extra output.
   If the service parameter XDATA[0x05] (EEPROM byte 2) is 1, then from the
   normal display (IRAM[0x58] == 1) a press of '#' toggles flag 0x0B, which is
   the only normal-mode driver of P4.2.  If the parameter is 0, flag 0x0B is
   held clear and P4.2 never switches.
   This is what P4.2 is for: a relay enabled by a service option and operated
   with the '#' key.  Whether the physical relay is K103 Zuluft or K105 Extern
   still needs one measurement. */

void Option_HashKeyTogglesP4_2(void)

{
  char cVar1;
  
  cVar1 = Opt_HashTogglesP4_2;
  if (cVar1 == '\x01') {
    if (((UiState == UiState_Normal) && ((char)Keys == -0x80)) && (Keys._0_1_ == -0x80)) {
      Want_OptionRelay = Want_OptionRelay ^ 1;
      return;
    }
  }
  else {
    Want_OptionRelay = 0;
  }
  return;
}



/* ========================================================================
 * Key_TopLevelMenu   @ CODE:0946
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Key_TopLevelMenu - dispatch from the normal display, via Keil_SwitchDispatch16.
   Table entries are {addr_hi, addr_lo, IRAM[0x39], IRAM[0x3A]}:
       0x3A = 0x01 -> 0x0996  Temperatur, begin setpoint edit
       0x3A = 0x02 -> 0x0987  Uhrzeit, begin clock set
       0x3A = 0x20 -> 0x09CF  Duft
       0x3A = 0x8C -> 0x09CB  service combination
       0x39 = 0x01 -> 0x09B2  Automatik, enter programming mode
       default     -> 0x09D2 */

void Key_TopLevelMenu(void)

{
  char *in_R0;
  byte bVar1;
  char cVar2;
  char in_PSW;
  char *in_DPTR;
  
  bVar1 = (byte)Keys ^ 4;
  if (bVar1 == 0) {
    bVar1 = Keys._0_1_ ^ 0x80;
  }
  if ((bVar1 == 0) ||
     ((in_PSW = ((byte)Keys < 8) << 7, (byte)Keys == 8 &&
      (in_PSW = (Keys._0_1_ < 0x80) << 7, Keys._0_1_ == 0x80)))) {
    UiState = UiState_FragranceAmount;
  }
  if ((char)KeyHoldCount == 'P' && KeyHoldCount._0_1_ == '\0') {
    cVar2 = Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
    nop();
    *in_DPTR = cVar2 - (*in_R0 - (in_PSW >> 7));
    Fragrance_ClampAndShow();
    return;
  }
  return;
}



/* ========================================================================
 * Setpoint_BeginEdit   @ CODE:0996
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Setpoint_BeginEdit - copy NVRAM[0x07F0:F1] into the edit buffer
   XDATA[0x0012:0x0013] and switch the UI to screen 3 (IRAM[0x58] = 3). */

void Setpoint_BeginEdit(void)

{
  undefined1 uVar1;
  undefined1 uVar2;
  
  Ptr_Setpoint._0_1_ = 7;
  Ptr_Setpoint._1_1_ = 0xf0;
  uVar1 = Nvram_Setpoint._0_1_;
  uVar2 = Nvram_Setpoint._1_1_;
  Setpoint_EditBuf._0_1_ = uVar1;
  Setpoint_EditBuf._1_1_ = uVar2;
  UiState = UiState_SetpointEdit;
  return;
}



/* ========================================================================
 * Key_Automatik_EnterProgramming   @ CODE:09b2
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Key_Automatik_EnterProgramming(void)

{
  Ptr_Prog._0_1_ = 7;
  Ptr_Prog._1_1_ = 0xa0;
  Prog_EditIndex = 1;
  Prog_EditStep = 1;
  Prog_TimeFloor._0_1_ = 0;
  Prog_TimeFloor._1_1_ = 0;
  UiState = UiState_ProgrammeEdit;
  return;
}



/* ========================================================================
 * Key_Duft_BeginAmountEdit   @ CODE:09cf
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Key_Duft_BeginAmountEdit(void)

{
  UiState = UiState_DuftScreen;
  return;
}



/* ========================================================================
 * Panel_BuildIndicatorFlags   @ CODE:09d3
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Panel_BuildIndicatorFlags(void)

{
  char cVar1;
  undefined1 in_R6;
  undefined1 in_R7;
  byte bVar2;
  
  Ptr_AutoMode._0_1_ = 7;
  Ptr_AutoMode._1_1_ = 0x90;
  if (((byte)Keys == 0) && (Keys._0_1_ == 1)) {
    Led_Automatik = Tick_100ms_RepeatPhase & 1;
  }
  else {
    cVar1 = Nvram_AutoModeFlag;
    Led_Automatik = cVar1 == '\x01';
  }
  if ((SteamDemand == '\0') || (cVar1 = Nvram_AutoModeFlag, cVar1 != '\0')) {
    Led_Hand = 0;
  }
  else {
    Led_Hand = 1;
  }
  if (((byte)Keys == 1 && Keys._0_1_ == 0) && (Tick_100ms_RepeatPhase != 0)) {
    Led_Temperatur = 1;
  }
  else {
    Led_Temperatur = 0;
  }
  if (((byte)Keys == 2 && Keys._0_1_ == 0) && (Tick_100ms_RepeatPhase != 0)) {
    Led_Uhrzeit = 1;
  }
  else {
    Led_Uhrzeit = 0;
  }
  bVar2 = In_ExtLightSwitchToggle;
  if (Want_Light_Panel != '\0') {
    bVar2 = In_ExtLightSwitchToggle & 1 ^ 1;
  }
  Led_Licht = (char)(bVar2 << 7) < '\0';
  Led_Abluft = Want_Abluft & 1;
  if ((byte)Keys == 0x20 && Keys._0_1_ == 0) {
    Led_Duft = Tick_100ms_RepeatPhase & 1;
  }
  else if ((Prog_FragranceEnabled == '\0') || (cVar1 = Nvram_AutoModeFlag, cVar1 != '\0')) {
    Led_Duft = 0;
  }
  else {
    Led_Duft = 1;
  }
  if ((RauteLedFlashTimer == '\0') << 7 < '\0') {
    if ((Want_OptionRelay == '\0') || (UiState != UiState_Normal)) {
      Led_Raute = 0;
    }
    else {
      Led_Raute = 1;
    }
  }
  else {
    RauteLedFlashTimer = RauteLedFlashTimer + -1;
    Led_Raute = 1;
  }
  cVar1 = Nvram_AutoModeFlag;
  if (cVar1 == '\x01') {
    if (SteamDemand == '\0') {
      LedMatrixIdx_Row1or2 = 0;
    }
    else {
      LedMatrixIdx_Row1or2 = Prog_EditIndex;
    }
    if (Prog_FragranceEnabled == '\0') {
      LedMatrixIdx_Row3 = 0;
    }
    else {
      LedMatrixIdx_Row3 = Prog_EditIndex;
    }
  }
  else {
    LedMatrixIdx_Row1or2 = 0;
    LedMatrixIdx_Row3 = 0;
  }
  if ((byte)Keys == 0x8c && Keys._0_1_ == 0) {
    if (Tick_100ms_RepeatPhase == 0) {
      LedMatrixIdx_Row1or2 = 0;
      LedMatrixIdx_Row3 = 0;
    }
    else {
      LedMatrixIdx_Row1or2 = 9;
      LedMatrixIdx_Row3 = 9;
    }
  }
  if (ErrorCode == '\0') {
    if (((byte)Keys != 2 || Keys._0_1_ != 0) && ((byte)Keys != 1 || Keys._0_1_ != 0)) {
      if (Tick_5s_Alternate == '\0') {
        RTC_GetMinutesSinceMidnight();
        DispValue._0_1_ = in_R6;
        DispValue._1_1_ = in_R7;
        ScreenNum = ScreenNum_Clock;
        return;
      }
      DispValue._0_1_ = Temperature._0_1_;
      DispValue._1_1_ = (undefined1)Temperature;
      ScreenNum = ScreenNum_Temperature;
      return;
    }
    if ((byte)Keys == 2 && Keys._0_1_ == 0) {
      RTC_GetMinutesSinceMidnight();
      ScreenNum = ScreenNum_Clock;
      DispValue._0_1_ = in_R6;
      DispValue._1_1_ = in_R7;
    }
    if ((byte)Keys == 1 && Keys._0_1_ == 0) {
      Ptr_Setpoint._0_1_ = 7;
      Ptr_Setpoint._1_1_ = 0xf0;
      DispValue._0_1_ = Nvram_Setpoint._0_1_;
      DispValue._1_1_ = Nvram_Setpoint._1_1_;
      ScreenNum = ScreenNum_Temperature;
    }
    bVar2 = (byte)Keys ^ 4;
    if (bVar2 == 0) {
      bVar2 = Keys._0_1_ ^ 0x80;
    }
    if (bVar2 != 0) {
      bVar2 = (byte)Keys ^ 8;
      if (bVar2 == 0) {
        bVar2 = Keys._0_1_ ^ 0x80;
      }
      if (bVar2 != 0) {
        return;
      }
    }
    DispValue._0_1_ = Fragrance_Amount._0_1_;
    DispValue._1_1_ = Fragrance_Amount._1_1_;
    ScreenNum = ScreenNum_ValueBlink;
    return;
  }
  ScreenNum = ScreenNum_Fault;
  Ptr_AutoMode._1_1_ = 0x90;
  Ptr_AutoMode._0_1_ = 7;
  DispValue._1_1_ = ErrorCode;
  DispValue._0_1_ = 0;
  return;
}



/* ========================================================================
 * Clock_Edit   @ CODE:0b4f
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Clock_Edit(void)

{
  undefined1 *in_R1;
  
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  P0 = *in_R1;
  nop();
  nop();
  if (KeyHoldCount._0_1_ < 2U - ((((byte)KeyHoldCount < 89) << 7) >> 7)) {
    Clock_WrapAndShow();
    return;
  }
  UiState = UiState_Normal;
  Clock_WrapAndShow();
  return;
}



/* ========================================================================
 * Clock_Save   @ CODE:0b87
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Clock_Save(void)

{
  undefined1 uVar1;
  
  uVar1 = Clock_EditBuf._0_1_;
  uVar1 = Clock_EditBuf._1_1_;
  Scratch_Bool = 0;
  RTC_SetTimeOfDay();
  RauteLedFlashTimer = 0x28;
  UiState = UiState_Normal;
  Clock_WrapAndShow();
  return;
}



/* ========================================================================
 * Clock_PlusHour   @ CODE:0b9d
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Clock_PlusHour(void)

{
  char cVar1;
  byte bVar2;
  
  bVar2 = Clock_EditBuf._1_1_;
  Clock_EditBuf._1_1_ = bVar2 + 0x3c;
  cVar1 = Clock_EditBuf._0_1_;
  Clock_EditBuf._0_1_ = cVar1 - (((0xc3 < bVar2) << 7) >> 7);
  Clock_WrapAndShow();
  return;
}



/* ========================================================================
 * Clock_PlusMinute   @ CODE:0bc7
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Clock_PlusMinute(void)

{
  char cVar1;
  byte bVar2;
  undefined1 uVar3;
  undefined1 uVar4;
  byte bVar5;
  ushort uVar6;
  char *pcVar7;
  byte *pbVar8;
  
  uVar3 = Clock_EditBuf._0_1_;
  pcVar7 = (char *)((short)&Clock_EditBuf + 1);
  uVar4 = Clock_EditBuf._1_1_;
  uVar6 = Keil_UDiv16(CONCAT11(uVar3,uVar4),0x3c);
  Scratch16._0_1_ = (char)uVar6;
  cVar1 = *pcVar7;
  *pcVar7 = cVar1 + '\x01';
  if (cVar1 + '\x01' == '\0') {
    cVar1 = Clock_EditBuf._0_1_;
    Clock_EditBuf._0_1_ = cVar1 + '\x01';
  }
  uVar3 = Clock_EditBuf._0_1_;
  pbVar8 = (byte *)((short)&Clock_EditBuf + 1);
  uVar4 = Clock_EditBuf._1_1_;
  uVar6 = Keil_UDiv16(CONCAT11(uVar3,uVar4),0x3c);
  Scratch16._1_1_ = (byte)uVar6;
  if (Scratch16._0_1_ + 1U <= (byte)Scratch16) {
    bVar2 = *pbVar8;
    *pbVar8 = bVar2 - 0x3c;
    cVar1 = Clock_EditBuf._0_1_;
    Clock_EditBuf._0_1_ = cVar1 + (-1 - (((0x3b < bVar2) << 7) >> 7));
    Clock_WrapAndShow();
    return;
  }
  bVar5 = Clock_EditBuf._1_1_;
  bVar2 = Clock_EditBuf._0_1_;
  if (5U - (((bVar5 < 0xa0) << 7) >> 7) <= bVar2) {
    bVar2 = Clock_EditBuf._1_1_;
    Clock_EditBuf._1_1_ = bVar2 + 0x60;
    cVar1 = Clock_EditBuf._0_1_;
    Clock_EditBuf._0_1_ = cVar1 + (-6 - (((0x9f < bVar2) << 7) >> 7));
  }
  DispValue._0_1_ = Clock_EditBuf._0_1_;
  DispValue._1_1_ = Clock_EditBuf._1_1_;
  ScreenNum = ScreenNum_ClockBlink;
  Led_Uhrzeit = Tick_1Hz_Blink & 1;
  return;
}



/* ========================================================================
 * Clock_WrapAndShow   @ CODE:0c4c
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Clock_WrapAndShow - common tail of the clock editor.
   Wraps XDATA[0x14:0x15] at 0x05A0 = 1440 minutes (24 h) by subtracting 1440,
   then shows it on screen 2 (clock with the colon blinking) and drives LED
   flag 0x0F from the ~1 Hz flag 0x08.
   The left arrow adds 60 minutes; the right arrow adds 1 minute but compares
   the hour before and after and subtracts 60 if it rolled over, so minutes
   wrap 59 -> 00 within the same hour. */

void Clock_WrapAndShow(void)

{
  byte bVar1;
  char cVar2;
  byte bVar3;
  
  bVar3 = Clock_EditBuf._1_1_;
  bVar1 = Clock_EditBuf._0_1_;
  if (5U - (((bVar3 < 0xa0) << 7) >> 7) <= bVar1) {
    bVar1 = Clock_EditBuf._1_1_;
    Clock_EditBuf._1_1_ = bVar1 + 0x60;
    cVar2 = Clock_EditBuf._0_1_;
    Clock_EditBuf._0_1_ = cVar2 + (-6 - (((0x9f < bVar1) << 7) >> 7));
  }
  DispValue._0_1_ = Clock_EditBuf._0_1_;
  DispValue._1_1_ = Clock_EditBuf._1_1_;
  ScreenNum = ScreenNum_ClockBlink;
  Led_Uhrzeit = Tick_1Hz_Blink & 1;
  return;
}



/* ========================================================================
 * Setpoint_Edit   @ CODE:0c7a
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Setpoint_Edit(void)

{
  undefined1 uVar1;
  byte bVar2;
  byte bVar3;
  char *in_R0;
  
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  uVar1 = P0;
  nop();
  *in_R0 = *in_R0 + -1;
  if (2U - ((((byte)KeyHoldCount < 0x59) << 7) >> 7) <= KeyHoldCount._0_1_) {
    UiState = UiState_Normal;
  }
  bVar3 = Setpoint_EditBuf._1_1_;
  bVar2 = Setpoint_EditBuf._0_1_;
  if (2U - (((bVar3 < 0x26) << 7) >> 7) <= bVar2) {
    Setpoint_EditBuf._0_1_ = 2;
    Setpoint_EditBuf._1_1_ = 0x26;
  }
  bVar3 = Setpoint_EditBuf._1_1_;
  bVar2 = Setpoint_EditBuf._0_1_;
  if (bVar2 < (byte)-(((bVar3 < 0x65) << 7) >> 7)) {
    Setpoint_EditBuf._0_1_ = 0;
    Setpoint_EditBuf._1_1_ = 100;
  }
  DispValue._0_1_ = Setpoint_EditBuf._0_1_;
  DispValue._1_1_ = Setpoint_EditBuf._1_1_;
  ScreenNum = ScreenNum_TemperatureBlink;
  Led_Temperatur = Tick_1Hz_Blink & 1;
  return;
}



/* ========================================================================
 * Prog_EditOnTime   @ CODE:0d54
 */

/* WARNING: Instruction at (CODE,0x0d77) overlaps instruction at (CODE,0x0d76)
    */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Prog_EditOnTime(void)

{
  byte bVar1;
  undefined1 uVar2;
  char cVar3;
  byte bVar4;
  undefined1 uVar5;
  char in_R1;
  undefined1 in_R6;
  undefined1 in_R7;
  byte bVar6;
  
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  Setpoint_Edit();
  if (in_R1 != -0x80) {
    nop();
    nop();
    nop();
    Prog_TimeFloor._0_1_ = *(undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_);
    Prog_TimeFloor._1_1_ = ((undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_))[1];
    Prog_EditStep = 0;
    RauteLedFlashTimer = 0x28;
    bVar6 = *(byte *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_);
    bVar1 = ((byte *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_))[1];
    if (bVar6 < 5U - (((bVar1 < 0xa1) << 7) >> 7)) {
      cVar3 = Prog_TimeFloor._0_1_;
      bVar4 = Prog_TimeFloor._1_1_;
      if ((byte)(cVar3 - (((bVar1 < bVar4) << 7) >> 7)) <= bVar6) {
        RauteLedFlashTimer = 0x28;
        return;
      }
    }
    uVar2 = Prog_TimeFloor._0_1_;
    uVar5 = Prog_TimeFloor._1_1_;
    *(undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) = uVar2;
    ((undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_))[1] = uVar5;
    return;
  }
  uVar2 = P0_5;
  if (SteamDemand == '\0') {
    LedMatrixIdx_Row1or2 = 0;
  }
  else {
    LedMatrixIdx_Row1or2 = Prog_EditIndex;
  }
  if (Prog_FragranceEnabled == '\0') {
    LedMatrixIdx_Row3 = 0;
  }
  else {
    LedMatrixIdx_Row3 = Prog_EditIndex;
  }
  if ((byte)Keys == 0x8c && Keys._0_1_ == 0) {
    if (Tick_100ms_RepeatPhase == '\0') {
      LedMatrixIdx_Row1or2 = 0;
      LedMatrixIdx_Row3 = 0;
    }
    else {
      LedMatrixIdx_Row1or2 = 9;
      LedMatrixIdx_Row3 = 9;
    }
  }
  if (ErrorCode != '\0') {
    ScreenNum = ScreenNum_Fault;
    DispValue._1_1_ = ErrorCode;
    DispValue._0_1_ = 0;
    return;
  }
  if (((byte)Keys != 2 || Keys._0_1_ != 0) && ((byte)Keys != 1 || Keys._0_1_ != 0)) {
    if (Tick_5s_Alternate != '\0') {
      DispValue._0_1_ = Temperature._0_1_;
      DispValue._1_1_ = (undefined1)Temperature;
      ScreenNum = ScreenNum_Temperature;
      return;
    }
    RTC_GetMinutesSinceMidnight();
    DispValue._0_1_ = in_R6;
    DispValue._1_1_ = in_R7;
    ScreenNum = ScreenNum_Clock;
    return;
  }
  if ((byte)Keys == 2 && Keys._0_1_ == 0) {
    RTC_GetMinutesSinceMidnight();
    ScreenNum = ScreenNum_Clock;
    DispValue._0_1_ = in_R6;
    DispValue._1_1_ = in_R7;
  }
  if ((byte)Keys == 1 && Keys._0_1_ == 0) {
    Ptr_Setpoint._0_1_ = 7;
    Ptr_Setpoint._1_1_ = 0xf0;
    DispValue._0_1_ = Nvram_Setpoint._0_1_;
    DispValue._1_1_ = Nvram_Setpoint._1_1_;
    ScreenNum = ScreenNum_Temperature;
  }
  bVar6 = (byte)Keys ^ 4;
  if (bVar6 == 0) {
    bVar6 = Keys._0_1_ ^ 0x80;
  }
  if (bVar6 != 0) {
    bVar6 = (byte)Keys ^ 8;
    if (bVar6 == 0) {
      bVar6 = Keys._0_1_ ^ 0x80;
    }
    if (bVar6 != 0) {
      return;
    }
  }
  DispValue._0_1_ = Fragrance_Amount._0_1_;
  DispValue._1_1_ = Fragrance_Amount._1_1_;
  ScreenNum = ScreenNum_ValueBlink;
  return;
}



/* ========================================================================
 * Prog_EditOffTime   @ CODE:0e83
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Prog_EditOffTime(void)

{
  byte bVar1;
  byte bVar2;
  undefined1 uVar3;
  byte bVar4;
  undefined1 uVar5;
  char cVar6;
  char in_R3;
  ushort in_R4R5;
  ushort uVar7;
  undefined2 in_R6R7;
  char cVar8;
  
  cVar6 = (char)((ushort)in_R6R7 >> 8);
  cVar8 = Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  uVar3 = P0;
  if (in_R3 == '\x01') {
    uVar7 = CONCAT11(cVar6 + '\x03',uVar3);
  }
  else {
    uVar7 = CONCAT11(cVar6 + '\x02',cVar8 + '\x01');
    in_R4R5 = 0x3c;
  }
  Keil_UDiv16(uVar7,in_R4R5);
  cVar6 = BANK0_R7;
  Keil_Add8To16AtDptr((ushort *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_),0,0xf);
  uVar7 = Keil_UDiv16(*(ushort *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_),0x3c);
  if (cVar6 + 1U <= (byte)uVar7) {
    Keil_Add8To16AtDptr((ushort *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_),0xff,0xc4);
  }
  bVar1 = *(byte *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_);
  bVar2 = ((byte *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_))[1];
  if ((5U - (((bVar2 < 0xa1) << 7) >> 7) <= bVar1) ||
     (cVar6 = Prog_TimeFloor._0_1_, bVar4 = Prog_TimeFloor._1_1_,
     bVar1 < (byte)(cVar6 - (((bVar2 < bVar4) << 7) >> 7)))) {
    uVar3 = Prog_TimeFloor._0_1_;
    uVar5 = Prog_TimeFloor._1_1_;
    *(undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) = uVar3;
    ((undefined1 *)CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_))[1] = uVar5;
  }
  return;
}



/* ========================================================================
 * Prog_EditFragrance   @ CODE:0fb9
 */

/* WARNING: Instruction at (CODE,0x0f49) overlaps instruction at (CODE,0x0f48)
    */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Prog_EditFragrance(void)

{
  char cVar1;
  undefined1 uVar2;
  byte bVar3;
  undefined1 uVar4;
  char *in_R1;
  char in_R2;
  byte bVar5;
  ushort uVar6;
  byte bVar7;
  undefined2 in_R6R7;
  
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  if (Tick_1Hz_Blink == '\0') {
    if (Led_Uhrzeit != '\x01') goto code_c0x0f44;
    bVar5 = (byte)((ushort)in_R6R7 >> 8);
    bVar7 = (char)in_R6R7 + 1;
  }
  else {
    Tick_1Hz_Blink = '\0';
code_c0x0f44:
    func_0x0caa();
    *in_R1 = *in_R1 + '\x01';
    Keil_Add8To16AtDptr((ushort *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 2),0,0xf);
    uVar6 = Keil_UDiv16(*(ushort *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 2),0x3c);
    if (in_R2 + 1U <= (byte)uVar6) {
      Keil_Add8To16AtDptr((ushort *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 2),0xff,0xc4);
    }
    bVar5 = *(byte *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 2);
    bVar7 = *(byte *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 3);
    if (5U - (((bVar7 < 0xa1) << 7) >> 7) <= bVar5) goto LAB_CODE_0fa4;
  }
  cVar1 = Prog_TimeFloor._0_1_;
  bVar3 = Prog_TimeFloor._1_1_;
  if ((byte)(cVar1 - (((bVar7 < bVar3) << 7) >> 7)) <= bVar5) {
    return;
  }
LAB_CODE_0fa4:
  uVar2 = Prog_TimeFloor._0_1_;
  uVar4 = Prog_TimeFloor._1_1_;
  *(undefined1 *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 2) = uVar2;
  *(undefined1 *)(CONCAT11(Ptr_Prog._0_1_,Ptr_Prog._1_1_) + 3) = uVar4;
  return;
}



/* ========================================================================
 * Prog_DriveMatrixAndDispatch   @ CODE:101d
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Prog_DriveMatrixAndDispatch - the programming mode, once per main-loop pass.
     XDATA[0x0010] = the programme being edited, 1..4
     XDATA[0x0011] = which parameter, and it selects the matrix ROW:
        1 -> ON time   : show prog[0:1], IRAM[0x47] = prog          (row 1)
                         Prog_EditOnTime, which then sets step = 0
        0 -> OFF time  : show prog[2:3], IRAM[0x47] = prog + 4      (row 2)
                         Prog_EditOffTime
        2 -> fragrance : show prog[4] as screen 9 ('P I') or 10 ('P 0'),
                         IRAM[0x48] = prog                          (row 3)
                         Prog_EditFragrance, which advances to the next
                         programme and sets step = 1
   The '+ 4' at 0x1076 is what moves the OFF-time indicator into the upper
   nibble of XDATA[0x20], i.e. into row 2 of the matrix.
   At 0x10A6 both indices are cleared on alternate halves of the ~1 Hz flag
   0x08, so the selected LED BLINKS - the manual's 'obere LED im Dampfprogramm
   1 blinkt', then middle, then bottom.
   
   XDATA[0x0018:0x0019] = Prog_TimeFloor, the earliest time the value being
   edited is allowed to take.  It is what makes overlapping programmes impossible:
      Key_Automatik_EnterProgramming  floor = 0            (0x09C1)
      Prog_EditOnTime, '#'            floor = this ON time (0x0D74)
      Prog_EditOffTime, every pass    OFF time clamped up to floor (0x0F80)
      Prog_EditFragrance, '#'         floor = this OFF time, then next programme
      Prog_EditOnTime, every pass     ON time clamped up to floor (0x0E4E)
   Each editor also snaps the value to the floor if it reaches 0x05A0 = 1440
   minutes, so times cannot wrap past midnight. */

void Prog_DriveMatrixAndDispatch(void)

{
  char cVar1;
  xdata_ptr puVar2;
  
  Led_Automatik = Tick_1Hz_Blink & 1;
  LedMatrixIdx_Row3 = 0;
  Led_Duft = 0;
  Led_Hand = 0;
  LedMatrixIdx_Row1or2 = '\0';
  ScreenNum = ScreenNum_ClockBlink;
  Led_Raute = RauteLedFlashTimer != '\0';
  if ((bool)Led_Raute) {
    RauteLedFlashTimer = RauteLedFlashTimer + -1;
  }
  cVar1 = Prog_EditStep;
  if (cVar1 == '\0') {
    DispValue._0_1_ = Ptr_Prog[2];
    DispValue._1_1_ = Ptr_Prog[3];
    cVar1 = Prog_EditIndex;
    LedMatrixIdx_Row1or2 = cVar1 + '\x04';
    Prog_EditOffTime();
    puVar2 = Ptr_Prog;
  }
  else if (cVar1 == '\x02') {
    cVar1 = *(char *)CONCAT11(Ptr_Prog._0_1_ - (((0xfb < (byte)Ptr_Prog) << 7) >> 7),
                              (byte)Ptr_Prog + 4);
    if (cVar1 == '\x01') {
      ScreenNum = ScreenNum_ProgFragranceOn;
    }
    else if (cVar1 == '\0') {
      ScreenNum = ScreenNum_ProgFragranceOff;
    }
    Led_Duft = Tick_1Hz_Blink & 1;
    LedMatrixIdx_Row3 = Prog_EditIndex;
    Prog_EditFragrance();
    puVar2 = Ptr_Prog;
  }
  else {
    puVar2 = Ptr_Prog;
    if (cVar1 == '\x01') {
      DispValue._0_1_ = *Ptr_Prog;
      DispValue._1_1_ = Ptr_Prog[1];
      LedMatrixIdx_Row1or2 = Prog_EditIndex;
      Prog_EditOnTime();
      puVar2 = Ptr_Prog;
    }
  }
  Ptr_Prog._0_1_ = (char)((ushort)puVar2 >> 8);
  Ptr_Prog._1_1_ = (byte)puVar2;
  if ((char)((Tick_1Hz_Blink & 1 ^ 1) << 7) < '\0') {
    LedMatrixIdx_Row1or2 = '\0';
    LedMatrixIdx_Row3 = 0;
  }
  return;
}



/* ========================================================================
 * Error_DisplayAndAck   @ CODE:10b1
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Error_DisplayAndAck - UI state 0xFF, the fault screen.
   Puts the error code IRAM[0x45] into the display value and selects screen 5,
   which renders it as 'F' plus two digits.  A press of '#' (0x3A == 0x80 with
   the 0x39 edge bit) clears IRAM[0x45] and returns to UI state 1. */

void Error_DisplayAndAck(void)

{
  DispValue._0_1_ = 0;
  DispValue._1_1_ = ErrorCode;
  ScreenNum = ScreenNum_Fault;
  if (((char)Keys == -0x80) && (Keys._0_1_ == -0x80)) {
    ErrorCode = 0;
    UiState = UiState_Normal;
    RauteLedFlashTimer = 0x28;
  }
  return;
}



/* ========================================================================
 * NVRAM_LoadFactoryDefaults   @ CODE:10ce
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* NVRAM_LoadFactoryDefaults - rewrite the TimeKeeper contents.
       0x07A0 + 5n (n = 0..3)  programme n zeroed, fragrance byte = 1
       0x07F0:F1 = 0x01E0 = 480  ->  setpoint 48.0 C (the documented default)
       0x07C0:C1 = 0x0032 =  50  ->  fragrance dose 50 (documented default)
   Then runs the M48T02 write sequence: control 0x80 (WRITE), clear the ST bit
   in the seconds register to start the oscillator, zero the calendar, clear
   control.  Spread over 120 passes via the counter IRAM[0x11].
   This is what runs after error F:06, 'Programmierdaten verlorengegangen'. */

void NVRAM_LoadFactoryDefaults(void)

{
  bool bVar1;
  char borrow;
  byte slotIndex;
  
  Ptr_Prog._0_1_ = '\a';
  Ptr_Prog._1_1_ = 0xa0;
  Ptr_Setpoint._0_1_ = 7;
  Ptr_Setpoint._1_1_ = 0xf0;
  Ptr_AutoMode._0_1_ = 7;
  Ptr_AutoMode._1_1_ = 0x90;
  Ptr_Nvram0791._0_1_ = 7;
  Ptr_Nvram0791._1_1_ = 0x91;
  Ptr_FragAmount._0_1_ = 7;
  Ptr_FragAmount._1_1_ = 0xc0;
  Ptr_RtcCtl._0_1_ = 7;
  Ptr_RtcCtl._1_1_ = 0xf8;
  Ptr_RtcSec._0_1_ = 7;
  Ptr_RtcSec._1_1_ = 0xf9;
  Ptr_RtcMin._0_1_ = 7;
  Ptr_RtcMin._1_1_ = 0xfa;
  Ptr_RtcHour._0_1_ = 7;
  Ptr_RtcHour._1_1_ = 0xfb;
  Ptr_RtcDay._0_1_ = 7;
  Ptr_RtcDay._1_1_ = 0xfc;
  Ptr_RtcDate._0_1_ = 7;
  Ptr_RtcDate._1_1_ = 0xfd;
  Ptr_RtcMonth._0_1_ = 7;
  Ptr_RtcMonth._1_1_ = 0xfe;
  Ptr_RtcYear._0_1_ = 7;
  Ptr_RtcYear._1_1_ = 0xff;
  ScreenNum = ScreenNum_Dashes;
  LedMatrixIdx_Row1or2 = 0;
  LedMatrixIdx_Row3 = 0;
  borrow = '\x01';
  do {
    *(undefined1 *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) = 0;
    ((undefined1 *)CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog))[1] = 0;
    *(undefined1 *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 2) = 0;
    *(undefined1 *)(CONCAT11(Ptr_Prog._0_1_,(byte)Ptr_Prog) + 3) = 0;
    *(undefined1 *)
     CONCAT11(Ptr_Prog._0_1_ - (((0xfb < (byte)Ptr_Prog) << 7) >> 7),(byte)Ptr_Prog + 4) = 1;
    bVar1 = 0xfa < (byte)Ptr_Prog;
    Ptr_Prog._1_1_ = (byte)Ptr_Prog + 5;
    Ptr_Prog._0_1_ = Ptr_Prog._0_1_ - ((bVar1 << 7) >> 7);
    borrow = borrow + '\x01';
  } while (borrow != '\x05');
  Nvram_Setpoint._0_1_ = 1;
  Nvram_Setpoint._1_1_ = 0xe0;
  Nvram_FragranceAmount._0_1_ = 0;
  Nvram_FragranceAmount._1_1_ = 0x32;
  if (Defaults_StepCount == '\0') {
    Rtc_Control = 0x80;
    slotIndex = Rtc_Seconds;
    Rtc_Seconds = slotIndex & 0x7f;
    slotIndex = Rtc_Hours;
    Rtc_Hours = slotIndex | 0x80;
    Rtc_Control = 0;
  }
  Defaults_StepCount = Defaults_StepCount + 1;
  if (120 < Defaults_StepCount) {
    Rtc_Control = 0x80;
    Rtc_Seconds = 0;
    Rtc_Minutes = 0;
    Rtc_Hours = 0;
    Rtc_Day = 0;
    Rtc_Date = 0;
    Rtc_Month = 0;
    Rtc_Year = 0;
    Rtc_Control = 0;
    Defaults_StepCount = 0;
    UiState = Nvram_ValidFlag;
    Nvram_ValidFlag = UiState_Normal;
  }
  return;
}



/* ========================================================================
 * Ui_Dispatch   @ CODE:11f0
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Ui_Dispatch - the whole user interface, once per main-loop pass.
   
   FIRST LINE: if flag 0x17 is set - that is, debounced P3.4 is LOW - control
   goes to Service_MenuStateMachine instead of the normal UI.  P3.4 is
   therefore the Normal / Service selection. NOTE: that is jumper S101 on the
   base board, NOT a conductor in the panel cable - an earlier revision of
   this comment wrongly called it wire 13, green.  The same flag gates
   Out_DirectFromFlags, which drives each relay straight from its key flag.
   
   Otherwise it switches on the UI state IRAM[0x58], typed as the enum
   UiState. It never takes the value 0: the only computed write, at
   CODE:11ea, copies Nvram_ValidFlag, which only ever holds 1 or 0xFF.
       1    normal display - runs the whole handler chain:
            0x0515, Auto_EvaluateSchedule, Key_Abluft_AndFanRunOn,
            Key_Licht_AndLightTimeout, FragrancePump_DoseTimer,
            Option_HashKeyTogglesP4_2, Key_TopLevelMenu,
            Panel_BuildIndicatorFlags
       2    Clock_Edit            (set by the Uhrzeit key)
       3    Setpoint_Edit         (set by Setpoint_BeginEdit, Temperatur key)
       4    Prog_DriveMatrixAndDispatch  (set by the Automatik key)
       5    0x07B2
       6    Key_Duft              (set by the Duft key)
       7    NVRAM_LoadFactoryDefaults  (set on error F:06, and by the 0x8C combo)
       0xFF 0x10B1               (set on error F:03) */

void Ui_Dispatch(void)

{
  if (In_ServiceModeSelected != '\0') {
    Service_MenuStateMachine();
    return;
  }
  ToggleHelper_Result = 0;
  ToggleHelper_CountA = 0;
  ToggleHelper_CountB = 0;
  ServiceMenuIndex = '\0';
  if (UiState == UiState_ErrorDisplay) {
    Error_DisplayAndAck();
    return;
  }
  switch(UiState) {
  case UiState_Normal:
    Key_Automatik_ShortPress();
    Auto_EvaluateSchedule();
    Key_Abluft_AndFanRunOn();
    Key_Licht_AndLightTimeout();
    FragrancePump_DoseTimer();
    Option_HashKeyTogglesP4_2();
    Key_TopLevelMenu();
    Panel_BuildIndicatorFlags();
    return;
  case UiState_ClockEdit:
    Clock_Edit();
    return;
  case UiState_SetpointEdit:
    Setpoint_Edit();
    return;
  case UiState_ProgrammeEdit:
    Prog_DriveMatrixAndDispatch();
    return;
  case UiState_FragranceAmount:
    Fragrance_AmountEdit();
    return;
  case UiState_DuftScreen:
    Key_Duft();
    return;
  case UiState_LoadingDefaults:
    NVRAM_LoadFactoryDefaults();
  }
  return;
}



/* ========================================================================
 * Disp_ShowDashes   @ CODE:125d
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Disp_ShowDashes(void)

{
  Disp_Digit[0] = 0xc0;
  Disp_Digit[1] = 0xc0;
  Disp_Digit[2] = '@';
  Disp_Digit[3] = '@';
  return;
}



/* ========================================================================
 * Disp_RenderClock_HHMM   @ CODE:126c
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Disp_RenderClock_HHMM - render IRAM[0x35:0x36] (minutes since midnight)
   as HH:MM.  Successive division by 600, 60, 10, remainder; each digit is
   looked up in SevenSegFont.  Digits 0 and 1 additionally get bit 7 set,
   which lights the two colon LEDs. */

void Disp_RenderClock_HHMM(void)

{
  bool bVar1;
  byte bVar2;
  ushort uVar3;
  short sVar4;
  
  uVar3 = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),600);
  Disp_Digit[0] = SevenSegFont[BANK0_R7] | 0x80;
  sVar4 = Keil_Mul16(uVar3 & 0xff,600);
  bVar1 = (byte)DispValue < (byte)sVar4;
  DispValue._1_1_ = (byte)DispValue - (byte)sVar4;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)sVar4 >> 8) - ((bVar1 << 7) >> 7));
  Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),0x3c);
  Disp_Digit[1] = SevenSegFont[BANK0_R7] | 0x80;
  bVar2 = (byte)((ushort)BANK0_R7 * 0x3c);
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)BANK0_R7 * 0x3c >> 8) - ((bVar1 << 7) >> 7));
  uVar3 = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),10);
  Disp_Digit[2] = SevenSegFont[BANK0_R7];
  sVar4 = (uVar3 & 0xff) * 10;
  bVar2 = (byte)sVar4;
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)sVar4 >> 8) - ((bVar1 << 7) >> 7));
  Disp_Digit[3] = SevenSegFont[(byte)DispValue];
  return;
}



/* ========================================================================
 * Disp_RenderTemperature   @ CODE:12f6
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Disp_RenderTemperature - render IRAM[0x35:0x36] (units of 0.1 C) as NN.N
   followed by the degree sign.  Division by 100 then 10 then remainder;
   digit 1 gets bit 7 set = the decimal point, and digit 3 is the literal
   segment pattern 0x63 (a+b+f+g), the degree symbol.
   So 48.0 C shows as '48.0' with the degree sign in the fourth position.
   
   Confirmed against a photo of the running panel: it shows '30.0' followed by
   the degree sign, i.e. two digits, the decimal point on digit 1, one decimal,
   and the literal 0x63 segment pattern in digit 3. */

void Disp_RenderTemperature(void)

{
  bool bVar1;
  ushort tensDigit;
  byte scaledDigit;
  short tensProduct;
  
  Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),100);
  Disp_Digit[0] = SevenSegFont[BANK0_R7];
  scaledDigit = (byte)((ushort)BANK0_R7 * 100);
  bVar1 = (byte)DispValue < scaledDigit;
  DispValue._1_1_ = (byte)DispValue - scaledDigit;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)BANK0_R7 * 100 >> 8) - ((bVar1 << 7) >> 7));
  tensDigit = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),10);
  Disp_Digit[1] = SevenSegFont[BANK0_R7] | 0x80;
  tensProduct = (tensDigit & 0xff) * 10;
  scaledDigit = (byte)tensProduct;
  bVar1 = (byte)DispValue < scaledDigit;
  DispValue._1_1_ = (byte)DispValue - scaledDigit;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)tensProduct >> 8) - ((bVar1 << 7) >> 7));
  Disp_Digit[2] = SevenSegFont[(byte)DispValue];
  Disp_Digit[3] = 'c';
  return;
}



/* ========================================================================
 * Disp_RenderNibbles   @ CODE:1358
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Disp_RenderNibbles - render IRAM[0x35:0x36] as four nibbles through
   SevenSegFont (so the value is treated as packed BCD / hex).
   The fault screen calls this and then overwrites digits 0 and 1 with '-'
   and 'F', leaving the low two nibbles visible - that is how F:03, F:05 and
   F:06 reach the display, from the error code in IRAM[0x45]. */

void Disp_RenderNibbles(void)

{
  bool bVar1;
  byte nibble;
  
  Disp_Digit[0] = SevenSegFont[DispValue._0_1_ >> 4];
  Disp_Digit[1] = SevenSegFont[DispValue._0_1_ + (DispValue._0_1_ >> 4) * -0x10];
  Disp_Digit[2] = SevenSegFont[(byte)DispValue >> 4];
  nibble = (byte)((ushort)BANK0_R5 * 0x10);
  bVar1 = (byte)DispValue < nibble;
  DispValue._1_1_ = (byte)DispValue - nibble;
  DispValue._0_1_ = -((char)((ushort)BANK0_R5 * 0x10 >> 8) - ((bVar1 << 7) >> 7));
  Disp_Digit[3] = SevenSegFont[(byte)DispValue];
  return;
}



/* ========================================================================
 * Disp_Render4Digit   @ CODE:13c3
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Disp_Render4Digit(void)

{
  bool bVar1;
  byte bVar2;
  ushort uVar3;
  short sVar4;
  
  uVar3 = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),1000);
  Disp_Digit[0] = SevenSegFont[BANK0_R7];
  sVar4 = Keil_Mul16(uVar3 & 0xff,1000);
  bVar1 = (byte)DispValue < (byte)sVar4;
  DispValue._1_1_ = (byte)DispValue - (byte)sVar4;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)sVar4 >> 8) - ((bVar1 << 7) >> 7));
  Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),100);
  Disp_Digit[1] = SevenSegFont[BANK0_R7];
  bVar2 = (byte)((ushort)BANK0_R7 * 100);
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)BANK0_R7 * 100 >> 8) - ((bVar1 << 7) >> 7));
  uVar3 = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),10);
  Disp_Digit[2] = SevenSegFont[BANK0_R7];
  sVar4 = (uVar3 & 0xff) * 10;
  bVar2 = (byte)sVar4;
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)sVar4 >> 8) - ((bVar1 << 7) >> 7));
  Disp_Digit[3] = SevenSegFont[(byte)DispValue];
  return;
}



/* ========================================================================
 * Disp_Render4Digit_BlankLeading   @ CODE:1449
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Disp_Render4Digit_BlankLeading(void)

{
  bool bVar1;
  byte bVar2;
  ushort uVar3;
  short digitProduct;
  short sVar4;
  undefined1 *puVar5;
  
  uVar3 = Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),1000);
  sVar4 = 0x1c;
  Disp_Digit[0] = '\0';
  digitProduct = Keil_Mul16(uVar3 & 0xff,1000);
  bVar1 = (byte)DispValue < (byte)digitProduct;
  DispValue._1_1_ = (byte)DispValue - (byte)digitProduct;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)digitProduct >> 8) - ((bVar1 << 7) >> 7));
  Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),100);
  puVar5 = (undefined1 *)(sVar4 + 1);
  *puVar5 = 0;
  bVar2 = (byte)((ushort)BANK0_R7 * 100);
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)BANK0_R7 * 100 >> 8) - ((bVar1 << 7) >> 7));
  Keil_UDiv16(CONCAT11(DispValue._0_1_,(byte)DispValue),10);
  if (BANK0_R7 == 0) {
    puVar5[1] = 0;
  }
  else {
    Disp_Digit[2] = SevenSegFont[BANK0_R7];
  }
  bVar2 = (byte)((ushort)BANK0_R7 * 10);
  bVar1 = (byte)DispValue < bVar2;
  DispValue._1_1_ = (byte)DispValue - bVar2;
  DispValue._0_1_ = DispValue._0_1_ - ((char)((ushort)BANK0_R7 * 10 >> 8) - ((bVar1 << 7) >> 7));
  Disp_Digit[3] = SevenSegFont[(byte)DispValue];
  return;
}



/* ========================================================================
 * Panel_WriteDisplay_SAA1064   @ CODE:14cc
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_WriteDisplay_SAA1064 - refresh the 4-digit LED display.
   I2C write to slave 0x38 (SAA1064):
       0x00   instruction byte, select control register
       0x47   control: dynamic 4-digit mode, both digit pairs on, 12 mA
       XDATA[0x1C] XDATA[0x1D] XDATA[0x1E] XDATA[0x1F]   the 4 digits,
              already in segment form (bit 7 = decimal point / colon) */

void Panel_WriteDisplay_SAA1064(void)

{
  byte bVar1;
  
  I2C_Start_SendAddr(0x38,0);
  I2C_WriteByte_GetAck(0);
  I2C_WriteByte_GetAck(0x47);
  bVar1 = Disp_Digit[0];
  I2C_WriteByte_GetAck(bVar1);
  bVar1 = Disp_Digit[1];
  I2C_WriteByte_GetAck(bVar1);
  bVar1 = Disp_Digit[2];
  I2C_WriteByte_GetAck(bVar1);
  bVar1 = Disp_Digit[3];
  I2C_WriteByte_GetAck(bVar1);
  I2C_Stop();
  return;
}



/* ========================================================================
 * Panel_PackLeds   @ CODE:1501
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_PackLeds - build the three LED bytes from the indicator flags.
   
   The programme indicators are a 4 x 3 LED MATRIX: columns 1..4 are the four
   steam programmes, and the three rows are
       row 1  steam ON time
       row 2  steam OFF time
       row 3  fragrance for that programme
   Rows 1 and 2 live in XDATA[0x20] (slave 0x22), row 3 in the upper nibble of
   XDATA[0x21] (slave 0x21):
   
                      prog1   prog2   prog3   prog4
       row 1  ON      0x20.0  0x20.1  0x20.2  0x20.3
       row 2  OFF     0x20.4  0x20.5  0x20.6  0x20.7
       row 3  Duft    0x21.4  0x21.5  0x21.6  0x21.7
   
   Both bytes are produced by indexing LedBitTable (a 1-of-N decoder):
       XDATA[0x20] = LedBitTable[IRAM[0x47]]
                     index 1..4 = row 1 prog 1..4
                     index 5..8 = row 2 prog 1..4   (see the ADD A,#4 at 0x1076)
       XDATA[0x21] = (LedBitTable[IRAM[0x48]] & 0x0F) << 4
                     index 1..4 = row 3 prog 1..4
       index 9 gives 0xFF, used by the service menu to light everything
   
   The remaining bits are the function LEDs:
       XDATA[0x21] bit 3 = flag 0x01  Hand / manual
       XDATA[0x21] bit 2 = flag 0x09  Automatik
       XDATA[0x21] bits 1:0 FORCED TO ZERO - they are the two key inputs
       XDATA[0x22] bit 0 = flag 0x07     bit 1 = flag 0x0F
       XDATA[0x22] bit 2 = flag 0x26 Licht   bit 3 = flag 0x0D Duft
       XDATA[0x22] bit 5 = flag 0x1F         bit 6 = flag 0x0C
   All three bytes are inverted by Panel_WriteLeds_PCF8574; LEDs are active low.
   
   Full panel inventory, matching the section 13.1 figure exactly:
       slave 0x22  8 LEDs   programme matrix rows I (bits 0-3) and 0 (bits 4-7)
       slave 0x21  6 LEDs   matrix row rose (bits 4-7), Hand (3), Automatik (2)
                            + 2 KEY inputs on bits 1:0
       slave 0x23  6 LEDs   Temperatur, Uhrzeit, Licht, Duft, Abluft, Raute
                            on bits 0,1,2,3,5,6 - bits 4 and 7 are UNUSED
       slave 0x20  8 KEY inputs
     = 20 LEDs (12 matrix + 8 function) and 10 keys, which is what the panel has.
   The matrix row labels printed on the panel are I for the steam ON time, 0 for
   the steam OFF time and a rose for fragrance, matching manual 13.4.4 to 13.4.6.
   Two spare LED outputs remain on slave 0x23. */

void Panel_PackLeds(void)

{
  byte ledBits;
  
  LedByte_Slave22 = LedBitTable[LedMatrixIdx_Row1or2];
  LedByte_Slave21 = LedBitTable[LedMatrixIdx_Row3] << 4;
  if (Led_Hand != '\0') {
    ledBits = LedByte_Slave21;
    LedByte_Slave21 = ledBits | 8;
  }
  if (Led_Automatik != '\0') {
    ledBits = LedByte_Slave21;
    LedByte_Slave21 = ledBits | 4;
  }
  ledBits = LedByte_Slave21;
  LedByte_Slave21 = ledBits & 0xfc;
  LedByte_Slave23 = 0;
  if (Led_Temperatur != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 1;
  }
  if (Led_Uhrzeit != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 2;
  }
  if (Led_Licht != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 4;
  }
  if (Led_Duft != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 8;
  }
  if (Led_Abluft != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 0x20;
  }
  if (Led_Raute != '\0') {
    ledBits = LedByte_Slave23;
    LedByte_Slave23 = ledBits | 0x40;
  }
  return;
}



/* ========================================================================
 * Panel_WriteLeds_PCF8574   @ CODE:156f
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_WriteLeds_PCF8574 - refresh the panel indicator LEDs.
   Four separate I2C transactions, each address + one byte:
       slave 0x20 <- 0xFF               (all pins released: it is key input)
       slave 0x22 <- NOT XDATA[0x20]    LED group 1  (active low)
       slave 0x21 <- NOT XDATA[0x21]    LED group 2 + 2 key inputs
       slave 0x23 <- NOT XDATA[0x22]    LED group 3 */

void Panel_WriteLeds_PCF8574(void)

{
  byte ledBits;
  
  I2C_Start_SendAddr(0x20,0);
  I2C_WriteByte_GetAck(0xff);
  I2C_Stop();
  I2C_Start_SendAddr(0x22,0);
  ledBits = LedByte_Slave22;
  I2C_WriteByte_GetAck(~ledBits);
  I2C_Stop();
  I2C_Start_SendAddr(0x21,0);
  ledBits = LedByte_Slave21;
  I2C_WriteByte_GetAck(~ledBits);
  I2C_Stop();
  I2C_Start_SendAddr(0x23,0);
  ledBits = LedByte_Slave23;
  I2C_WriteByte_GetAck(~ledBits);
  I2C_Stop();
  return;
}



/* ========================================================================
 * Panel_ReadKeys_PCF8574   @ CODE:15b8
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_ReadKeys_PCF8574 - scan the panel keyboard.
       read slave 0x21 -> 2 key bits (A & 0x03) -> IRAM[0x39]
       read slave 0x20 -> 8 key bits            -> IRAM[0x3A]
   Both inverted on read, so a pressed key reads as 1.  A value is accepted
   only after two identical scans and only if nothing NACKed.  IRAM[0x5B:0x5C]
   counts how long the key stays down (auto-repeat / long press).
   IRAM[0x39] bit 7 is set on the scan where the key state CHANGED, so the
   firmware tests 0x39 == 0x80 for 'just pressed' and 0x00 for 'still held'.
   
   COMPLETE KEY MAP, all confirmed from the code:
     slave 0x20 bit 0  0x01  Temperatur   -> 0x0996 Setpoint_BeginEdit
     slave 0x20 bit 1  0x02  Uhrzeit      -> clock set; 0x0AD5 reads the RTC
     slave 0x20 bit 2  0x04  LEFT arrow   -> INCREASE (+5) / hours
     slave 0x20 bit 3  0x08  RIGHT arrow  -> DECREASE (-5) / minutes
     slave 0x20 bit 4  0x10  Licht        -> 0x078D  CPL flag 0x0A
     slave 0x20 bit 5  0x20  Duft         -> 0x0790 / 0x1008
     slave 0x20 bit 6  0x40  Abluft       -> 0x06A1  toggles flag 0x02 (P4.5)
     slave 0x20 bit 7  0x80  Raute '#'    -> confirm, and advances IRAM[0x2B]
     slave 0x21 bit 0  0x01  Automatik    -> 0x09B2, enters programming mode
     slave 0x21 bit 1  0x02  Hand         -> 0x067A tests IRAM[0x39] == 0x82
                                             (edge | bit1) and toggles flag 0x05
     combination       0x8C  '#' + both arrows, held ~80 scans = service reset
   
   Arrow direction is confirmed twice: Setpoint_Edit maps 0x04 to +5 and 0x08
   to -5, and Clock_Edit maps 0x04 to hours and 0x08 to minutes - matching the
   manual's 'linke Pfeil-Taste eine hoehere ... rechte eine niedrigere'.
   
   KeyHoldCount is incremented while the debounced key state is UNCHANGED, so it
   doubles as an idle timer when nothing is pressed. It saturates at 0xFFFF
   (the clamp at 0x1636). The thresholds used against it, all at 25 ms/pass:
       0x0028 =   40 =  1 s   fast-repeat onset      (Key_FastRepeatTick)
       0x0050 =   80 =  2 s   Automatik long-press   (Key_Automatik_ShortPress)
                              and the 0x8C service combination (0x22D2)
       0x00C8 =  200 =  5 s   fragrance auto-save    (Fragrance_AmountEdit)
       0x0258 =  600 = 15 s   clock / setpoint edit timeout
   All four match figures stated in the operating manual.
   
   PANEL LAYOUT (Bedientableau, Artikel-Nr. 136054), from the figure in manual
   section 13.1.  Every key LED sits at the upper LEFT of its key.
   
         [steam icon]                    1   2   3   4
         (Automatik) (Hand)          I   O   O   O   O
                                     0   O   O   O   O
                                     @   O   O   O   O     @ = rose
                    [ 8 8 : 8 8 ]
         (Temperatur) (Uhrzeit) (up) (down)
         (Licht) (Duft)
         (Abluft) (Raute)
   
   THE KEY BITS ARE IN PHYSICAL READING ORDER, left to right, top to bottom:
       slave 0x20  bit 0  Temperatur      bit 4  Licht
                   bit 1  Uhrzeit         bit 5  Duft
                   bit 2  UP arrow        bit 6  Abluft
                   bit 3  DOWN arrow      bit 7  Raute
       slave 0x21  bit 0  Automatik       bit 1  Hand
   Each of those was derived independently from the code; that they come out in
   panel order is a strong mutual check.
   
   Note the printed keys are UP and DOWN arrows.  The manual's wording 'linke
   Pfeil-Taste' / 'rechte Pfeil-Taste' refers to their left/right POSITIONS:
   the left one is UP = increase, the right one is DOWN = decrease.
   The two arrow keys are the only ones with NO LED, which is exactly why there
   are eight function-LED flags and not ten. */

void Panel_ReadKeys_PCF8574(void)

{
  Keys._0_1_ = Keys._0_1_ & 0x7f;
  KeysPrev._0_1_ = KeysStable._0_1_;
  KeysPrev._1_1_ = (byte)KeysStable;
  Scratch_Bool = 0;
  I2C_Start_SendAddr(0x21,1);
  I2C_SendNackOrBit = 1;
  I2C_ReadByte();
  I2C_Stop();
  KeysNew_S21 = ~I2C_RxByte & 3;
  KeysNew_S20 = 0;
  Scratch_Bool = Panel_I2C_AckBit != '\0' | Scratch_Bool & 1;
  I2C_Start_SendAddr(0x20,1);
  I2C_SendNackOrBit = 1;
  I2C_ReadByte();
  I2C_Stop();
  KeysNew_S20 = KeysNew_S20 | ~I2C_RxByte;
  Scratch_Bool = Panel_I2C_AckBit != '\0' | Scratch_Bool & 1;
  if ((char)((Scratch_Bool ^ 1) << 7) < '\0') {
    KeysStable._0_1_ = KeysNew_S21;
    KeysStable._1_1_ = KeysNew_S20;
  }
  if ((((char)((Scratch_Bool ^ 1) << 7) < '\0') && ((byte)KeysStable == (byte)KeysPrev)) &&
     (KeysStable._0_1_ == KeysPrev._0_1_)) {
    if (((byte)KeysStable == (byte)Keys) && (KeysStable._0_1_ == Keys._0_1_)) {
      if (KeyHoldCount._0_1_ < 0xffU - ((((char)KeyHoldCount != -1) << 7) >> 7)) {
        KeyHoldCount._1_1_ = (char)KeyHoldCount + '\x01';
        if ((char)KeyHoldCount == '\0') {
          KeyHoldCount._0_1_ = KeyHoldCount._0_1_ + 1;
        }
        return;
      }
    }
    else {
      KeyHoldCount._0_1_ = 0;
      KeyHoldCount._1_1_ = 0;
      Keys._0_1_ = KeysStable._0_1_ | 0x80;
      Keys._1_1_ = (byte)KeysStable;
    }
  }
  return;
}



/* ========================================================================
 * Panel_Update   @ CODE:1658
 */

/* WARNING: Removing unreachable block (CODE,0x172f) */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_Update - runs once per main-loop pass, called from 0x1FE8.
   Switches on the screen number IRAM[0x5D] (0..11), fills the four SAA1064
   digit bytes XDATA[0x1C..0x1F], then writes display, LEDs and key port:
       0  Disp_ShowDashes                 '-- --'
       1  Disp_RenderClock_HHMM           clock, steady colon
       2  Disp_RenderClock_HHMM           clock, colon blinks with flag 0x08
       3  Disp_RenderTemperature          'NN.N' + degree sign
       4  Disp_RenderTemperature          same, blinking (setpoint edit)
       5  Disp_RenderNibbles, then digit0 = '-', digit1 = 'F'  -> the F:xx
          fault display; blanked completely on the other half of the blink
       6  Disp_RenderNibbles
       7  Disp_RenderNibbles, digit0 = 'U', colon on digit1
       8  Disp_Render4Digit, colon on digits 0 and 1
       9  literal  00 73 00 06  = 'P' .. 'I'   fragrance ON for this programme
      10  literal  00 73 00 3F  = 'P' .. '0'   fragrance OFF for this programme
      11  Disp_Render4Digit_BlankLeading, blinking
   At 0x172C, if flag 0x2A is set the DP bit is stripped from digits 0 and 1 -
   that is how the colon is made to blink.  Flag 0x2A is loaded from the ~1 Hz
   flag 0x08 by the screens that blink.
   Finally: Panel_WriteDisplay_SAA1064, Panel_PackLeds, Panel_WriteLeds_PCF8574. */

void Panel_Update(void)

{
  Blink_ColonOff = 0;
  if (ScreenNum < ScreenNum_COUNT) {
                    /* WARNING: Could not recover jumptable at 0x166a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*(code *)((ushort)(ScreenNum * 3) + 0x166b))();
    return;
  }
  Panel_WriteDisplay_SAA1064();
  Panel_PackLeds();
  Panel_WriteLeds_PCF8574();
  return;
}



/* ========================================================================
 * I2C_BitDelay   @ CODE:178f
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void I2C_BitDelay(void)

{
  byte bVar1;
  
  bVar1 = 0;
  do {
    bVar1 = bVar1 + 1;
  } while ((bVar1 < 3) << 7 < '\0');
  return;
}



/* ========================================================================
 * I2C_SetSDA   @ CODE:1799
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* I2C_SetSDA - drive the bit-banged I2C data line.
   CY = NOT bit 0x33; written to P1.7 AND P1.5 (two SDA lines, inverted).
   SDA is read back on P1.3. */

void I2C_SetSDA(void)

{
  byte bVar1;
  
  bVar1 = Panel_I2C_BitValue & 1 ^ 1;
  P1_7 = bVar1;
  P1_5 = bVar1;
  return;
}



/* ========================================================================
 * I2C_ReadByte   @ CODE:17a1
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* I2C_ReadByte - clock in 8 bits, sampling SDA on P1.3 into IRAM[0x32]
   (IRAM[0x2F] is shifted in parallel but never sampled).
   Bit 0x31 selects the ACK (0) / NACK (1) driven back to the slave. */

void I2C_ReadByte(void)

{
  char cVar1;
  char cVar2;
  
  I2C_ShiftScratch = '\0';
  I2C_RxByte = '\0';
  cVar2 = '\0';
  do {
    Panel_I2C_BitValue = 0;
    I2C_SetSCL();
    Panel_I2C_BitValue = 1;
    I2C_SetSCL();
    I2C_ShiftScratch = I2C_ShiftScratch * '\x02';
    I2C_RxByte = I2C_RxByte * '\x02';
    cVar1 = P1_3;
    if (cVar1 != '\0') {
      I2C_RxByte = I2C_RxByte + '\x01';
    }
    cVar2 = cVar2 + '\x01';
  } while (cVar2 != '\b');
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  Panel_I2C_BitValue = I2C_SendNackOrBit & 1;
  I2C_SetSDA();
  Panel_I2C_BitValue = 1;
  I2C_SetSCL();
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  Panel_I2C_BitValue = 1;
  I2C_SetSDA();
  return;
}



/* ========================================================================
 * I2C_WriteBit   @ CODE:17e2
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void I2C_WriteBit(void)

{
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  Panel_I2C_BitValue = Eep_BitValue & 1;
  I2C_SetSDA();
  Panel_I2C_BitValue = 1;
  I2C_SetSCL();
  return;
}



/* ========================================================================
 * I2C_WriteByte_GetAck   @ CODE:17f4
 */

/* WARNING: Unknown calling convention */
/* I2C_WriteByte_GetAck - shift out IRAM[0x07] MSB first via I2C_WriteBit,
   then release SDA, pulse SCL and latch the slave's ACK from P1.3
   into IRAM[0x5A] (0 = ACK).
   
   The slave's ACK is left in IRAM[0x5A] (Panel_I2C_AckBit), 0 = ACK. */

void I2C_WriteByte_GetAck(byte value)

{
  byte bVar1;
  char cVar2;
  char cVar3;
  
  cVar2 = '\0';
  cVar3 = BANK0_R7;
  do {
    Eep_BitValue = cVar3 < '\0';
    I2C_WriteBit();
    cVar3 = cVar3 * '\x02';
    I2C_BitDelay();
    cVar2 = cVar2 + '\x01';
  } while (cVar2 != '\b');
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  I2C_BitDelay();
  Panel_I2C_BitValue = 1;
  I2C_SetSDA();
  I2C_BitDelay();
  Panel_I2C_BitValue = 1;
  I2C_SetSCL();
  I2C_BitDelay();
  bVar1 = P1_3;
  Panel_I2C_AckBit = bVar1 & 1;
  I2C_BitDelay();
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  I2C_BitDelay();
  return;
}



/* ========================================================================
 * I2C_Start_SendAddr   @ CODE:183e
 */

/* WARNING: Unknown calling convention */
/* I2C_Start_SendAddr - SDA high, SCL high, SDA low = START condition,
   then sends R7*2 + R5 as the address byte (7-bit address + R/W in R5). */

void I2C_Start_SendAddr(byte slaveAddr,byte readFlag)

{
  Panel_I2C_BitValue = 1;
  I2C_SetSDA();
  Panel_I2C_BitValue = 1;
  I2C_SetSCL();
  Panel_I2C_BitValue = 0;
  I2C_SetSDA();
  I2C_WriteByte_GetAck(slaveAddr * '\x02' + readFlag);
  return;
}



/* ========================================================================
 * I2C_Stop   @ CODE:1857
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* I2C_Stop - SCL low, SDA low, SCL high, SDA high = STOP condition. */

void I2C_Stop(void)

{
  Panel_I2C_BitValue = 0;
  I2C_SetSCL();
  Panel_I2C_BitValue = 0;
  I2C_SetSDA();
  Panel_I2C_BitValue = 1;
  I2C_SetSCL();
  Panel_I2C_BitValue = 1;
  I2C_SetSDA();
  return;
}



/* ========================================================================
 * Input_Debounce_P1_1   @ CODE:186c
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Input_Debounce_P1_1 -> IRAM[0x46], which gates Auto_EvaluateSchedule.
   Terminals 21-22 on the board are labelled 'Muenz': the coin-timer / external
   steam contact of manual section 12.6. */

void Input_Debounce_P1_1(void)

{
  byte sampleBefore;
  byte sampleNow;
  
  sampleBefore = P1_1_Prev;
  P1_1_DebounceState = P1_1_DebounceState & 0xfe;
  P1_1_Last = P1_1_Prev;
  sampleNow = P1;
  P1_1_Prev = ~sampleNow & 2;
  if ((P1_1_Prev == sampleBefore) && (P1_1_Prev != P1_1_DebounceState)) {
    P1_1_DebounceState = P1_1_Prev | 1;
  }
  return;
}



/* ========================================================================
 * Input_Debounce_P3_4   @ CODE:1887
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Input_Debounce_P3_4 -> In_ServiceModeSelected, which switches Ui_Dispatch to
   Service_MenuStateMachine and enables Out_DirectFromFlags.
   The board carries a jumper S101 silkscreened 'Normal' / 'Service' beside the
   terminal strip.  The firmware has exactly one service-mode input and the board
   has exactly one such jumper. */

void Input_Debounce_P3_4(void)

{
  byte sampleBefore;
  byte sampleNow;
  
  sampleBefore = P3_4_Last;
  P3_4_Prev = P3_4_Last;
  sampleNow = P3;
  P3_4_Last = ~sampleNow & 0x10;
  if (P3_4_Last == sampleBefore) {
    In_ServiceModeSelected = P3_4_Last == 0x10;
  }
  return;
}



/* ========================================================================
 * Input_Debounce_P1_0   @ CODE:18a0
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Input_Debounce_P1_0 -> In_P1_0_SafetyChain.
   The board photo labels terminals 23-24 'Wasser', and Heater_Regulate is gated
   by this flag alone with no start-up timer, which is why the manual's 'heater
   comes on after about 10 minutes' is simply fill time.  P1.0 is the WATER LEVEL
   input.
   
   Three further optocouplers (V101, V102, V120, a different type from the
   SFH6106s) isolate exactly three inputs - which matches the three terminal
   pairs Licht, Muenz and Wasser, and therefore P1.2, P1.1 and P1.0. */

void Input_Debounce_P1_0(void)

{
  byte sampleBefore;
  byte sampleNow;
  
  sampleBefore = P1_0_Last;
  P1_0_Prev = P1_0_Last;
  sampleNow = P1;
  P1_0_Last = ~sampleNow & 1;
  if (P1_0_Last == sampleBefore) {
    In_P1_0_SafetyChain = P1_0_Last == 1;
  }
  return;
}



/* ========================================================================
 * Input_Edge_P1_2   @ CODE:18b9
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Input_Edge_P1_2 -> In_ExtLightSwitchToggle, XORed into P4.3 by Out_P4_3_Light.
   Terminals 19-20 on the board are labelled 'Licht'.  The system schematic calls
   these 'externe Wechsel-Schalter', changeover switches, which is exactly why the
   firmware XORs rather than ORs: panel key and wall switch act as a two-way pair. */

void Input_Edge_P1_2(void)

{
  char sampleBefore;
  char sampleNow;
  
  sampleBefore = P1_2_Last;
  P1_2_Prev = P1_2_Last;
  sampleNow = P1_2;
  P1_2_Last = -((sampleNow << 7) >> 7);
  if (In_P1_2_EdgeState != '\0') {
    if ((P1_2_Last == '\0') && (sampleBefore == '\0')) {
      In_ExtLightSwitchToggle = In_ExtLightSwitchToggle ^ 1;
    }
    In_P1_2_EdgeState = '\0';
  }
  if ((P1_2_Last == '\0') && (sampleBefore == '\x01')) {
    In_P1_2_EdgeState = '\x01';
  }
  return;
}



/* ========================================================================
 * Inputs_SampleAll   @ CODE:18db
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Inputs_SampleAll - throttled by main() to run only when the
   XDATA[0x25]/[0x26] counter is zero.  Samples and debounces:
     P1.1 (0x186C)  P1.0 (0x18A0)  P1.2 (0x18B9)  P3.4 (0x1887)
   plus MAYBE_PanelUpdate-side reads (0x15B8) and 0x23E6.
   
   AS INSTALLED (terminal strip X111 on the machine this ROM came from):
     1-2   Pumpe        WIRED brown + black - the fragrance pump IS fitted, so
                        P4.0 and the Duft / per-programme fragrance path is live
     3-10  Anzeige 1+2  EMPTY - the second I2C bus has no consumer in this
                        machine, yet is clocked out regardless
     11-18 Bedienteil   all 8: weiss braun gruen gelb grau rosa blau rot
     19-20 Licht        OPEN - so In_ExtLightSwitchToggle is always 0 and
                        Out_P4_3_Light reduces to Want_Light_Panel. The XOR
                        branch has never been exercised in this machine.
     21-22 Muenz        bridged by a red SHORTING LINK - see below
     23-24 Wasser       wired - P1.0
     25-26 Temperatur   wired - the NTC
   
   THE MUENZ LINK IS WHY THIS MACHINE MAKES STEAM. P1.1 is a level enable, not
   a toggle: with the contact open Input_Debounce_P1_1 never lifts IRAM[0x46]
   off 0, and Auto_EvaluateSchedule opens with
       if (P1_1_DebounceState == 0) SteamDemand = 0;
   so an open Muenz pair forces steam demand to zero every pass, in auto and in
   manual mode alike. Bridging 21-22 is the standard way of commissioning the
   unit without a coin timer. It is also the ideal external steam interface:
   replace the link with a relay contact and closed = normal operation,
   open = steam inhibited upstream of the scheduler, with the whole
   Outputs_UpdateP4 safety scheme left untouched. */

void Inputs_SampleAll(void)

{
  Input_Debounce_P1_1();
  Input_Debounce_P1_0();
  Input_Edge_P1_2();
  Panel_ReadKeys_PCF8574();
  Input_Debounce_P3_4();
  Temp_AcquireAndLinearise();
  return;
}



/* ========================================================================
 * TestMode_LoopbackDetect   @ CODE:18ee
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* TestMode_LoopbackDetect - entry to the production relay test.
   MAYBE_ControlLoop calls Toggle_P3_1 (0x1DCF, 'CPL P3.1') on every pass and
   then this routine samples P3.0.  If P3.0 follows P3.1 - i.e. the two pins
   are strapped together on a test connector - the two counters advance in
   step:
       XDATA[0x2B:0x2C]  counts passes where both pins read high
       XDATA[0x23:0x24]  counts passes where both pins read low
   After 4 of each it sets XDATA[0x25:0x26] = 0x0001, and MAYBE_ControlLoop
   then routes to 0x1964 INSTEAD of the normal control chain.  Eight high
   samples with no matching low samples resets everything.
   So 0x1964 is reached only with a P3.1 -> P3.0 loopback fitted, which
   confirms it as a factory test rather than anything that runs in service. */

void TestMode_LoopbackDetect(void)

{
  byte pinLevel;
  char borrow;
  
  pinLevel = RXD;
  In_P3_0_Loopback = pinLevel & 1;
  borrow = TXD;
  if (((borrow != '\0') && (In_P3_0_Loopback != 0)) &&
     (borrow = Loopback_HighCount._1_1_, Loopback_HighCount._1_1_ = borrow + '\x01',
     borrow + '\x01' == '\0')) {
    borrow = Loopback_HighCount._0_1_;
    Loopback_HighCount._0_1_ = borrow + '\x01';
  }
  borrow = TXD;
  if (((borrow != '\x01') && (In_P3_0_Loopback != 1)) &&
     (borrow = Loopback_LowCount._1_1_, Loopback_LowCount._1_1_ = borrow + '\x01',
     borrow + '\x01' == '\0')) {
    borrow = Loopback_LowCount._0_1_;
    Loopback_LowCount._0_1_ = borrow + '\x01';
  }
  pinLevel = Loopback_HighCount._0_1_;
  if (pinLevel == 0) {
    pinLevel = Loopback_HighCount._1_1_;
    pinLevel = pinLevel ^ 8;
  }
  if (pinLevel == 0) {
    Loopback_HighCount._0_1_ = 0;
    Loopback_HighCount._1_1_ = 0;
    Loopback_LowCount._0_1_ = 0;
    Loopback_LowCount._1_1_ = 0;
    RunMode._0_1_ = 0;
    RunMode._1_1_ = 0;
    FactoryTest_Step._0_1_ = FactoryTest_AllOff;
    FactoryTest_Step._1_1_ = FactoryTest_AllOff >> 8;
  }
  pinLevel = Loopback_LowCount._0_1_;
  if (pinLevel == 0) {
    pinLevel = Loopback_LowCount._1_1_;
    pinLevel = pinLevel ^ 4;
  }
  if (pinLevel == 0) {
    pinLevel = Loopback_HighCount._0_1_;
    if (pinLevel == 0) {
      pinLevel = Loopback_HighCount._1_1_;
      pinLevel = pinLevel ^ 4;
    }
    if (pinLevel == 0) {
      Loopback_HighCount._0_1_ = 0;
      Loopback_HighCount._1_1_ = 0;
      Loopback_LowCount._0_1_ = 0;
      Loopback_LowCount._1_1_ = 0;
      RunMode._0_1_ = 0;
      RunMode._1_1_ = 1;
    }
  }
  return;
}



/* ========================================================================
 * FactoryTest_RelaySequence   @ CODE:1964
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Relay step test.  Reached only from MAYBE_ControlLoop when
   XDATA[0x25:0x26] == 1, which TestMode_LoopbackDetect sets when P3.1 is
   strapped to P3.0.  Indexed by XDATA[0x27:0x28], it walks ten steps; each
   checks a pattern of P1.2/P1.1/P1.0 and energises one relay:
     1 -> P4.6   2 -> P4.5   3 -> P4.4   4 -> P4.3
     5 -> P4.2   6 -> P4.0   7 -> P4.7   8 -> all on */

void FactoryTest_RelaySequence(void)

{
  undefined1 uVar1;
  undefined1 uVar2;
  
  uVar2 = FactoryTest_Step._0_1_;
  uVar1 = FactoryTest_Step._1_1_;
  if ((uVar2 == FactoryTest_AllOff) && (((byte)uVar1 < FactoryTest_Restart) << 7 < '\0')) {
                    /* WARNING: Could not recover jumptable at 0x1981. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*(code *)((ushort)(byte)(uVar1 * '\x03') + 0x1982))();
    return;
  }
  uVar2 = FactoryTest_Step._0_1_;
  if (uVar2 == FactoryTest_AllOff) {
    uVar2 = FactoryTest_Step._1_1_;
    uVar2 = uVar2 ^ FactoryTest_Restart;
  }
  if (uVar2 == FactoryTest_AllOff) {
    FactoryTest_Step._0_1_ = FactoryTest_AllOff;
    FactoryTest_Step._1_1_ = 1;
  }
  return;
}



/* ========================================================================
 * Out_P4_6_SteamEnable   @ CODE:1bab
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_P4_6_SteamEnable(void)

{
  if ((SteamDemand == '\0') || (0xfe < Temperature._0_1_)) {
    Req_P4_6_Steam_On = 0;
    Req_P4_6_Steam_Off = 1;
  }
  else {
    Req_P4_6_Steam_On = 1;
    Req_P4_6_Steam_Off = 0;
  }
  if ((Want_Abluft != '\0') && (Temperature._0_1_ != 0xff)) {
    Req_P4_5_Abluft_On = 1;
    Req_P4_5_Abluft_Off = 0;
    return;
  }
  Req_P4_5_Abluft_On = 0;
  Req_P4_5_Abluft_Off = 1;
  return;
}



/* ========================================================================
 * Out_P4_5_Abluft   @ CODE:1bdb
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_P4_5_Abluft(void)

{
  if (Want_Abluft != '\0') {
    Req_P4_5_Abluft_On = 1;
    Req_P4_5_Abluft_Off = 0;
    return;
  }
  Req_P4_5_Abluft_On = 0;
  Req_P4_5_Abluft_Off = 1;
  return;
}



/* ========================================================================
 * Out_P4_3_Light   @ CODE:1be8
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_P4_3_Light(void)

{
  byte bVar1;
  
  bVar1 = Want_Light_Panel;
  if (In_ExtLightSwitchToggle != '\0') {
    bVar1 = Want_Light_Panel & 1 ^ 1;
  }
  if ((char)(bVar1 << 7) < '\0') {
    Req_P4_3_Light_On = 1;
    Req_P4_3_Light_Off = 0;
    return;
  }
  Req_P4_3_Light_On = 0;
  Req_P4_3_Light_Off = 1;
  return;
}



/* ========================================================================
 * Out_P4_0_FragrancePump   @ CODE:1bfa
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_P4_0_FragrancePump(void)

{
  if ((Want_FragrancePump == '\0') || (SteamDemand == '\0')) {
    Req_P4_0_Pump_On = 0;
    Req_P4_0_Pump_Off = 1;
  }
  else {
    Req_P4_0_Pump_On = 1;
    Req_P4_0_Pump_Off = 0;
  }
  if (((char)Temperature == -1) && (Temperature._0_1_ == -1)) {
    Req_P4_0_Pump_On = 0;
    Req_P4_0_Pump_Off = 1;
  }
  if (DuftScreenActive != '\0') {
    Req_P4_0_Pump_On = 1;
    Req_P4_0_Pump_Off = 0;
  }
  return;
}



/* ========================================================================
 * Out_P4_2_OptionRelay   @ CODE:1c20
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_P4_2_OptionRelay(void)

{
  if (Want_OptionRelay != '\0') {
    Req_P4_2_Option_On = 1;
    Req_P4_2_Option_Off = 0;
    return;
  }
  Req_P4_2_Option_On = 0;
  Req_P4_2_Option_Off = 1;
  return;
}



/* ========================================================================
 * Heater_Regulate   @ CODE:1c2d
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Heater_Regulate - time-proportional PI control of the heating contactor.
   Runs only while flag 0x25 (P4.6 steam enable) AND flag 0x24 (debounced
   P1.0 input) are both set; otherwise everything is forced off at 0x1D12.
     setpoint   IRAM[0x4D:0x4E]   0.1 C, loaded from NVRAM 0x07F0
     actual     IRAM[0x51:0x52]   0.1 C, from Temp_AcquireAndLinearise
     cycle ctr  IRAM[0x66:0x67]   counts main-loop passes, period 400
     integral   IRAM[0x6C:0x6D]   +-1 per period, clamped to 0..50
     on-time    IRAM[0x68:0x69]   8 * (setpoint + integral - actual)
   P4.7 (the heater contactor, K101) is ON while cycle_ctr < on_time, and is
   additionally blocked unless actual < setpoint + 50 (= setpoint + 5.0 C).
   P4.4 is held ON for the whole time the loop is regulating.
   From 0x1D1F, if XDATA[0x0006] != 0, P4.4 is instead driven by a latching
   hysteresis around the setpoint (flags 0x2C / 0x2D).
   
   The manual says the heater comes on about 10 minutes after steam is switched
   on. There is NO such timer in the firmware: the heater is gated by
   In_P1_0_SafetyChain (P1.0) alone. The 10 minutes is simply how long the
   vessel takes to fill, which is further evidence that P1.0 is the water-level
   probe rather than anything else.
   
   The wiring diagram shows the heater chain as X101 Dampf -> STB 135 C ->
   Heizschuetz, and the fresh-water Magnetventil driven from the WCS 1.0 level
   unit (Artikel-Nr. 122425), NOT from the microcontroller. So no P4 bit is the
   water valve, which makes P4.4 = K103 Zuluft the better reading: it is held on
   for exactly as long as the regulator runs, which is what a supply-air blower
   should do.
   
   The complete heater power path, and where this code sits in it:
       P4.7 -> 74HCT540 -> ULN2003A -> K101 'Dampf' -> X101
            -> STB 135 C safety limiter -> Heizschuetz (contactor)
            -> L1/L2/L3 through the Leistungsmodul -> L1US/L2US/L3US
            -> Heizstaebe
   The Leistungsmodul (Artikel-Nr. 136053) carries the heater current and is an
   ACTIVE stage: three Sharp S21ME4 photo-triac / solid-state relays, V211, V221
   and V231, one per phase, each with an S10K625 varistor, an X2 film capacitor
   and resistor forming a snubber, and a 10 nF Y2 capacitor. Its terminals are
   silkscreened L1_EIN / L1_AUS and so on - EIN in, AUS out - which is what the
   wiring diagram renders as 'L1US'.
   
   It still has NO connection to the microcontroller. The firmware's only
   influence on the heating is P4.7, time-proportional over a 10 s period, in
   series with an STB 135 C limiter it can neither observe nor override. */

void Heater_Regulate(void)

{
  char borrow;
  byte integralBefore;
  
  if ((Req_P4_6_Steam_On == '\x01') && (In_P1_0_SafetyChain == '\x01')) {
    Req_P4_4_On = 1;
    Req_P4_4_Off = 0;
    if (Heat_CycleCount._0_1_ < 1U - ((((byte)Heat_CycleCount < 0x90) << 7) >> 7)) {
      Heat_CycleCount._1_1_ = (byte)Heat_CycleCount + 1;
      if ((byte)Heat_CycleCount == '\0') {
        Heat_CycleCount._0_1_ = Heat_CycleCount._0_1_ + 1;
      }
    }
    else {
      Heat_CycleCount._0_1_ = 0;
      Heat_CycleCount._1_1_ = '\0';
      if ((byte)(Temperature._0_1_ - ((((byte)Setpoint < (byte)Temperature + 1) << 7) >> 7)) <=
          Setpoint._0_1_) {
        Heat_Integral._1_1_ = (byte)Heat_Integral + 1;
        if ((byte)Heat_Integral == 0) {
          Heat_Integral._0_1_ = Heat_Integral._0_1_ + 1;
        }
        if ((byte)-((((byte)Heat_Integral < 0x32) << 7) >> 7) <= Heat_Integral._0_1_) {
          Heat_Integral._0_1_ = 0;
          Heat_Integral._1_1_ = 0x32;
        }
      }
      integralBefore = (byte)Heat_Integral;
      if (Setpoint._0_1_ <
          (byte)(Temperature._0_1_ - ((((byte)Setpoint < (byte)Temperature) << 7) >> 7))) {
        Heat_Integral._1_1_ = (byte)Heat_Integral - 1;
        if (integralBefore == 0) {
          Heat_Integral._0_1_ = Heat_Integral._0_1_ - 1;
        }
        if (Heat_Integral._0_1_ < (byte)-((((byte)Heat_Integral == 0) << 7) >> 7)) {
          Heat_Integral._0_1_ = 0;
          Heat_Integral._1_1_ = 0;
        }
      }
      Heat_Target._1_1_ = (byte)Setpoint + (byte)Heat_Integral;
      Heat_Target._0_1_ =
           Setpoint._0_1_ +
           (Heat_Integral._0_1_ - ((CARRY1((byte)Setpoint,(byte)Heat_Integral) << 7) >> 7));
      if ((Heat_Target._0_1_ <
          (byte)(Temperature._0_1_ - ((((byte)Heat_Target < (byte)Temperature + 1) << 7) >> 7))) <<
          7 < '\0') {
        Heat_Error._0_1_ = 0;
        Heat_Error._1_1_ = 0;
      }
      else {
        Heat_Error._1_1_ = (byte)Heat_Target - (byte)Temperature;
        Heat_Error._0_1_ =
             Heat_Target._0_1_ -
             (Temperature._0_1_ - ((((byte)Heat_Target < (byte)Temperature) << 7) >> 7));
      }
      if ((byte)Heat_Error == 0 && Heat_Error._0_1_ == 0) {
        Heat_OnTime._0_1_ = 0;
        Heat_OnTime._1_1_ = 0;
      }
      else {
        borrow = '\x03';
        Heat_OnTime._0_1_ = Heat_Error._0_1_;
        integralBefore = (byte)Heat_Error;
        do {
          Heat_OnTime._1_1_ = integralBefore << 1;
          Heat_OnTime._0_1_ = Heat_OnTime._0_1_ << 1 | integralBefore >> 7;
          borrow = borrow + -1;
          integralBefore = (byte)Heat_OnTime;
        } while (borrow != '\0');
      }
    }
    if (((Heat_OnTime._0_1_ <
         Heat_CycleCount._0_1_ - ((((byte)Heat_OnTime < (byte)Heat_CycleCount + 1) << 7) >> 7)) << 7
         < '\0') ||
       ((Setpoint._0_1_ - (((0xcd < (byte)Setpoint) << 7) >> 7) <
        (byte)(Temperature._0_1_ - ((((byte)Setpoint + 0x32 < (byte)Temperature) << 7) >> 7))) << 7
        < '\0')) {
      Req_P4_7_Heater_On = 0;
      Req_P4_7_Heater_Off = 1;
    }
    else {
      Req_P4_7_Heater_On = 1;
      Req_P4_7_Heater_Off = 0;
    }
  }
  else {
    Req_P4_4_On = 0;
    Req_P4_4_Off = 1;
    Req_P4_7_Heater_On = 0;
    Req_P4_7_Heater_Off = 1;
    Heat_CycleCount._0_1_ = 0;
    Heat_CycleCount._1_1_ = '\0';
  }
  borrow = Opt_P4_4_Hysteresis;
  if (borrow != '\0') {
    if ((byte)(Temperature._0_1_ - ((((byte)Setpoint < (byte)Temperature + 1) << 7) >> 7)) <=
        Setpoint._0_1_) {
      if (Heat_HystB == '\0') {
        Heat_HystA = '\x01';
      }
      else {
        Heat_HystA = '\0';
      }
    }
    if (Setpoint._0_1_ <
        (byte)(Temperature._0_1_ - ((((byte)Setpoint < (byte)Temperature + 1) << 7) >> 7))) {
      Heat_HystB = '\x01';
      Heat_HystA = '\0';
    }
    if (((Heat_HystA == '\0') || (Req_P4_6_Steam_On == '\0')) || (In_P1_0_SafetyChain == '\0')) {
      Req_P4_4_On = 0;
      Req_P4_4_Off = 1;
    }
    else {
      Req_P4_4_On = 1;
      Req_P4_4_Off = 0;
    }
    if (Req_P4_6_Steam_On != '\x01') {
      Heat_HystA = '\0';
      Heat_HystB = '\0';
    }
    if (In_P1_0_SafetyChain != '\x01') {
      Heat_HystA = '\0';
      Heat_HystB = '\0';
    }
  }
  return;
}



/* ========================================================================
 * Out_DirectFromFlags   @ CODE:1d6a
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Out_DirectFromFlags(void)

{
  if ((In_ServiceModeSelected != '\0') && (0x5a < (byte)ServiceMenuIndex)) {
    Req_P4_7_Heater_Off = Want_Heater_ServiceMode == '\0';
    Req_P4_7_Heater_On = !(bool)Req_P4_7_Heater_Off;
    Req_P4_6_Steam_Off = SteamDemand == '\0';
    Req_P4_6_Steam_On = !(bool)Req_P4_6_Steam_Off;
    Req_P4_5_Abluft_Off = Want_Abluft == '\0';
    Req_P4_5_Abluft_On = !(bool)Req_P4_5_Abluft_Off;
    Req_P4_4_Off = Want_P4_4_ServiceMode == '\0';
    Req_P4_4_On = !(bool)Req_P4_4_Off;
    Req_P4_3_Light_Off = Want_Light_Panel == '\0';
    Req_P4_3_Light_On = !(bool)Req_P4_3_Light_Off;
    Req_P4_2_Option_Off = Want_OptionRelay == '\0';
    Req_P4_2_Option_On = !(bool)Req_P4_2_Option_Off;
    if (Want_FragrancePump != '\0') {
      Req_P4_0_Pump_On = 1;
      Req_P4_0_Pump_Off = 0;
      return;
    }
    Req_P4_0_Pump_On = 0;
    Req_P4_0_Pump_Off = 1;
  }
  return;
}



/* ========================================================================
 * Toggle_P3_1   @ CODE:1dcf
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Toggle_P3_1(void)

{
  byte bVar1;
  
  bVar1 = TXD;
  TXD = bVar1 ^ 1;
  return;
}



/* ========================================================================
 * ControlLoop   @ CODE:1dd2
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* ControlLoop - called from main() once per 25 ms pass.
     Toggle_P3_1                     toggle P3.1 for the loopback test
     TestMode_LoopbackDetect         watch P3.0 follow it
     if XDATA[0x25:0x26] == 1 -> FactoryTest_RelaySequence and return
     otherwise:
        Ui_Dispatch                  keys, menus, display state
        Out_P4_6_SteamEnable         P4.6
        Out_P4_5_Abluft              P4.5, K102
        Out_P4_0_FragrancePump       P4.0
        Out_P4_3_Light               P4.3, K104 (panel flag XOR wall switch)
        Out_P4_2_OptionRelay         P4.2, only if the service option is on
        Heater_Regulate              P4.7 time-proportional, and P4.4
        Out_DirectFromFlags          service mode override */

void ControlLoop(void)

{
  byte bVar1;
  
  Toggle_P3_1();
  TestMode_LoopbackDetect();
  bVar1 = RunMode._0_1_;
  if (bVar1 == 0) {
    bVar1 = RunMode._1_1_;
    bVar1 = bVar1 ^ 1;
  }
  if (bVar1 == 0) {
    FactoryTest_RelaySequence();
    return;
  }
  Ui_Dispatch();
  Out_P4_6_SteamEnable();
  Out_P4_5_Abluft();
  Out_P4_0_FragrancePump();
  Out_P4_3_Light();
  Out_P4_2_OptionRelay();
  Heater_Regulate();
  Out_DirectFromFlags();
  return;
}



/* ========================================================================
 * Outputs_AllOff   @ CODE:1e01
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Outputs_AllOff - clear every on-flag, set every off-flag,
   XDATA[0x0000] = 0xFF, XDATA[0x0009] = 0x00.  Leaves the safety pair
   invariants intact.  Called from main() at start-up. */

void Outputs_AllOff(void)

{
  DispValue._0_1_ = 0;
  DispValue._1_1_ = 0;
  ScreenNum = ScreenNum_Dashes;
  LedMatrixIdx_Row1or2 = 0;
  LedMatrixIdx_Row3 = 0;
  Led_Automatik = 0;
  Led_Hand = 0;
  Led_Temperatur = 0;
  Led_Uhrzeit = 0;
  Led_Licht = 0;
  Led_Duft = 0;
  Led_Abluft = 0;
  Led_Raute = 0;
  Req_P4_0_Pump_On = 0;
  Req_P4_0_Pump_Off = 1;
  Req_P4_1_Unused_On = 0;
  Req_P4_1_Unused_Off = 1;
  Req_P4_2_Option_On = 0;
  Req_P4_2_Option_Off = 1;
  Req_P4_3_Light_On = 0;
  Req_P4_3_Light_Off = 1;
  Req_P4_4_On = 0;
  Req_P4_4_Off = 1;
  Req_P4_5_Abluft_On = 0;
  Req_P4_5_Abluft_Off = 1;
  Req_P4_6_Steam_On = 0;
  Req_P4_6_Steam_Off = 1;
  Req_P4_7_Heater_On = 0;
  Req_P4_7_Heater_Off = 1;
  Relay_Shadow = 0xff;
  Relay_ShadowInv = 0;
  return;
}



/* ========================================================================
 * Outputs_UpdateP4   @ CODE:1e48
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Outputs_UpdateP4 - the only place the relay port is written.
   Each of the 8 outputs is held as a flag PAIR in bit-addressable IRAM;
   the pin is driven LOW (relay ON, drivers are inverting) only when
   on-flag == 1 AND off-flag == 0.  Any other combination, i.e. any single
   corrupted RAM bit, drives the pin HIGH => relay OFF.  Fail-safe by design.
      P4.0  on 0x0E  off 0x28        P4.4  on 0x04  off 0x1E
      P4.1  on 0x21  off 0x10        P4.5  on 0x22  off 0x11
      P4.2  on 0x00  off 0x19        P4.6  on 0x25  off 0x14
      P4.3  on 0x27  off 0x18        P4.7  on 0x06  off 0x20
   It then maintains the shadow image XDATA[0x0000] (1 = off) and its
   complement XDATA[0x0009], which Watchdog_ServiceAndCheck verifies.
   
   Terminal strip X111 on the Basisplatine Plus (Id-Nr. 136 052), read from the
   board photo cache_26755988.jpg:
       1-2    Pumpe        fragrance dosing pump, 24 V~   -> P4.0
       3-6    Anzeige 1    4-wire auxiliary display port
       7-10   Anzeige 2    4-wire auxiliary display port
       11-18  Bedienteil   the 8-wire control panel cable
       19-20  Licht        EXTERNAL light changeover switch  -> P1.2
       21-22  Muenz        coin timer / external steam switch -> P1.1
       23-24  Wasser       water level                        -> P1.0
       25-26  Temperatur   the NTC
   Mains outputs on the opposite edge, each with its own fuse and varistor:
       X101 Dampf F101, X102 Abluft F102, X103 Zuluft F103,
       X104 Licht F104, X105 Extern F105, plus an unpopulated F106 'Reserve'.
   
   Why P4 is active low, confirmed from the board photos:
       P4.x -> 74HCT540 octal INVERTING buffer (U105 / U108)
            -> ULN2003A 7-channel Darlington sink array (U109)
            -> relay coil
   A ULN2003 channel conducts when its input is HIGH, and the 540 inverts, so
   P4.x = 0 energises the relay. Seven ULN channels for seven driven P4 bits -
   P4.1, the one this firmware never sets, is the spare. */

void Outputs_UpdateP4(void)

{
  byte bVar1;
  undefined1 uVar2;
  
  if (((char)((Req_P4_0_Pump_On & 1 ^ 1) << 7) < '\0') || (Req_P4_0_Pump_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_0 = uVar2;
  if (((char)((Req_P4_1_Unused_On & 1 ^ 1) << 7) < '\0') || (Req_P4_1_Unused_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_1 = uVar2;
  if (((char)((Req_P4_2_Option_On & 1 ^ 1) << 7) < '\0') || (Req_P4_2_Option_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_2 = uVar2;
  if (((char)((Req_P4_3_Light_On & 1 ^ 1) << 7) < '\0') || (Req_P4_3_Light_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_3 = uVar2;
  if (((char)((Req_P4_4_On & 1 ^ 1) << 7) < '\0') || (Req_P4_4_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_4 = uVar2;
  if (((char)((Req_P4_5_Abluft_On & 1 ^ 1) << 7) < '\0') || (Req_P4_5_Abluft_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_5 = uVar2;
  if (((char)((Req_P4_6_Steam_On & 1 ^ 1) << 7) < '\0') || (Req_P4_6_Steam_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_6 = uVar2;
  if (((char)((Req_P4_7_Heater_On & 1 ^ 1) << 7) < '\0') || (Req_P4_7_Heater_Off != 0)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  P4_7 = uVar2;
  if ((Req_P4_0_Pump_On == 0) || (-1 < (char)((Req_P4_0_Pump_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 1;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xfe;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xfe;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 1;
  }
  if ((Req_P4_1_Unused_On == 0) || (-1 < (char)((Req_P4_1_Unused_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 2;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xfd;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xfd;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 2;
  }
  if ((Req_P4_2_Option_On == 0) || (-1 < (char)((Req_P4_2_Option_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 4;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xfb;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xfb;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 4;
  }
  if ((Req_P4_3_Light_On == 0) || (-1 < (char)((Req_P4_3_Light_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 8;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xf7;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xf7;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 8;
  }
  if ((Req_P4_4_On == 0) || (-1 < (char)((Req_P4_4_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 0x10;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xef;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xef;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 0x10;
  }
  if ((Req_P4_5_Abluft_On == 0) || (-1 < (char)((Req_P4_5_Abluft_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 0x20;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xdf;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xdf;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 0x20;
  }
  if ((Req_P4_6_Steam_On == 0) || (-1 < (char)((Req_P4_6_Steam_Off & 1 ^ 1) << 7))) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 | 0x40;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 & 0xbf;
  }
  else {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0xbf;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 0x40;
  }
  if ((Req_P4_7_Heater_On != 0) && ((char)((Req_P4_7_Heater_Off & 1 ^ 1) << 7) < '\0')) {
    bVar1 = Relay_Shadow;
    Relay_Shadow = bVar1 & 0x7f;
    bVar1 = Relay_ShadowInv;
    Relay_ShadowInv = bVar1 | 0x80;
    return;
  }
  bVar1 = Relay_Shadow;
  Relay_Shadow = bVar1 | 0x80;
  bVar1 = Relay_ShadowInv;
  Relay_ShadowInv = bVar1 & 0x7f;
  return;
}



/* ========================================================================
 * Panel_And_Outputs_Update   @ CODE:1fe8
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Panel_And_Outputs_Update - Panel_Update then Outputs_UpdateP4.
   Called from main() after ControlLoop, so the panel and the relays are both
   refreshed once per 25 ms pass from the state the control loop just set. */

void Panel_And_Outputs_Update(void)

{
  Panel_Update();
  Outputs_UpdateP4();
  return;
}



/* ========================================================================
 * Eep_SetSCL   @ CODE:1fef
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* SECOND I2C BUS - on Port 5, entirely separate from the panel bus on Port 1.
       P5.6 = SCL   (Eep_SetSCL, 0x1FEF)
       P5.5 = SDA   (Eep_SetSDA 0x1FFA writes, Eep_ReadSDA 0x2005 reads back)
   Unlike the panel bus these are driven DIRECTLY, not through inverting buffers:
   the pin follows bit 0x32 rather than its complement.
   The only slave is at address 0x50 - a 24Cxx serial EEPROM.
   Note this is separate again from the M48T02 TimeKeeper, which sits on the
   external memory bus and is reached with MOVX. */

void Eep_SetSCL(void)

{
  byte bVar1;
  
  if (Eep_BitValue != '\0') {
    bVar1 = P5;
    P5 = bVar1 | 0x40;
    return;
  }
  bVar1 = P5;
  P5 = bVar1 & 0xbf;
  return;
}



/* ========================================================================
 * Eep_SetSDA   @ CODE:1ffa
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Eep_SetSDA(void)

{
  byte bVar1;
  
  if (Eep_BitValue != '\0') {
    bVar1 = P5;
    P5 = bVar1 | 0x20;
    return;
  }
  bVar1 = P5;
  P5 = bVar1 & 0xdf;
  return;
}



/* ========================================================================
 * Eep_ReadSDA   @ CODE:2005
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Returns the SDA level in CY. */

void Eep_ReadSDA(void)

{
  byte bVar1;
  
  bVar1 = P5;
  if ((bVar1 & 0x20) == 0x20) {
    return;
  }
  return;
}



/* ========================================================================
 * Eep_ReadByte   @ CODE:2011
 */

/* WARNING: Unknown calling convention */

byte Eep_ReadByte(void)

{
  char cVar1;
  byte bVar2;
  char cVar3;
  
  bVar2 = 0;
  cVar1 = '\0';
  do {
    Eep_BitValue = 0;
    Eep_SetSCL();
    Eep_BitValue = 1;
    Eep_SetSCL();
    cVar3 = CARRY1(bVar2,bVar2) << 7;
    bVar2 = bVar2 * '\x02';
    Eep_ReadSDA();
    if (cVar3 < '\0') {
      bVar2 = bVar2 + 1;
    }
    cVar1 = cVar1 + '\x01';
  } while (cVar1 != '\b');
  Eep_BitValue = 0;
  Eep_SetSCL();
  Eep_BitValue = Scratch_Bool & 1;
  Eep_SetSDA();
  Eep_BitValue = 1;
  Eep_SetSCL();
  Eep_BitValue = 0;
  Eep_SetSCL();
  Eep_BitValue = 1;
  Eep_SetSDA();
  return BANK0_R6;
}



/* ========================================================================
 * Eep_WriteBit   @ CODE:204a
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Eep_WriteBit(void)

{
  Eep_BitValue = 0;
  Eep_SetSCL();
  Eep_BitValue = I2C_SendNackOrBit & 1;
  Eep_SetSDA();
  Eep_BitValue = 1;
  Eep_SetSCL();
  return;
}



/* ========================================================================
 * Eep_WriteByte_GetAck   @ CODE:205c
 */

/* WARNING: Unknown calling convention */
/* Returns the slave's ACK in CY. */

void Eep_WriteByte_GetAck(byte value)

{
  byte bVar1;
  byte bVar2;
  
  bVar1 = 0;
  do {
    I2C_SendNackOrBit = (char)value < '\0';
    Eep_WriteBit();
    value = value * '\x02';
    bVar1 = bVar1 + 1;
    bVar2 = (bVar1 < 8) << 7;
  } while (bVar1 != 8);
  Eep_BitValue = 0;
  Eep_SetSCL();
  Eep_BitValue = 1;
  Eep_SetSDA();
  Eep_BitValue = 1;
  Eep_SetSCL();
  Eep_ReadSDA();
  Scratch_Bool = bVar2 >> 7;
  Eep_BitValue = 0;
  Eep_SetSCL();
  return;
}



/* ========================================================================
 * Eep_Start_SendAddr   @ CODE:2093
 */

/* WARNING: Unknown calling convention */

void Eep_Start_SendAddr(byte slaveAddr,byte readFlag)

{
  Eep_BitValue = 1;
  Eep_SetSDA();
  Eep_BitValue = 1;
  Eep_SetSCL();
  Eep_BitValue = 0;
  Eep_SetSDA();
  Eep_WriteByte_GetAck(slaveAddr * '\x02' + readFlag);
  return;
}



/* ========================================================================
 * Eep_Stop   @ CODE:20ac
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void Eep_Stop(void)

{
  Eep_BitValue = 0;
  Eep_SetSCL();
  Eep_BitValue = 0;
  Eep_SetSDA();
  Eep_BitValue = 1;
  Eep_SetSCL();
  Eep_BitValue = 1;
  Eep_SetSDA();
  return;
}



/* ========================================================================
 * Eep_WriteByteAt   @ CODE:20c1
 */

/* WARNING: Unknown calling convention */
/* One EEPROM byte write: START, 0x50+W, wordAddr, value, STOP. */

void Eep_WriteByteAt(byte wordAddr,byte value)

{
  Eep_SavedR7 = wordAddr;
  Eep_SavedR5 = value;
  Eep_Start_SendAddr(0x50,0);
  Eep_WriteByte_GetAck(Eep_SavedR7);
  Eep_WriteByte_GetAck(Eep_SavedR5);
  Eep_Stop();
  return;
}



/* ========================================================================
 * Eep_LoadServiceParams   @ CODE:20da
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Eep_LoadServiceParams - called once from main() at start-up.
   Sets the EEPROM word address to 1, then reads four bytes:
       EEPROM[1] -> XDATA[0x08]   fragrance pump dose time, 0..30
       EEPROM[2] -> XDATA[0x05]   0/1, enables the '#' key to toggle P4.2
       EEPROM[3] -> XDATA[0x06]   0/1, enables hysteresis mode for P4.4
       EEPROM[4] -> XDATA[0x0A]   temperature calibration trim, signed 0.1 C
   These are the four values the service menu edits, and the service-menu index
   IRAM[0x2B] doubles as the EEPROM word address when a value is saved. */

void Eep_LoadServiceParams(void)

{
  byte bVar1;
  
  Eep_Start_SendAddr(0x50,0);
  Eep_WriteByte_GetAck(1);
  Eep_Start_SendAddr(0x50,1);
  Scratch_Bool = 0;
  bVar1 = Eep_ReadByte();
  Opt_PumpDoseTime = bVar1;
  Scratch_Bool = 0;
  bVar1 = Eep_ReadByte();
  Opt_HashTogglesP4_2 = bVar1;
  Scratch_Bool = 0;
  bVar1 = Eep_ReadByte();
  Opt_P4_4_Hysteresis = bVar1;
  Scratch_Bool = 1;
  bVar1 = Eep_ReadByte();
  TempCalTrim = bVar1;
  Eep_Stop();
  return;
}



/* ========================================================================
 * Key_ToggleHelper   @ CODE:2119
 */

/* WARNING: Unknown calling convention */

void Key_ToggleHelper(byte arg7,byte arg5,byte arg3)

{
  byte bVar1;
  
  Scratch16._0_1_ = arg5;
  Scratch16._1_1_ = arg3;
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  if (ToggleHelper_Result != '\x01') {
    ToggleHelper_CountB = ToggleHelper_CountB + 1;
  }
  if (ToggleHelper_CountB < 4) {
    ToggleHelper_Result = '\x01';
  }
  if (ToggleHelper_Result != '\0') {
    ToggleHelper_CountA = ToggleHelper_CountA + 1;
  }
  if (0x77 < ToggleHelper_CountA) {
    ToggleHelper_CountA = 0;
    ToggleHelper_Result = '\0';
  }
  ScreenNum = ScreenNum_Value;
  bVar1 = (byte)((ushort)(byte)ServiceMenuIndex * 100);
  DispValue._1_1_ = bVar1 + BANK0_R4;
  DispValue._0_1_ =
       (char)((ushort)(byte)ServiceMenuIndex * 100 >> 8) - ((CARRY1(bVar1,BANK0_R4) << 7) >> 7);
  return;
}



/* ========================================================================
 * Service_EditByteParam   @ CODE:217a
 */

/* WARNING: Unknown calling convention */
/* Service_EditByteParam - generic +/- editor for service menu items 1..3.
   The caller passes a Keil generic pointer in R3:R2:R1 (memtype 2 = XDATA),
   an upper limit in IRAM[0x78] and a lower limit in R5:
       item 1  ptr XDATA[0x08], max 0x1E = 30
       item 2  ptr XDATA[0x05], max 1
       item 3  ptr XDATA[0x06], max 1
   left arrow adds 1 while below the maximum, right arrow subtracts 1 while
   above the minimum, '#' writes the byte to EEPROM at address IRAM[0x2B] and
   advances to the next item.  The value is shown as IRAM[0x2B]*100 + value
   on screen 8, i.e. 'item number' then 'value'. */

void Service_EditByteParam(byte memtype,ushort addr,byte minValue)

{
  ushort addr_00;
  byte bVar1;
  byte bVar2;
  
  Scratch16._1_1_ = (undefined1)addr;
  Scratch76 = (undefined1)(addr >> 8);
  Scratch16._0_1_ = memtype;
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  addr_00 = CONCAT11(Scratch76,(undefined1)Scratch16);
  bVar2 = Scratch16._0_1_;
  bVar1 = Keil_LoadViaGenericPtr(Scratch16._0_1_,addr_00);
  if (bVar1 < Service_MaxValue) {
    Keil_AddToViaGenericPtr(1,bVar2,addr_00);
  }
  ScreenNum = ScreenNum_Value;
  bVar2 = Keil_LoadViaGenericPtr(Scratch16._0_1_,CONCAT11(Scratch76,(undefined1)Scratch16));
  bVar1 = (byte)((ushort)(byte)ServiceMenuIndex * 100);
  DispValue._1_1_ = bVar1 + bVar2;
  DispValue._0_1_ =
       (char)((ushort)(byte)ServiceMenuIndex * 100 >> 8) - ((CARRY1(bVar1,bVar2) << 7) >> 7);
  return;
}



/* ========================================================================
 * Service_EditTempTrim   @ CODE:21f4
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Service_EditTempTrim - service menu item 4, the temperature calibration.
   Edits XDATA[0x0A], which Temp_AcquireAndLinearise adds to every reading.
       left arrow  (0x04) : += 5, clamped to +100  = +10.0 C
       right arrow (0x08) : -= 5, clamped to -100  = -10.0 C
       '#'         (0x80) : Eep_WriteByteAt(IRAM[0x2B], XDATA[0x0A]) then
                            IRAM[0x2B] = 9
   The live measured temperature IRAM[0x51:0x52] is shown on screen 4 while
   editing, so the trim can be set against a reference thermometer. */

void Service_EditTempTrim(void)

{
  Keil_SwitchDispatch16((byte)Keys,Keys._0_1_);
  return;
}



/* ========================================================================
 * Service_MenuStateMachine   @ CODE:2248
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Service_MenuStateMachine - switch on the service-menu index IRAM[0x2B]
   via Keil_SwitchDispatch.  Entries are {addr_hi, addr_lo, case_value} and
   the table ends with 00 00 followed by the default address.
     0x00 -> 0x22AE    0x01 -> 0x22F5    0x02 -> 0x2304   0x03 -> 0x2313
     0x04 -> 0x2322    0x09 -> 0x2326
     0x5B -> 0x236D KeyAct_Steam       0x5C -> 0x2382 KeyAct_Flag02
     0x5D -> 0x2393 KeyAct_Flag13      0x5E -> 0x23A4 KeyAct_Light
     0x5F -> 0x23B5 KeyAct_Flag0B      0x60 -> 0x23C6 KeyAct_Fragrance
     default -> 0x23D6 (RET)
   States 0x5B..0x60 are six consecutive steps that each drive one relay, and
   the '#' key (code 0x80 on slave 0x20) advances IRAM[0x2B] at 0x22C1.  So
   this is a step-through relay exerciser.  Index > 0x60 resets it to 0.
   The key combination 0x8C (# together with the two keys 0x04 and 0x08) held
   for about 80 scans reaches 0x22D1, which clears XDATA[0x05], XDATA[0x06]
   and XDATA[0x0A] - note that XDATA[0x0A] is the temperature calibration
   trim - and sets XDATA[0x08] = 0x0F. */

void Service_MenuStateMachine(void)

{
  Led_Automatik = 0;
  Led_Hand = 0;
  Led_Temperatur = 0;
  Led_Uhrzeit = 0;
  Led_Licht = 0;
  Led_Duft = 0;
  Led_Abluft = 0;
  Want_FragrancePump = 0;
  Led_Raute = RauteLedFlashTimer != '\0';
  if ((bool)Led_Raute) {
    RauteLedFlashTimer = RauteLedFlashTimer + -1;
  }
  if (Tick_1Hz_Blink == '\0') {
    LedMatrixIdx_Row1or2 = 0;
    LedMatrixIdx_Row3 = 0;
  }
  else {
    LedMatrixIdx_Row1or2 = 9;
    LedMatrixIdx_Row3 = 9;
  }
  if (0x60 < (byte)ServiceMenuIndex) {
    ServiceMenuIndex = '\0';
  }
  Keil_SwitchDispatch(ServiceMenuIndex);
  return;
}



/* ========================================================================
 * ADC_Init   @ CODE:23d7
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* ADC_Init - C515 on-chip 8-bit A/D converter.
   ADCON: MX2..MX0 = 0 (channel AN0), ADM = 0 (single conversion).
   DAPR = 0x06: lower reference = VAGND + 6/16*(VAREF-VAGND), upper = VAREF,
   so the 8-bit range is compressed onto the upper ~62% of the input span -
   the window the NTC divider uses over the 20..60 C range.
   Writing DAPR also starts a conversion; the result is read from ADDAT
   (see 0x255d) and a new conversion is kicked off at 0x25ae. */

void ADC_Init(void)

{
  ADCON = 0;
  MX0 = 0;
  MX1 = 0;
  MX2 = 0;
  ADM = 0;
  DAPR = 6;
  return;
}



/* ========================================================================
 * Temp_AcquireAndLinearise   @ CODE:23e6
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* Temp_AcquireAndLinearise - NTC channel AN0, called once per pass.
   Oversampling: XDATA[0x2F] counts passes; on each of the first 40 it adds
   ADDAT to the 16-bit sum XDATA[0x2D:0x2E] (see 0x255D).  On pass 41:
       v = sum / 10                      (= 4x the mean of 40 samples)
   Piecewise-linear NTC curve, all in 0.1 C:
       v <=  590 :  t = v*7/10   - 82
       v <=  700 :  t = v*4/5    - 139
       v <=  825 :  t = v*21/20  - 315
       v >=  826 :  t = v*14/10  - 603
   then t is quantised to 0.5 C (t = 5*(t/5)) and INVERTED:
       XDATA[0x30:0x31] = 700 - t          (higher ADC = lower temperature)
   Every pass: temperature = XDATA[0x30:0x31] + (signed char)XDATA[0x0A],
   where XDATA[0x0A] is a calibration trim.
   Plausibility window 1..700 (0.1 .. 70.0 C).  Outside it the routine sets
   IRAM[0x51:0x52] = 0xFFFF and the error code IRAM[0x45] = 5  -> display F:05
   (sensor open, shorted, or the wrong NTC type).  Back in range, error 5 is
   cleared.  Finally DAPR = 0x06 starts the next conversion.
   Result: IRAM[0x51] = high byte, IRAM[0x52] = low byte, unit 0.1 C. */

void Temp_AcquireAndLinearise(void)

{
  byte bVar1;
  undefined1 uVar2;
  undefined1 uVar3;
  char cVar4;
  undefined1 extraout_R4;
  undefined1 extraout_R4_00;
  undefined2 extraout_R4R5;
  short sVar5;
  byte bVar6;
  byte bVar7;
  
  cVar4 = Adc_SampleCount;
  Adc_SampleCount = cVar4 + 1U;
  if (cVar4 + 1U < 0x29) {
    bVar7 = ADDAT;
    bVar6 = Adc_Accum._1_1_;
    Adc_Accum._1_1_ = bVar6 + bVar7;
    cVar4 = Adc_Accum._0_1_;
    Adc_Accum._0_1_ = cVar4 - ((CARRY1(bVar6,bVar7) << 7) >> 7);
  }
  else {
    cVar4 = Temp_Linearised._0_1_;
    uVar2 = Temp_Linearised._1_1_;
    Keil_Store32Xdata((uint *)0x34,CONCAT13(cVar4 >> 7,CONCAT12(cVar4 >> 7,CONCAT11(cVar4,uVar2))));
    Adc_SampleCount = 0;
    uVar2 = Adc_Accum._0_1_;
    uVar3 = Adc_Accum._1_1_;
    sVar5 = Keil_SDiv16(CONCAT11(uVar2,uVar3),10);
    bVar7 = (byte)((ushort)sVar5 >> 8);
    Temp_Linearised._0_1_ = bVar7;
    Temp_Linearised._1_1_ = (byte)sVar5;
    Adc_Accum._0_1_ = 0;
    Adc_Accum._1_1_ = 0;
    if ((bVar7 ^ 0x80) < 0x82U - ((((byte)sVar5 < 0x4f) << 7) >> 7)) {
      uVar2 = Temp_Linearised._0_1_;
      uVar3 = Temp_Linearised._1_1_;
      sVar5 = Keil_Mul16(CONCAT11(uVar2,uVar3),7);
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      sVar5 = Keil_SDiv16(sVar5,(short)(CONCAT13(extraout_R4,CONCAT12(10,sVar5)) >> 0x10));
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      bVar7 = Temp_Linearised._1_1_;
      Temp_Linearised._1_1_ = bVar7 + 0xae;
      cVar4 = Temp_Linearised._0_1_;
      Temp_Linearised._0_1_ = cVar4 + (-1 - (((0x51 < bVar7) << 7) >> 7));
    }
    bVar7 = Temp_Linearised._0_1_;
    bVar6 = Temp_Linearised._1_1_;
    if ((0x82U - (((bVar6 < 0x4f) << 7) >> 7) <= (bVar7 ^ 0x80)) &&
       ((bVar7 ^ 0x80) < 0x82U - (((bVar6 < 0xbd) << 7) >> 7))) {
      cVar4 = '\x02';
      do {
        bVar1 = bVar6 << 1;
        bVar7 = bVar7 << 1 | bVar6 >> 7;
        cVar4 = cVar4 + -1;
        bVar6 = bVar1;
      } while (cVar4 != '\0');
      Temp_Linearised._0_1_ = bVar7;
      Temp_Linearised._1_1_ = bVar1;
      sVar5 = Keil_SDiv16(CONCAT11(bVar7,bVar1),5);
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      bVar7 = Temp_Linearised._1_1_;
      Temp_Linearised._1_1_ = bVar7 + 0x75;
      cVar4 = Temp_Linearised._0_1_;
      Temp_Linearised._0_1_ = cVar4 + (-1 - (((0x8a < bVar7) << 7) >> 7));
    }
    bVar7 = Temp_Linearised._0_1_;
    bVar6 = Temp_Linearised._1_1_;
    if ((0x82U - (((bVar6 < 0xbd) << 7) >> 7) <= (bVar7 ^ 0x80)) &&
       ((bVar7 ^ 0x80) < 0x83U - (((bVar6 < 0x3a) << 7) >> 7))) {
      sVar5 = Keil_Mul16(CONCAT11(bVar7,bVar6),0x15);
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      sVar5 = Keil_SDiv16(sVar5,(short)(CONCAT13((char)((ushort)extraout_R4R5 >> 8),
                                                 CONCAT12((char)extraout_R4R5 + -1,sVar5)) >> 0x10))
      ;
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      bVar7 = Temp_Linearised._1_1_;
      Temp_Linearised._1_1_ = bVar7 - 0x3b;
      cVar4 = Temp_Linearised._0_1_;
      Temp_Linearised._0_1_ = cVar4 + (-2 - (((0x3a < bVar7) << 7) >> 7));
    }
    bVar7 = Temp_Linearised._0_1_;
    bVar6 = Temp_Linearised._1_1_;
    if (0x83U - (((bVar6 < 0x3a) << 7) >> 7) <= (bVar7 ^ 0x80)) {
      sVar5 = Keil_Mul16(CONCAT11(bVar7,bVar6),0xe);
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      sVar5 = Keil_SDiv16(sVar5,(short)(CONCAT13(extraout_R4_00,CONCAT12(10,sVar5)) >> 0x10));
      Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
      Temp_Linearised._1_1_ = (char)sVar5;
      bVar7 = Temp_Linearised._1_1_;
      Temp_Linearised._1_1_ = bVar7 + 0xa5;
      cVar4 = Temp_Linearised._0_1_;
      Temp_Linearised._0_1_ = cVar4 + (-3 - (((0x5a < bVar7) << 7) >> 7));
    }
    uVar2 = Temp_Linearised._0_1_;
    uVar3 = Temp_Linearised._1_1_;
    sVar5 = Keil_SDiv16(CONCAT11(uVar2,uVar3),5);
    Temp_Linearised._0_1_ = (char)((ushort)sVar5 >> 8);
    Temp_Linearised._1_1_ = (char)sVar5;
    sVar5 = Keil_Mul16(sVar5,5);
    cVar4 = (char)((ushort)sVar5 >> 8);
    Temp_Linearised._0_1_ = cVar4;
    bVar7 = (byte)sVar5;
    Temp_Linearised._1_1_ = bVar7;
    Temp_Linearised._1_1_ = -0x44 - bVar7;
    Temp_Linearised._0_1_ = '\x02' - (cVar4 - (((0xbc < bVar7) << 7) >> 7));
  }
  bVar7 = TempCalTrim;
  bVar6 = Temp_Linearised._1_1_;
  Temperature._1_1_ = bVar6 + bVar7;
  cVar4 = Temp_Linearised._0_1_;
  Temperature._0_1_ = cVar4 + (((char)bVar7 >> 7) - ((CARRY1(bVar6,bVar7) << 7) >> 7));
  if ((((Temperature._0_1_ ^ 0x80) < 0x80U - ((((byte)Temperature == 0) << 7) >> 7)) << 7 < '\0') ||
     (0x82U - ((((byte)Temperature < 0xbd) << 7) >> 7) <= (Temperature._0_1_ ^ 0x80))) {
    Temperature._0_1_ = 0xff;
    Temperature._1_1_ = 0xff;
    ErrorCode = '\x05';
  }
  else if (ErrorCode == '\x05') {
    ErrorCode = '\0';
  }
  DAPR = 6;
  return;
}



/* ========================================================================
 * _RESET   @ CODE:25b2
 */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */

void _RESET(void)

{
  char cVar1;
  undefined1 *puVar2;
  byte bVar3;
  byte *pbVar4;
  byte bVar5;
  byte bVar6;
  byte *pbVar7;
  byte *pbVar8;
  
  puVar2 = &DAT_INTMEM_7f;
  do {
    *puVar2 = 0;
    puVar2 = puVar2 + -1;
  } while (puVar2 != (undefined1 *)0x0);
  SP = 0x7c;
  pbVar7 = C51_InitTable;
  while( true ) {
    bVar3 = 1;
    bVar5 = *pbVar7;
    if (bVar5 == 0) break;
    bVar6 = bVar5 & 0x3f;
    pbVar8 = pbVar7 + 1;
    if (bVar6 >> 5 != 0) {
      bVar3 = bVar5 & 0x1f;
      bVar6 = pbVar7[1];
      pbVar8 = pbVar7 + 2;
      if (bVar6 != 0) {
        bVar3 = bVar3 + 1;
      }
    }
    pbVar7 = pbVar8;
    cVar1 = CARRY1(bVar5 & 0xc0,bVar5 & 0xc0) << 7;
    if ((bVar5 & 0x40) == 0) {
      pbVar4 = (byte *)*pbVar7;
      pbVar7 = pbVar7 + 1;
      do {
        bVar3 = *pbVar7;
        pbVar7 = pbVar7 + 1;
        if (cVar1 < '\0') {
          *(byte *)ZEXT12(pbVar4) = bVar3;
        }
        else {
          *pbVar4 = bVar3;
        }
        pbVar4 = pbVar4 + '\x01';
        bVar6 = bVar6 - 1;
      } while (bVar6 != 0);
    }
    else if (cVar1 < '\0') {
      do {
        bVar3 = *pbVar7;
        pbVar7 = pbVar7 + 1;
        pbVar4 = (byte *)((bVar3 & 0x7f) >> 3 | 0x20);
        bVar5 = *(byte *)((ushort)((bVar3 & 7) + 0xc) + 0x25e5);
        if ((char)bVar3 < '\0') {
          bVar5 = bVar5 | *pbVar4;
        }
        else {
          bVar5 = ~bVar5 & *pbVar4;
        }
        *pbVar4 = bVar5;
        bVar6 = bVar6 - 1;
      } while (bVar6 != 0);
    }
    else {
      pbVar8 = *(byte **)pbVar7;
      pbVar7 = pbVar7 + 2;
      do {
        do {
          bVar5 = *pbVar7;
          pbVar7 = pbVar7 + 1;
          *pbVar8 = bVar5;
          pbVar8 = pbVar8 + 1;
          bVar6 = bVar6 - 1;
        } while (bVar6 != 0);
        bVar3 = bVar3 - 1;
      } while (bVar3 != 0);
    }
  }
  main();
  return;
}



/* ========================================================================
 * Keil_LoadViaGenericPtr   @ CODE:263e
 */

/* WARNING: Unknown calling convention */
/* Keil C51 runtime helpers, 0x263E..0x273D - compiler library, not app code.
     0x263E  load a byte through a generic pointer R3:R2:R1
             R3 = memory type: 2 = XDATA, 3/4 = IDATA, 5 = CODE, else PDATA
     0x2659  ADD A to the byte at that pointer and store it back - this is
             what makes Service_EditByteParam's 'store 1 / store 0xFF' an
             increment and a decrement
     0x267D  unsigned 16x16 multiply,  R6:R7 = R6:R7 * R4:R5
     0x2691  unsigned 16/16 divide,    R6:R7 = quotient, R4:R5 = remainder
     0x26E6  signed wrapper around 0x2691, using F0 and ACC.7 for the signs
     0x271C  add B to the big-endian 16-bit value at DPTR
     0x2732  store R4,R5,R6,R7 to XDATA at DPTR
     0x273E  8-bit switch dispatch,  3-byte entries {hi, lo, case}
     0x2764  16-bit switch dispatch, 4-byte entries {hi, lo, B, A}
   
   memtype: 2 = XDATA, 0/1 = IDATA, 3 = PDATA, 5 = CODE. Only 2 is ever passed. */

byte Keil_LoadViaGenericPtr(byte memtype,ushort addr)

{
  byte *pbVar1;
  
  pbVar1 = (byte *)(addr >> 8);
  if (memtype == 2) {
    return *(byte *)CONCAT11((char)addr,pbVar1);
  }
  if ((1 < memtype) && (memtype != 4)) {
    if (3 < memtype) {
      return *(byte *)CONCAT11((char)addr,pbVar1);
    }
    return *(byte *)ZEXT12(pbVar1);
  }
  return *pbVar1;
}



/* ========================================================================
 * Keil_AddToViaGenericPtr   @ CODE:2659
 */

/* WARNING: Unknown calling convention */
/* Adds delta to the byte at the generic pointer and stores it back, so the
   callers' 'store 1' / 'store 0xFF' are really increment and decrement. */

char Keil_AddToViaGenericPtr(byte delta,byte memtype,ushort addr)

{
  char *pcVar1;
  char cVar2;
  char *pcVar3;
  
  pcVar1 = (char *)(addr >> 8);
  if (memtype == 2) {
    pcVar3 = (char *)CONCAT11((char)addr,pcVar1);
    cVar2 = *pcVar3 + delta;
    *pcVar3 = cVar2;
    return cVar2;
  }
  if ((1 < memtype) && (memtype != 4)) {
    if (3 < memtype) {
      return *(char *)CONCAT11((char)addr,pcVar1) + delta;
    }
    cVar2 = *(char *)ZEXT12(pcVar1);
    *(byte *)ZEXT12(pcVar1) = cVar2 + delta;
    return cVar2 + delta;
  }
  cVar2 = *pcVar1;
  *pcVar1 = delta + cVar2;
  return delta + cVar2;
}



/* ========================================================================
 * Keil_Mul16   @ CODE:267d
 */

/* WARNING: Unknown calling convention */

short Keil_Mul16(short a,short b)

{
  return a * b;
}



/* ========================================================================
 * Keil_UDiv16   @ CODE:2691
 */

/* WARNING: Unknown calling convention */
/* Quotient is returned in R6R7; the REMAINDER is left in R4R5. */

ushort Keil_UDiv16(ushort dividend,ushort divisor)

{
  char cVar1;
  ushort uVar2;
  char cVar3;
  byte bVar4;
  undefined1 uVar5;
  char cVar6;
  byte bVar7;
  char cVar8;
  byte bVar9;
  byte bVar10;
  byte bVar11;
  
  cVar8 = (char)(divisor >> 8);
  bVar4 = (byte)divisor;
  if (cVar8 != '\0') {
    uVar2 = divisor & 0xff;
    cVar6 = '\b';
    do {
      bVar9 = (byte)dividend;
      bVar4 = (byte)(dividend >> 8);
      bVar7 = bVar4 << 1 | CARRY1(bVar9,bVar9);
      dividend = CONCAT11(bVar7,bVar9 * '\x02');
      cVar1 = (char)(uVar2 >> 8);
      bVar10 = cVar1 << 1 | bVar4 >> 7;
      cVar3 = (char)uVar2;
      bVar4 = cVar8 - (((bVar7 < (byte)(cVar3 - (cVar1 >> 7))) << 7) >> 7);
      if (bVar10 >= bVar4) {
        dividend = CONCAT11(bVar7 - (cVar3 - (((bVar10 < bVar4) << 7) >> 7)),bVar9 * '\x02' + '\x01'
                           );
        bVar10 = bVar10 - bVar4;
      }
      uVar2 = CONCAT11(bVar10,cVar3);
      cVar6 = cVar6 + -1;
    } while (cVar6 != '\0');
    return dividend & 0xff;
  }
  bVar10 = (byte)(dividend >> 8);
  bVar9 = (byte)dividend;
  if (bVar10 != 0) {
    bVar7 = 0;
    bVar11 = bVar10;
    if (bVar4 != 0) {
      bVar11 = bVar10 / bVar4;
      bVar7 = bVar10 % bVar4;
    }
    cVar8 = OV;
    if (cVar8 != '\x01') {
      dividend = CONCAT11(bVar11,bVar9);
      cVar8 = '\b';
      do {
        while( true ) {
          bVar9 = (byte)dividend;
          uVar5 = (undefined1)(dividend >> 8);
          dividend = CONCAT11(uVar5,bVar9 * '\x02');
          bVar11 = bVar7 << 1 | CARRY1(bVar9,bVar9);
          bVar10 = bVar4;
          if (((char)bVar7 < '\0') || (bVar10 = bVar4 - ((char)bVar7 >> 7), bVar10 <= bVar11))
          break;
          cVar8 = cVar8 + -1;
          bVar7 = bVar11;
          if (cVar8 == '\0') {
            return dividend;
          }
        }
        bVar7 = bVar11 - bVar10;
        dividend = CONCAT11(uVar5,bVar9 * '\x02' + '\x01');
        cVar8 = cVar8 + -1;
      } while (cVar8 != '\0');
    }
    return dividend;
  }
  if (bVar4 != 0) {
    bVar9 = bVar9 / bVar4;
  }
  return (ushort)bVar9;
}



/* ========================================================================
 * Keil_SDiv16   @ CODE:26e6
 */

/* WARNING: Unknown calling convention */
/* Quotient is returned in R6R7; the remainder is left in R4R5. */

short Keil_SDiv16(short dividend,short divisor)

{
  byte bVar1;
  char cVar2;
  ushort uVar3;
  
  F0 = 0;
  if (divisor < 0) {
    bVar1 = F0;
    F0 = bVar1 ^ 1;
    divisor = CONCAT11(-((char)((ushort)divisor >> 8) - ((((char)divisor != '\0') << 7) >> 7)),
                       -(char)divisor);
  }
  if (dividend < 0) {
    bVar1 = F0;
    F0 = bVar1 ^ 1;
    uVar3 = Keil_UDiv16(CONCAT11(-((char)((ushort)dividend >> 8) -
                                  ((((char)dividend != '\0') << 7) >> 7)),-(char)dividend),divisor);
  }
  else {
    uVar3 = Keil_UDiv16(dividend,divisor);
  }
  cVar2 = F0;
  if (cVar2 != '\0') {
    uVar3 = CONCAT11(-((char)(uVar3 >> 8) - ((((char)uVar3 != '\0') << 7) >> 7)),-(char)uVar3);
  }
  return uVar3;
}



/* ========================================================================
 * Keil_Add8To16AtDptr   @ CODE:271c
 */

/* WARNING: Unknown calling convention */

void Keil_Add8To16AtDptr(ushort *dst,byte addend_hi,byte addend_lo)

{
  byte bVar1;
  char cVar2;
  byte *pbVar3;
  char *pcVar4;
  
  pbVar3 = (byte *)((short)dst + 1);
  bVar1 = *pbVar3;
  *pbVar3 = bVar1 + addend_lo;
  cVar2 = (char)((ushort)pbVar3 >> 8);
  if ((char)pbVar3 == '\0') {
    cVar2 = cVar2 + -1;
  }
  pcVar4 = (char *)CONCAT11(cVar2,(char)pbVar3 + -1);
  *pcVar4 = *pcVar4 + (addend_hi - ((CARRY1(bVar1,addend_lo) << 7) >> 7));
  return;
}



/* ========================================================================
 * Keil_Store32Xdata   @ CODE:2732
 */

/* WARNING: Unknown calling convention */

void Keil_Store32Xdata(uint *dst,uint value)

{
  *(char *)dst = (char)(value >> 0x18);
  *(char *)((short)dst + 1) = (char)(value >> 0x10);
  *(char *)((short)dst + 2) = (char)(value >> 8);
  *(char *)((short)dst + 3) = (char)value;
  return;
}



/* ========================================================================
 * Keil_SwitchDispatch   @ CODE:273e
 */

/* WARNING: Unknown calling convention */

void Keil_SwitchDispatch(byte caseValue)

{
  char *pcVar1;
  undefined1 uStackX_0;
  undefined1 in_stack_000000ff;
  
  for (pcVar1 = (char *)CONCAT11(uStackX_0,in_stack_000000ff);
      (*pcVar1 != '\0' || (pcVar1[1] != '\0')); pcVar1 = pcVar1 + 3) {
    if (pcVar1[2] == caseValue) goto LAB_CODE_274e;
  }
  pcVar1 = pcVar1 + 2;
LAB_CODE_274e:
                    /* WARNING: Could not recover jumptable at 0x2758. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)pcVar1)();
  return;
}



/* ========================================================================
 * Keil_SwitchDispatch16   @ CODE:2764
 */

/* WARNING: Unknown calling convention */
/* Keil_SwitchDispatch16 - 16-bit switch helper.  The table follows the LCALL
   inline; each entry is FOUR bytes {addr_hi, addr_lo, B_value, A_value},
   compared against B and A (here IRAM[0x39] and IRAM[0x3A]).  The list ends
   with 00 00 followed by the two-byte default address.
   Compare Keil_SwitchDispatch (0x273E), the 8-bit version with 3-byte entries. */

void Keil_SwitchDispatch16(byte keysLow,byte keysHigh)

{
  char *pcVar1;
  undefined1 uStackX_0;
  undefined1 in_stack_000000ff;
  
  for (pcVar1 = (char *)CONCAT11(uStackX_0,in_stack_000000ff);
      (*pcVar1 != '\0' || (pcVar1[1] != '\0')); pcVar1 = pcVar1 + 4) {
    if ((pcVar1[2] == keysHigh) && (pcVar1[3] == keysLow)) goto LAB_CODE_2774;
  }
  pcVar1 = pcVar1 + 2;
LAB_CODE_2774:
                    /* WARNING: Could not recover jumptable at 0x277e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)pcVar1)();
  return;
}




/* dgplus.h - shared declarations for the reconstructed source.
 *
 * The firmware was built with Keil C51 and the reconstruction is written in
 * that dialect. SDCC uses different spellings for the same concepts, so the
 * declarations below are emitted both ways and selected with __SDCC. The two
 * branches describe exactly the same memory map.
 *
 * Addresses are the real ones, so this doubles as the memory map.
 */

#ifndef DGPLUS_H
#define DGPLUS_H

/* ----- dialect ----------------------------------------------------- */
/* NOTE: no 'bit' locals or parameters anywhere in this reconstruction.
 * The firmware owns every bit-addressable byte, IRAM 0x20-0x2F, so SDCC has
 * nowhere to put bit variables of its own - it puts them at 0x20 regardless,
 * on top of Want_Abluft and its neighbours. Simulation caught that as the
 * extract fan coming on by itself once the ADC cycle completed. Everything
 * that would naturally be a bit is an unsigned char holding 0 or 1.
 *
 * The original does pass these in bit space; that part of its calling
 * convention is not reproducible here.
 */
#ifdef __SDCC
#  define bit        __bit
#  define data       __data
#  define idata      __idata
#  define xdata      __xdata
#  define code       __code
#  define ISR(n)     __interrupt(n)
#else
#  define ISR(n)     interrupt n
#endif

/* A 16-bit value stored BIG-ENDIAN, high byte first.
 *
 * Everything that survives a power cut must use this rather than a plain int.
 * Keil C51 stores integers big-endian and SDCC stores them little-endian, so a
 * plain int is written one way round by the original firmware and the other
 * way round by this reconstruction - and the battery-backed NVRAM keeps
 * whichever got there last. The user's setpoint would come back as a
 * different temperature after a firmware change.
 *
 * Working variables are exempt: they are rebuilt from the initialisation
 * table on every reset, so only self-consistency matters for them, and
 * leaving them as plain ints keeps the code readable.
 */
typedef struct {
    unsigned char hi;
    unsigned char lo;
} be16;

#define BE16(x)             (((unsigned int)(x).hi << 8) | (x).lo)
#define BE16_SET(x, v)      do {                                \
        unsigned int be16_v_ = (v);                             \
        (x).hi = (unsigned char)(be16_v_ >> 8);                 \
        (x).lo = (unsigned char)(be16_v_);                      \
    } while (0)

/* One programme record in the TimeKeeper, 5 bytes. */
typedef struct {
    be16          on_time;      /* minutes since midnight, big-endian */
    be16          off_time;
    unsigned char fragrance;
} SteamProgramme;


/* ----- special function registers ---------------------------------- */
#ifdef __SDCC
/* SDCC ships a Siemens header that agrees with the corrected C515 map on
 * every register this firmware touches. Do NOT substitute regc515c.h. */
#  include <mcs51/sab80515.h>
SFR(SYSCON, 0xB1);      /* present on the C515, absent from sab80515.h */
#else
sfr   P0         = 0x80;
sfr   SP         = 0x81;
sfr   DPL        = 0x82;
sfr   DPH        = 0x83;
sfr   PCON       = 0x87;
sfr   TCON       = 0x88;
sfr   TMOD       = 0x89;
sfr   TL0        = 0x8A;
sfr   TL1        = 0x8B;
sfr   TH0        = 0x8C;
sfr   TH1        = 0x8D;
sfr   P1         = 0x90;
sfr   SCON       = 0x98;
sfr   SBUF       = 0x99;
sfr   P2         = 0xA0;
sfr   IEN0       = 0xA8;
sfr   IP0        = 0xA9;
sfr   P3         = 0xB0;
sfr   SYSCON     = 0xB1;
sfr   IEN1       = 0xB8;
sfr   IP1        = 0xB9;
sfr   IRCON      = 0xC0;
sfr   CCEN       = 0xC1;
sfr   CCL1       = 0xC2;
sfr   CCH1       = 0xC3;
sfr   CCL2       = 0xC4;
sfr   CCH2       = 0xC5;
sfr   CCL3       = 0xC6;
sfr   CCH3       = 0xC7;
sfr   T2CON      = 0xC8;
sfr   CRCL       = 0xCA;
sfr   CRCH       = 0xCB;
sfr   TL2        = 0xCC;
sfr   TH2        = 0xCD;
sfr   PSW        = 0xD0;
sfr   ADCON      = 0xD8;
sfr   ADDAT      = 0xD9;
sfr   DAPR       = 0xDA;
sfr   P6         = 0xDB;
sfr   ACC        = 0xE0;
sfr   P4         = 0xE8;
sfr   B          = 0xF0;
sfr   P5         = 0xF8;
#endif

#ifndef __SDCC
sbit  P0_0         = 0x80;
sbit  P0_1         = 0x81;
sbit  P0_2         = 0x82;
sbit  P0_3         = 0x83;
sbit  P0_4         = 0x84;
sbit  P0_5         = 0x85;
sbit  P0_6         = 0x86;
sbit  P0_7         = 0x87;
sbit  IT0          = 0x88;
sbit  IE0          = 0x89;
sbit  IT1          = 0x8A;
sbit  IE1          = 0x8B;
sbit  TR0          = 0x8C;
sbit  TF0          = 0x8D;
sbit  TR1          = 0x8E;
sbit  TF1          = 0x8F;
sbit  P1_0         = 0x90;
sbit  P1_1         = 0x91;
sbit  P1_2         = 0x92;
sbit  P1_3         = 0x93;
sbit  P1_4         = 0x94;
sbit  P1_5         = 0x95;
sbit  P1_6         = 0x96;
sbit  P1_7         = 0x97;
sbit  RI           = 0x98;
sbit  TI           = 0x99;
sbit  RB8          = 0x9A;
sbit  TB8          = 0x9B;
sbit  REN          = 0x9C;
sbit  SM2          = 0x9D;
sbit  SM1          = 0x9E;
sbit  SM0          = 0x9F;
sbit  P2_0         = 0xA0;
sbit  P2_1         = 0xA1;
sbit  P2_2         = 0xA2;
sbit  P2_3         = 0xA3;
sbit  P2_4         = 0xA4;
sbit  P2_5         = 0xA5;
sbit  P2_6         = 0xA6;
sbit  P2_7         = 0xA7;
sbit  EX0          = 0xA8;
sbit  ET0          = 0xA9;
sbit  EX1          = 0xAA;
sbit  ET1          = 0xAB;
sbit  ES           = 0xAC;
sbit  ET2          = 0xAD;
sbit  WDT          = 0xAE;
sbit  EAL          = 0xAF;
sbit  RXD          = 0xB0;
sbit  TXD          = 0xB1;
sbit  INT0         = 0xB2;
sbit  INT1         = 0xB3;
sbit  T0           = 0xB4;
sbit  T1           = 0xB5;
sbit  WR           = 0xB6;
sbit  RD           = 0xB7;
sbit  EADC         = 0xB8;
sbit  EX2          = 0xB9;
sbit  EX3          = 0xBA;
sbit  EX4          = 0xBB;
sbit  EX5          = 0xBC;
sbit  EX6          = 0xBD;
sbit  SWDT         = 0xBE;
sbit  EXEN2        = 0xBF;
sbit  IADC         = 0xC0;
sbit  IEX2         = 0xC1;
sbit  IEX3         = 0xC2;
sbit  IEX4         = 0xC3;
sbit  IEX5         = 0xC4;
sbit  IEX6         = 0xC5;
sbit  TF2          = 0xC6;
sbit  EXF2         = 0xC7;
sbit  T2I0         = 0xC8;
sbit  T2I1         = 0xC9;
sbit  T2CM         = 0xCA;
sbit  T2R0         = 0xCB;
sbit  T2R1         = 0xCC;
sbit  I2FR         = 0xCD;
sbit  I3FR         = 0xCE;
sbit  T2PS         = 0xCF;
sbit  P            = 0xD0;
sbit  F1           = 0xD1;
sbit  OV           = 0xD2;
sbit  RS0          = 0xD3;
sbit  RS1          = 0xD4;
sbit  F0           = 0xD5;
sbit  AC           = 0xD6;
sbit  CY           = 0xD7;
sbit  MX0          = 0xD8;
sbit  MX1          = 0xD9;
sbit  MX2          = 0xDA;
sbit  ADM          = 0xDB;
sbit  BSY          = 0xDC;
sbit  ADCON_5      = 0xDD;
sbit  CLK          = 0xDE;
sbit  BD           = 0xDF;
sbit  ACC_0        = 0xE0;
sbit  ACC_1        = 0xE1;
sbit  ACC_2        = 0xE2;
sbit  ACC_3        = 0xE3;
sbit  ACC_4        = 0xE4;
sbit  ACC_5        = 0xE5;
sbit  ACC_6        = 0xE6;
sbit  ACC_7        = 0xE7;
sbit  P4_0         = 0xE8;
sbit  P4_1         = 0xE9;
sbit  P4_2         = 0xEA;
sbit  P4_3         = 0xEB;
sbit  P4_4         = 0xEC;
sbit  P4_5         = 0xED;
sbit  P4_6         = 0xEE;
sbit  P4_7         = 0xEF;
sbit  B_0          = 0xF0;
sbit  B_1          = 0xF1;
sbit  B_2          = 0xF2;
sbit  B_3          = 0xF3;
sbit  B_4          = 0xF4;
sbit  B_5          = 0xF5;
sbit  B_6          = 0xF6;
sbit  B_7          = 0xF7;
sbit  P5_0         = 0xF8;
sbit  P5_1         = 0xF9;
sbit  P5_2         = 0xFA;
sbit  P5_3         = 0xFB;
sbit  P5_4         = 0xFC;
sbit  P5_5         = 0xFD;
sbit  P5_6         = 0xFE;
sbit  P5_7         = 0xFF;
#endif

/* ----- bit flags, IRAM 0x20-0x26 ------------------------------------ */
#ifdef __SDCC
__bit __at (0x00) Req_P4_2_Option_On;
#else
sbit  Req_P4_2_Option_On         = 0x00;
#endif
#ifdef __SDCC
__bit __at (0x01) Led_Hand;
#else
sbit  Led_Hand                   = 0x01;
#endif
#ifdef __SDCC
__bit __at (0x02) Want_Abluft;
#else
sbit  Want_Abluft                = 0x02;
#endif
#ifdef __SDCC
__bit __at (0x03) Want_Heater_ServiceMode;
#else
sbit  Want_Heater_ServiceMode    = 0x03;
#endif
#ifdef __SDCC
__bit __at (0x04) Req_P4_4_On;
#else
sbit  Req_P4_4_On                = 0x04;
#endif
#ifdef __SDCC
__bit __at (0x05) SteamDemand;
#else
sbit  SteamDemand                = 0x05;
#endif
#ifdef __SDCC
__bit __at (0x06) Req_P4_7_Heater_On;
#else
sbit  Req_P4_7_Heater_On         = 0x06;
#endif
#ifdef __SDCC
__bit __at (0x07) Led_Temperatur;
#else
sbit  Led_Temperatur             = 0x07;
#endif
#ifdef __SDCC
__bit __at (0x08) Tick_1Hz_Blink;
#else
sbit  Tick_1Hz_Blink             = 0x08;
#endif
#ifdef __SDCC
__bit __at (0x09) Led_Automatik;
#else
sbit  Led_Automatik              = 0x09;
#endif
#ifdef __SDCC
__bit __at (0x0A) Want_Light_Panel;
#else
sbit  Want_Light_Panel           = 0x0A;
#endif
#ifdef __SDCC
__bit __at (0x0B) Want_OptionRelay;
#else
sbit  Want_OptionRelay           = 0x0B;
#endif
#ifdef __SDCC
__bit __at (0x0C) Led_Raute;
#else
sbit  Led_Raute                  = 0x0C;
#endif
#ifdef __SDCC
__bit __at (0x0D) Led_Duft;
#else
sbit  Led_Duft                   = 0x0D;
#endif
#ifdef __SDCC
__bit __at (0x0E) Req_P4_0_Pump_On;
#else
sbit  Req_P4_0_Pump_On           = 0x0E;
#endif
#ifdef __SDCC
__bit __at (0x0F) Led_Uhrzeit;
#else
sbit  Led_Uhrzeit                = 0x0F;
#endif
#ifdef __SDCC
__bit __at (0x10) Req_P4_1_Unused_Off;
#else
sbit  Req_P4_1_Unused_Off        = 0x10;
#endif
#ifdef __SDCC
__bit __at (0x11) Req_P4_5_Abluft_Off;
#else
sbit  Req_P4_5_Abluft_Off        = 0x11;
#endif
#ifdef __SDCC
__bit __at (0x12) Want_FragrancePump;
#else
sbit  Want_FragrancePump         = 0x12;
#endif
#ifdef __SDCC
__bit __at (0x13) Want_P4_4_ServiceMode;
#else
sbit  Want_P4_4_ServiceMode      = 0x13;
#endif
#ifdef __SDCC
__bit __at (0x14) Req_P4_6_Steam_Off;
#else
sbit  Req_P4_6_Steam_Off         = 0x14;
#endif
#ifdef __SDCC
__bit __at (0x15) In_P3_0_Loopback;
#else
sbit  In_P3_0_Loopback           = 0x15;
#endif
#ifdef __SDCC
__bit __at (0x16) Dead_Bit16;
#else
sbit  Dead_Bit16                 = 0x16;
#endif
#ifdef __SDCC
__bit __at (0x17) In_ServiceModeSelected;
#else
sbit  In_ServiceModeSelected     = 0x17;
#endif
#ifdef __SDCC
__bit __at (0x18) Req_P4_3_Light_Off;
#else
sbit  Req_P4_3_Light_Off         = 0x18;
#endif
#ifdef __SDCC
__bit __at (0x19) Req_P4_2_Option_Off;
#else
sbit  Req_P4_2_Option_Off        = 0x19;
#endif
#ifdef __SDCC
__bit __at (0x1A) Tick_5s_Alternate;
#else
sbit  Tick_5s_Alternate          = 0x1A;
#endif
#ifdef __SDCC
__bit __at (0x1B) Tick_100ms_RepeatPhase;
#else
sbit  Tick_100ms_RepeatPhase     = 0x1B;
#endif
#ifdef __SDCC
__bit __at (0x1C) Prog_FragranceEnabled;
#else
sbit  Prog_FragranceEnabled      = 0x1C;
#endif
#ifdef __SDCC
__bit __at (0x1D) Tick_25ms;
#else
sbit  Tick_25ms                  = 0x1D;
#endif
#ifdef __SDCC
__bit __at (0x1E) Req_P4_4_Off;
#else
sbit  Req_P4_4_Off               = 0x1E;
#endif
#ifdef __SDCC
__bit __at (0x1F) Led_Abluft;
#else
sbit  Led_Abluft                 = 0x1F;
#endif
#ifdef __SDCC
__bit __at (0x20) Req_P4_7_Heater_Off;
#else
sbit  Req_P4_7_Heater_Off        = 0x20;
#endif
#ifdef __SDCC
__bit __at (0x21) Req_P4_1_Unused_On;
#else
sbit  Req_P4_1_Unused_On         = 0x21;
#endif
#ifdef __SDCC
__bit __at (0x22) Req_P4_5_Abluft_On;
#else
sbit  Req_P4_5_Abluft_On         = 0x22;
#endif
#ifdef __SDCC
__bit __at (0x23) In_ExtLightSwitchToggle;
#else
sbit  In_ExtLightSwitchToggle    = 0x23;
#endif
#ifdef __SDCC
__bit __at (0x24) In_P1_0_SafetyChain;
#else
sbit  In_P1_0_SafetyChain        = 0x24;
#endif
#ifdef __SDCC
__bit __at (0x25) Req_P4_6_Steam_On;
#else
sbit  Req_P4_6_Steam_On          = 0x25;
#endif
#ifdef __SDCC
__bit __at (0x26) Led_Licht;
#else
sbit  Led_Licht                  = 0x26;
#endif
#ifdef __SDCC
__bit __at (0x27) Req_P4_3_Light_On;
#else
sbit  Req_P4_3_Light_On          = 0x27;
#endif
#ifdef __SDCC
__bit __at (0x28) Req_P4_0_Pump_Off;
#else
sbit  Req_P4_0_Pump_Off          = 0x28;
#endif
#ifdef __SDCC
__bit __at (0x29) DuftScreenActive;
#else
sbit  DuftScreenActive           = 0x29;
#endif
#ifdef __SDCC
__bit __at (0x2A) Blink_ColonOff;
#else
sbit  Blink_ColonOff             = 0x2A;
#endif
#ifdef __SDCC
__bit __at (0x2B) In_P1_2_EdgeState;
#else
sbit  In_P1_2_EdgeState          = 0x2B;
#endif
#ifdef __SDCC
__bit __at (0x2C) Heat_HystA;
#else
sbit  Heat_HystA                 = 0x2C;
#endif
#ifdef __SDCC
__bit __at (0x2D) Heat_HystB;
#else
sbit  Heat_HystB                 = 0x2D;
#endif
#ifdef __SDCC
__bit __at (0x2E) Dead_Bit2E;
#else
sbit  Dead_Bit2E                 = 0x2E;
#endif
#ifdef __SDCC
__bit __at (0x2F) ToggleHelper_Result;
#else
sbit  ToggleHelper_Result        = 0x2F;
#endif
#ifdef __SDCC
__bit __at (0x30) Scratch_Bool;
#else
sbit  Scratch_Bool               = 0x30;
#endif
#ifdef __SDCC
__bit __at (0x31) I2C_SendNackOrBit;
#else
sbit  I2C_SendNackOrBit          = 0x31;
#endif
#ifdef __SDCC
__bit __at (0x32) Eep_BitValue;
#else
sbit  Eep_BitValue               = 0x32;
#endif
#ifdef __SDCC
__bit __at (0x33) Panel_I2C_BitValue;
#else
sbit  Panel_I2C_BitValue         = 0x33;
#endif

/* ----- internal RAM ------------------------------------------------- */
#ifdef __SDCC
__data __at (0x08) unsigned char KeyRepeat_SubCount;
#else
data   unsigned char    KeyRepeat_SubCount         _at_ 0x08;
#endif
#ifdef __SDCC
__data __at (0x09) int AutoKeyHold;
#else
data   int              AutoKeyHold                _at_ 0x09;
#endif
#ifdef __SDCC
__data __at (0x0B) int PumpDoseCount;
#else
data   int              PumpDoseCount              _at_ 0x0B;
#endif
#ifdef __SDCC
__data __at (0x0D) int FragrancePeriod;
#else
data   int              FragrancePeriod            _at_ 0x0D;
#endif
#ifdef __SDCC
__data __at (0x0F) unsigned char Dead_Iram0F;
#else
data   unsigned char    Dead_Iram0F                _at_ 0x0F;
#endif
#ifdef __SDCC
__data __at (0x10) unsigned char Dead_Iram10;
#else
data   unsigned char    Dead_Iram10                _at_ 0x10;
#endif
#ifdef __SDCC
__data __at (0x11) unsigned char Defaults_StepCount;
#else
data   unsigned char    Defaults_StepCount         _at_ 0x11;
#endif
#ifdef __SDCC
__data __at (0x12) int AbluftRunOnA;
#else
data   int              AbluftRunOnA               _at_ 0x12;
#endif
#ifdef __SDCC
__data __at (0x14) int AbluftRunOnB;
#else
data   int              AbluftRunOnB               _at_ 0x14;
#endif
#ifdef __SDCC
__data __at (0x16) unsigned char KeysNew_S21;
#else
data   unsigned char    KeysNew_S21                _at_ 0x16;
#endif
#ifdef __SDCC
__data __at (0x17) unsigned char KeysNew_S20;
#else
data   unsigned char    KeysNew_S20                _at_ 0x17;
#endif
#ifdef __SDCC
__data __at (0x18) unsigned int KeysStable;
#else
data   unsigned int    KeysStable                 _at_ 0x18;
#endif
#ifdef __SDCC
__data __at (0x1A) unsigned int KeysPrev;
#else
data   unsigned int    KeysPrev                   _at_ 0x1A;
#endif
#ifdef __SDCC
__data __at (0x1C) unsigned char Dead_Iram1C;
#else
data   unsigned char    Dead_Iram1C                _at_ 0x1C;
#endif
#ifdef __SDCC
__data __at (0x1D) unsigned char Dead_Iram1D;
#else
data   unsigned char    Dead_Iram1D                _at_ 0x1D;
#endif
#ifdef __SDCC
__data __at (0x1E) unsigned char Dead_Iram1E;
#else
data   unsigned char    Dead_Iram1E                _at_ 0x1E;
#endif
#ifdef __SDCC
__data __at (0x1F) unsigned char Dead_Iram1F;
#else
data   unsigned char    Dead_Iram1F                _at_ 0x1F;
#endif
#ifdef __SDCC
__data __at (0x27) unsigned char Tick_SubCount;
#else
data   unsigned char    Tick_SubCount              _at_ 0x27;
#endif
#ifdef __SDCC
__data __at (0x28) unsigned char Div_1Hz;
#else
data   unsigned char    Div_1Hz                    _at_ 0x28;
#endif
#ifdef __SDCC
__data __at (0x29) unsigned char Div_5s;
#else
data   unsigned char    Div_5s                     _at_ 0x29;
#endif
#ifdef __SDCC
__data __at (0x2A) unsigned char Div_FastRepeat;
#else
data   unsigned char    Div_FastRepeat             _at_ 0x2A;
#endif
#ifdef __SDCC
__data __at (0x2B) unsigned char ServiceMenuIndex;
#else
data   unsigned char    ServiceMenuIndex           _at_ 0x2B;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x2C) Ptr_RtcCtl;
#else
xdata  unsigned char * data Ptr_RtcCtl _at_ 0x2C;
#endif
#ifdef __SDCC
__data __at (0x2E) unsigned char RauteLedFlashTimer;
#else
data   unsigned char    RauteLedFlashTimer         _at_ 0x2E;
#endif
#ifdef __SDCC
__data __at (0x2F) unsigned char I2C_ShiftScratch;
#else
data   unsigned char    I2C_ShiftScratch           _at_ 0x2F;
#endif
#ifdef __SDCC
__data __at (0x30) int Dead_Iram30;
#else
data   int              Dead_Iram30                _at_ 0x30;
#endif
#ifdef __SDCC
__data __at (0x32) unsigned char I2C_RxByte;
#else
data   unsigned char    I2C_RxByte                 _at_ 0x32;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x33) Ptr_Setpoint;
#else
xdata  unsigned char * data Ptr_Setpoint _at_ 0x33;
#endif
#ifdef __SDCC
__data __at (0x35) int DispValue;
#else
data   int              DispValue                  _at_ 0x35;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x37) Ptr_Nvram0791;
#else
xdata  unsigned char * data Ptr_Nvram0791 _at_ 0x37;
#endif
#ifdef __SDCC
__data __at (0x39) unsigned int Keys;
#else
data   unsigned int    Keys                       _at_ 0x39;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x3B) Ptr_RtcMin;
#else
xdata  unsigned char * data Ptr_RtcMin _at_ 0x3B;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x3D) Ptr_RtcHour;
#else
xdata  unsigned char * data Ptr_RtcHour _at_ 0x3D;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x3F) Ptr_RtcMonth;
#else
xdata  unsigned char * data Ptr_RtcMonth _at_ 0x3F;
#endif
#ifdef __SDCC
__xdata SteamProgramme * __data __at (0x41) Ptr_Prog;
#else
xdata  SteamProgramme * data Ptr_Prog _at_ 0x41;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x43) Ptr_RtcYear;
#else
xdata  unsigned char * data Ptr_RtcYear _at_ 0x43;
#endif
#ifdef __SDCC
__data __at (0x45) unsigned char ErrorCode;
#else
data   unsigned char    ErrorCode                  _at_ 0x45;
#endif
#ifdef __SDCC
__data __at (0x46) unsigned char P1_1_DebounceState;
#else
data   unsigned char    P1_1_DebounceState         _at_ 0x46;
#endif
#ifdef __SDCC
__data __at (0x47) unsigned char LedMatrixIdx_Row1or2;
#else
data   unsigned char    LedMatrixIdx_Row1or2       _at_ 0x47;
#endif
#ifdef __SDCC
__data __at (0x48) unsigned char LedMatrixIdx_Row3;
#else
data   unsigned char    LedMatrixIdx_Row3          _at_ 0x48;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x49) Ptr_RtcDay;
#else
xdata  unsigned char * data Ptr_RtcDay _at_ 0x49;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x4B) Ptr_AutoMode;
#else
xdata  unsigned char * data Ptr_AutoMode _at_ 0x4B;
#endif
#ifdef __SDCC
__data __at (0x4D) int Setpoint;
#else
data   int              Setpoint                   _at_ 0x4D;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x4F) Ptr_FragAmount;
#else
xdata  unsigned char * data Ptr_FragAmount _at_ 0x4F;
#endif
#ifdef __SDCC
__data __at (0x51) int Temperature;
#else
data   int              Temperature                _at_ 0x51;
#endif
#ifdef __SDCC
__data __at (0x53) unsigned char Dead_Iram53;
#else
data   unsigned char    Dead_Iram53                _at_ 0x53;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x54) Ptr_RtcDate;
#else
xdata  unsigned char * data Ptr_RtcDate _at_ 0x54;
#endif
#ifdef __SDCC
__xdata unsigned char * __data __at (0x56) Ptr_RtcSec;
#else
xdata  unsigned char * data Ptr_RtcSec _at_ 0x56;
#endif
#ifdef __SDCC
__data __at (0x59) unsigned char Dead_Iram59;
#else
data   unsigned char    Dead_Iram59                _at_ 0x59;
#endif
#ifdef __SDCC
__data __at (0x5A) unsigned char Panel_I2C_AckBit;
#else
data   unsigned char    Panel_I2C_AckBit           _at_ 0x5A;
#endif
#ifdef __SDCC
__data __at (0x5B) int KeyHoldCount;
#else
data   int              KeyHoldCount               _at_ 0x5B;
#endif
#ifdef __SDCC
__data __at (0x5E) unsigned char P1_1_Prev;
#else
data   unsigned char    P1_1_Prev                  _at_ 0x5E;
#endif
#ifdef __SDCC
__data __at (0x5F) unsigned char P1_1_Last;
#else
data   unsigned char    P1_1_Last                  _at_ 0x5F;
#endif
#ifdef __SDCC
__data __at (0x60) unsigned char P3_4_Prev;
#else
data   unsigned char    P3_4_Prev                  _at_ 0x60;
#endif
#ifdef __SDCC
__data __at (0x61) unsigned char P3_4_Last;
#else
data   unsigned char    P3_4_Last                  _at_ 0x61;
#endif
#ifdef __SDCC
__data __at (0x62) unsigned char P1_0_Prev;
#else
data   unsigned char    P1_0_Prev                  _at_ 0x62;
#endif
#ifdef __SDCC
__data __at (0x63) unsigned char P1_0_Last;
#else
data   unsigned char    P1_0_Last                  _at_ 0x63;
#endif
#ifdef __SDCC
__data __at (0x64) unsigned char P1_2_Prev;
#else
data   unsigned char    P1_2_Prev                  _at_ 0x64;
#endif
#ifdef __SDCC
__data __at (0x65) unsigned char P1_2_Last;
#else
data   unsigned char    P1_2_Last                  _at_ 0x65;
#endif
#ifdef __SDCC
__data __at (0x66) int Heat_CycleCount;
#else
data   int              Heat_CycleCount            _at_ 0x66;
#endif
#ifdef __SDCC
__data __at (0x68) int Heat_OnTime;
#else
data   int              Heat_OnTime                _at_ 0x68;
#endif
#ifdef __SDCC
__data __at (0x6A) int Dead_HeatVar;
#else
data   int              Dead_HeatVar               _at_ 0x6A;
#endif
#ifdef __SDCC
__data __at (0x6C) int Heat_Integral;
#else
data   int              Heat_Integral              _at_ 0x6C;
#endif
#ifdef __SDCC
__data __at (0x6E) int Heat_Error;
#else
data   int              Heat_Error                 _at_ 0x6E;
#endif
#ifdef __SDCC
__data __at (0x70) int Heat_Target;
#else
data   int              Heat_Target                _at_ 0x70;
#endif
#ifdef __SDCC
__data __at (0x72) unsigned char ToggleHelper_CountA;
#else
data   unsigned char    ToggleHelper_CountA        _at_ 0x72;
#endif
#ifdef __SDCC
__data __at (0x73) unsigned char ToggleHelper_CountB;
#else
data   unsigned char    ToggleHelper_CountB        _at_ 0x73;
#endif
#ifdef __SDCC
__data __at (0x74) int Scratch16;
#else
data   int              Scratch16                  _at_ 0x74;
#endif
#ifdef __SDCC
__data __at (0x76) unsigned char Scratch76;
#else
data   unsigned char    Scratch76                  _at_ 0x76;
#endif
#ifdef __SDCC
__data __at (0x77) unsigned char OverlayGap_77;
#else
data   unsigned char    OverlayGap_77              _at_ 0x77;
#endif
#ifdef __SDCC
__data __at (0x78) unsigned char Service_MaxValue;
#else
data   unsigned char    Service_MaxValue           _at_ 0x78;
#endif
#ifdef __SDCC
__data __at (0x79) unsigned char OverlayGap_79;
#else
data   unsigned char    OverlayGap_79              _at_ 0x79;
#endif
#ifdef __SDCC
__data __at (0x7A) unsigned char OverlayGap_7A;
#else
data   unsigned char    OverlayGap_7A              _at_ 0x7A;
#endif
#ifdef __SDCC
__data __at (0x7B) unsigned char Eep_SavedR7;
#else
data   unsigned char    Eep_SavedR7                _at_ 0x7B;
#endif
#ifdef __SDCC
__data __at (0x7C) unsigned char Eep_SavedR5;
#else
data   unsigned char    Eep_SavedR5                _at_ 0x7C;
#endif

#ifdef __SDCC
__data __at (0x58) unsigned char UiState;       /* enum UiStateValue   */
__data __at (0x5D) unsigned char ScreenNum;     /* enum ScreenNumValue */
#else
data   unsigned char     UiState                    _at_ 0x58;   /* enum UiStateValue   */
data   unsigned char     ScreenNum                  _at_ 0x5D;   /* enum ScreenNumValue */
#endif

/* ----- external RAM: the M48T02 TimeKeeper -------------------------- */
#ifdef __SDCC
__xdata __at (0x0000) unsigned char Relay_Shadow;
#else
xdata  unsigned char    Relay_Shadow               _at_ 0x0000;
#endif
#ifdef __SDCC
__xdata __at (0x0001) unsigned char Dead_Xdata0001;
#else
xdata  unsigned char    Dead_Xdata0001             _at_ 0x0001;
#endif
#ifdef __SDCC
__xdata __at (0x0005) unsigned char Opt_HashTogglesP4_2;
#else
xdata  unsigned char    Opt_HashTogglesP4_2        _at_ 0x0005;
#endif
#ifdef __SDCC
__xdata __at (0x0006) unsigned char Opt_P4_4_Hysteresis;
#else
xdata  unsigned char    Opt_P4_4_Hysteresis        _at_ 0x0006;
#endif
#ifdef __SDCC
__xdata __at (0x0007) unsigned char Nvram_ValidFlag;  /* enum UiStateValue */   /* enum UiStateValue */
#else
xdata  unsigned char    Nvram_ValidFlag            _at_ 0x0007;  /* enum UiStateValue */
#endif
#ifdef __SDCC
__xdata __at (0x0008) unsigned char Opt_PumpDoseTime;
#else
xdata  unsigned char    Opt_PumpDoseTime           _at_ 0x0008;
#endif
#ifdef __SDCC
__xdata __at (0x0009) unsigned char Relay_ShadowInv;
#else
xdata  unsigned char    Relay_ShadowInv            _at_ 0x0009;
#endif
#ifdef __SDCC
__xdata __at (0x000A) unsigned char TempCalTrim;
#else
xdata  unsigned char    TempCalTrim                _at_ 0x000A;
#endif
#ifdef __SDCC
__xdata __at (0x000B) unsigned char Dead_SkippedServiceParam;
#else
xdata  unsigned char    Dead_SkippedServiceParam   _at_ 0x000B;
#endif
#ifdef __SDCC
__xdata __at (0x000C) int Light_TimerA;
#else
xdata  int              Light_TimerA               _at_ 0x000C;
#endif
#ifdef __SDCC
__xdata __at (0x000E) int Light_TimerB;
#else
xdata  int              Light_TimerB               _at_ 0x000E;
#endif
#ifdef __SDCC
__xdata __at (0x0010) unsigned char Prog_EditIndex;
#else
xdata  unsigned char    Prog_EditIndex             _at_ 0x0010;
#endif
#ifdef __SDCC
__xdata __at (0x0011) unsigned char Prog_EditStep;
#else
xdata  unsigned char    Prog_EditStep              _at_ 0x0011;
#endif
#ifdef __SDCC
__xdata __at (0x0012) int Setpoint_EditBuf;
#else
xdata  int              Setpoint_EditBuf           _at_ 0x0012;
#endif
#ifdef __SDCC
__xdata __at (0x0014) int Clock_EditBuf;
#else
xdata  int              Clock_EditBuf              _at_ 0x0014;
#endif
#ifdef __SDCC
__xdata __at (0x0016) int Fragrance_Amount;
#else
xdata  int              Fragrance_Amount           _at_ 0x0016;
#endif
#ifdef __SDCC
__xdata __at (0x0018) int Prog_TimeFloor;
#else
xdata  int              Prog_TimeFloor             _at_ 0x0018;
#endif
#ifdef __SDCC
__xdata __at (0x001A) int Fragrance_EditBuf;
#else
xdata  int              Fragrance_EditBuf          _at_ 0x001A;
#endif
#ifdef __SDCC
__xdata __at (0x001C) unsigned char Disp_Digit[4];
#else
xdata  unsigned char    Disp_Digit[4]              _at_ 0x001C;
#endif
#ifdef __SDCC
__xdata __at (0x0020) unsigned char LedByte_Slave22;
#else
xdata  unsigned char    LedByte_Slave22            _at_ 0x0020;
#endif
#ifdef __SDCC
__xdata __at (0x0021) unsigned char LedByte_Slave21;
#else
xdata  unsigned char    LedByte_Slave21            _at_ 0x0021;
#endif
#ifdef __SDCC
__xdata __at (0x0022) unsigned char LedByte_Slave23;
#else
xdata  unsigned char    LedByte_Slave23            _at_ 0x0022;
#endif
#ifdef __SDCC
__xdata __at (0x0023) int Loopback_LowCount;
#else
xdata  int              Loopback_LowCount          _at_ 0x0023;
#endif
#ifdef __SDCC
__xdata __at (0x0025) int RunMode;
#else
xdata  int              RunMode                    _at_ 0x0025;
#endif
#ifdef __SDCC
__xdata __at (0x0027) int FactoryTest_Step;
#else
xdata  int              FactoryTest_Step           _at_ 0x0027;
#endif
#ifdef __SDCC
__xdata __at (0x0029) int Dead_TestCounter;
#else
xdata  int              Dead_TestCounter           _at_ 0x0029;
#endif
#ifdef __SDCC
__xdata __at (0x002B) int Loopback_HighCount;
#else
xdata  int              Loopback_HighCount         _at_ 0x002B;
#endif
#ifdef __SDCC
__xdata __at (0x002D) int Adc_Accum;
#else
xdata  int              Adc_Accum                  _at_ 0x002D;
#endif
#ifdef __SDCC
__xdata __at (0x002F) unsigned char Adc_SampleCount;
#else
xdata  unsigned char    Adc_SampleCount            _at_ 0x002F;
#endif
#ifdef __SDCC
__xdata __at (0x0030) int Temp_Linearised;
#else
xdata  int              Temp_Linearised            _at_ 0x0030;
#endif
#ifdef __SDCC
__xdata __at (0x0032) int Dead_TempVar;
#else
xdata  int              Dead_TempVar               _at_ 0x0032;
#endif
#ifdef __SDCC
__xdata __at (0x0034) long WriteOnly_TempPrevAsLong;  /* 4 bytes: 0x34-0x37 */
#else
xdata  long             WriteOnly_TempPrevAsLong   _at_ 0x0034;  /* 4 bytes */
#endif
#ifdef __SDCC
__xdata __at (0x0038) unsigned char NVRAM_UnusedArea;
#else
xdata  unsigned char    NVRAM_UnusedArea           _at_ 0x0038;
#endif
#ifdef __SDCC
__xdata __at (0x0790) unsigned char Nvram_AutoModeFlag;
#else
xdata  unsigned char    Nvram_AutoModeFlag         _at_ 0x0790;
#endif
#ifdef __SDCC
__xdata __at (0x0791) unsigned char Nvram_AutoModeFlagInv;
#else
xdata  unsigned char    Nvram_AutoModeFlagInv      _at_ 0x0791;
#endif
#ifdef __SDCC
__xdata __at (0x07A0) SteamProgramme Nvram_Prog1;
#else
xdata  SteamProgramme   Nvram_Prog1                _at_ 0x07A0;
#endif
#ifdef __SDCC
__xdata __at (0x07A5) SteamProgramme Nvram_Prog2;
#else
xdata  SteamProgramme   Nvram_Prog2                _at_ 0x07A5;
#endif
#ifdef __SDCC
__xdata __at (0x07AA) SteamProgramme Nvram_Prog3;
#else
xdata  SteamProgramme   Nvram_Prog3                _at_ 0x07AA;
#endif
#ifdef __SDCC
__xdata __at (0x07AF) SteamProgramme Nvram_Prog4;
#else
xdata  SteamProgramme   Nvram_Prog4                _at_ 0x07AF;
#endif
#ifdef __SDCC
__xdata __at (0x07C0) be16 Nvram_FragranceAmount;
#else
xdata  be16            Nvram_FragranceAmount      _at_ 0x07C0;
#endif
#ifdef __SDCC
__xdata __at (0x07F0) be16 Nvram_Setpoint;
#else
xdata  be16            Nvram_Setpoint             _at_ 0x07F0;
#endif
#ifdef __SDCC
__xdata __at (0x07F8) unsigned char Rtc_Control;
#else
xdata  unsigned char    Rtc_Control                _at_ 0x07F8;
#endif
#ifdef __SDCC
__xdata __at (0x07F9) unsigned char Rtc_Seconds;
#else
xdata  unsigned char    Rtc_Seconds                _at_ 0x07F9;
#endif
#ifdef __SDCC
__xdata __at (0x07FA) unsigned char Rtc_Minutes;
#else
xdata  unsigned char    Rtc_Minutes                _at_ 0x07FA;
#endif
#ifdef __SDCC
__xdata __at (0x07FB) unsigned char Rtc_Hours;
#else
xdata  unsigned char    Rtc_Hours                  _at_ 0x07FB;
#endif
#ifdef __SDCC
__xdata __at (0x07FC) unsigned char Rtc_Day;
#else
xdata  unsigned char    Rtc_Day                    _at_ 0x07FC;
#endif
#ifdef __SDCC
__xdata __at (0x07FD) unsigned char Rtc_Date;
#else
xdata  unsigned char    Rtc_Date                   _at_ 0x07FD;
#endif
#ifdef __SDCC
__xdata __at (0x07FE) unsigned char Rtc_Month;
#else
xdata  unsigned char    Rtc_Month                  _at_ 0x07FE;
#endif
#ifdef __SDCC
__xdata __at (0x07FF) unsigned char Rtc_Year;
#else
xdata  unsigned char    Rtc_Year                   _at_ 0x07FF;
#endif

/* --------------------------------------------------------------------
 * Enumerated values
 *
 * Declared as plain constants rather than a C enum object, because the
 * width of an enum is implementation-defined and these variables are
 * exactly one byte at a fixed address.
 */
enum ScreenNumValue {   /* 1 byte */
    ScreenNum_Dashes           = 0x00,
    ScreenNum_Clock            = 0x01,
    ScreenNum_ClockBlink       = 0x02,
    ScreenNum_Temperature      = 0x03,
    ScreenNum_TemperatureBlink = 0x04,
    ScreenNum_Fault            = 0x05,
    ScreenNum_Nibbles          = 0x06,   /* dead: nothing writes 6 */
    ScreenNum_NibblesU         = 0x07,
    ScreenNum_Value            = 0x08,
    ScreenNum_ProgFragranceOn  = 0x09,
    ScreenNum_ProgFragranceOff = 0x0A,
    ScreenNum_ValueBlink       = 0x0B,
    ScreenNum_COUNT            = 0x0C
};

enum UiStateValue {   /* 1 byte */
    UiState_Normal             = 0x01,
    UiState_ClockEdit          = 0x02,
    UiState_SetpointEdit       = 0x03,
    UiState_ProgrammeEdit      = 0x04,
    UiState_FragranceAmount    = 0x05,
    UiState_DuftScreen         = 0x06,
    UiState_LoadingDefaults    = 0x07,
    UiState_ErrorDisplay       = 0xFF
};
/* --------------------------------------------------------------------
 * Relay flag-pair predicates
 *
 * Shared between the output stage, which drives the pins, and the watchdog
 * check, which verifies the pairs are still complementary before refreshing.
 */
/* Temp_AcquireAndLinearise parks this in Temperature when the NTC reads
 * open or shorted. It is 0xFFFF in the image; as a signed 16-bit value
 * that is -1, which is also why the plausibility window starts at 1. */
#define TEMP_INVALID            ((int)0xFFFF)

/* --------------------------------------------------------------------
 * Relay flag pairs - IEC 60730-1 Annex H, Class B
 *
 * Every relay is held as TWO bits, not one, and these are the two questions
 * asked of that pair. Do not collapse either into a single flag.
 *
 * The standard is IEC 60730-1 Annex H (the appliance-controls standard that
 * EN 60335 pulls in - IEC, not IEEE). Class B covers controls whose failure
 * could cause an unsafe condition, which is where a 9 kW element boiling
 * water in an occupied cabin sits. It does not require preventing memory
 * faults; it requires DETECTING them and failing safe. For variable memory
 * the recognised measures are a periodic RAM self-test or redundant storage
 * with comparison, and this firmware takes the second route.
 *
 * One bit has no redundancy: anything that flips it - a soft error, EMI, a
 * wild pointer, a stack overrun, a brown-out mid-write - turns the relay on,
 * and nothing downstream can tell that from a real command. Two complementary
 * bits make only two of the four states legal:
 *
 *      on off
 *       1  0   legally on
 *       0  1   legally off
 *       0  0   corrupt
 *       1  1   corrupt
 *
 * RELAY_ON is the FAIL-SAFE half. It is deliberately neither `on` nor `!off`:
 * it demands the one legal on-state, so both corrupt states read as off. The
 * output fails safe without anything having to notice first - which matters,
 * because detection runs once per pass and a fault can land between passes.
 *
 * PAIR_OK is the DETECTION half. Watchdog_ServiceAndCheck tests all eight
 * pairs and, on any mismatch, stops refreshing the watchdog so the CPU resets
 * rather than limping on with a known-corrupt image.
 *
 * The two are independent. RELAY_ON false does not mean corrupt - it is the
 * normal off state. PAIR_OK true does not mean on. Both are needed.
 *
 * The same encoding is applied twice more, at wider granularity:
 * Relay_Shadow / Relay_ShadowInv are a byte-level complementary pair, and
 * Relay_Shadow is then compared against P4 read back from the port - the
 * plausibility check on the I/O itself, and the only test that can catch a
 * fault outside the CPU.
 *
 * Note also that no pair has both halves in the same byte (see section 4 of
 * FIRMWARE-ANALYSIS.md), so a whole-byte corruption always breaks a pair
 * instead of flipping it coherently.
 */
/* The four states a flag pair can be in, encoded as (on << 1) | off.
 *
 * This is a DECODER, for reading a pair when diagnosing - a memory dump, a
 * probe, a future diagnostic interface. It is deliberately not the storage
 * type, and the pair must never be packed into a single 2-bit field:
 *
 *   - both halves would land in the same byte, destroying the property that
 *     a byte-wide corruption always breaks a pair instead of coherently
 *     flipping it (section 4 of FIRMWARE-ANALYSIS.md);
 *   - as a plain integer all four encodings are equally valid bit patterns,
 *     so the fail-safe direction stops falling out of the encoding and has
 *     to be re-imposed in code;
 *   - the 8051's single-instruction SETB/CLR on bit addresses would give way
 *     to read-modify-write.
 *
 * Naming the illegal states is the point: they are the ones the scheme exists
 * to catch, and they are otherwise nameless.
 */
typedef enum {
    RELAY_FAULT_BOTH_CLEAR = 0,     /* on=0 off=0 - corrupt, reads as off */
    RELAY_OFF              = 1,     /* on=0 off=1 - legally off           */
    RELAY_ENERGISED        = 2,     /* on=1 off=0 - legally on            */
    RELAY_FAULT_BOTH_SET   = 3      /* on=1 off=1 - corrupt, reads as off */
} RelayPairState;

#define RELAY_PAIR_STATE(on, off)                                       \
        ((RelayPairState)((((on) ? 1 : 0) << 1) | ((off) ? 1 : 0)))

/* The two predicates above, restated over the decoded state - which is the
 * clearest way to see that they are different questions:
 *
 *      RELAY_ON(on, off)  ==  (state == RELAY_ENERGISED)
 *      PAIR_OK(on, off)   ==  (state == RELAY_ENERGISED || state == RELAY_OFF)
 *
 * So RELAY_ON admits one of the four states and PAIR_OK admits two, and
 * neither implies the other. Both faults read as off through RELAY_ON, which
 * is the fail-safe direction, and both are rejected by PAIR_OK, which is what
 * makes them detectable.
 *
 * Costs nothing: it is a type and a macro, so nothing is emitted unless a
 * caller uses it.
 */

/* RECONSTRUCTION: a setter, so the pair invariant holds by construction
 * rather than by discipline at every assignment site. The image writes the
 * two bits separately and there is no evidence either way about whether the
 * author used a macro here - unlike RELAY_ON and SHADOW, where the total
 * uniformity of the expansion argues for one. It emits the same two bit
 * writes in the same order, so the generated code is unchanged.
 *
 * Between the two writes the pair is transiently illegal. That is safe here:
 * the verification runs in the main loop, and the only interrupt is Timer0,
 * which touches nothing but the tick counter.
 *
 * Used at the 45 sites where the image writes a literal request. The six in
 * Out_DirectFromFlags use a different idiom - OFF from the want-flag, then ON
 * read back from OFF - and are left alone; see the comment there.
 *
 * Verified: substituting the macro at the 45 literal sites leaves the compiled
 * image byte-for-byte unchanged. */
#define RELAY_REQUEST(pair, want)   do {    \
        pair##_On  =  (want);               \
        pair##_Off = !(want);               \
    } while (0)

#define RELAY_ON(on, off)       ((on) && !(off))
#define PAIR_OK(on, off)        ((on) != (off))

/* Index into the production relay test, XDATA 0x0027.
 *
 * Only reachable with a P3.1 -> P3.0 loopback fitted on a test connector, so
 * it cannot happen in service. Each step waits for a pattern of the three
 * isolated inputs, then energises one relay; reaching Restart sends the index
 * back to Steam, so the jig cycles rather than stopping. */
enum FactoryTestStepValue {
    FactoryTest_AllOff   = 0,   /* everything released          */
    FactoryTest_Steam    = 1,   /* P4.6 steam enable            */
    FactoryTest_Abluft   = 2,   /* P4.5 extract fan             */
    FactoryTest_P4_4     = 3,   /* P4.4                         */
    FactoryTest_Light    = 4,   /* P4.3 cabin light             */
    FactoryTest_Option   = 5,   /* P4.2 option relay            */
    FactoryTest_Pump     = 6,   /* P4.0 fragrance pump          */
    FactoryTest_Heater   = 7,   /* P4.7 heating contactor       */
    FactoryTest_AllOn    = 8,   /* all eight together           */
    FactoryTest_FinalOff = 9,   /* released again               */
    FactoryTest_Restart  = 10   /* not a step: wraps back to 1  */
};

/* --------------------------------------------------------------------
 * Key codes
 *
 * Keys is (slave 0x21 << 8) | slave 0x20, with bit 15 set on the scan where
 * the state changed. So "0x8000 | KEY_x" means x was JUST pressed, and the
 * same value without bit 15 means it is still held.
 */
#define KEY_EDGE        0x8000      /* state changed on this scan */

#define KEY_TEMPERATUR  0x0001
#define KEY_UHRZEIT     0x0002
#define KEY_UP          0x0004      /* left-hand arrow: increase */
#define KEY_DOWN        0x0008      /* right-hand arrow: decrease */
#define KEY_LICHT       0x0010
#define KEY_DUFT        0x0020
#define KEY_ABLUFT      0x0040
#define KEY_RAUTE       0x0080      /* '#', confirm */
#define KEY_AUTOMATIK   0x0100
#define KEY_HAND        0x0200

#define KEY_NONE        0x0000

#define LONGPRESS_2S_SVC 80        /* the service reset combination */

/* --------------------------------------------------------------------
 * Functions
 *
 * Which of these were static in the original is not recoverable: BL51
 * discards that distinction, and a call is a call.
 */

/* panel_i2c.c */
void I2C_SetSCL(unsigned char level);
void I2C_SetSDA(unsigned char level);
void I2C_BitDelay(void);
void I2C_ReadByte(void);
void I2C_WriteBit(unsigned char value);
void I2C_WriteByte_GetAck(unsigned char value);
void I2C_Start_SendAddr(unsigned char slaveAddr, unsigned char readFlag);
void I2C_Stop(void);

/* eeprom_i2c.c */
void Eep_SetSCL(unsigned char level);
void Eep_SetSDA(unsigned char level);
unsigned char Eep_ReadSDA(void);
void Eep_WriteBit(unsigned char value);
unsigned char Eep_ReadByte(unsigned char sendNack);
unsigned char Eep_WriteByte_GetAck(unsigned char value);
void Eep_Start_SendAddr(unsigned char slaveAddr, unsigned char readFlag);
void Eep_Stop(void);
void Eep_WriteByteAt(unsigned char wordAddr, unsigned char value);
void Eep_LoadServiceParams(void);

/* panel.c */
void Panel_ReadKeys_PCF8574(void);
void Panel_WriteDisplay_SAA1064(void);
void Panel_WriteLeds_PCF8574(void);
void Panel_PackLeds(void);
void Panel_Update(void);
void Panel_BuildIndicatorFlags(void);

/* display.c */
void Disp_ShowDashes(void);
void Disp_RenderClock_HHMM(void);
void Disp_RenderTemperature(void);
void Disp_RenderNibbles(void);
void Disp_Render4Digit(void);
void Disp_Render4Digit_BlankLeading(void);

/* inputs.c */
void Input_Debounce_P1_0(void);
void Input_Debounce_P1_1(void);
void Input_Debounce_P3_4(void);
void Input_Edge_P1_2(void);
void Inputs_SampleAll(void);
void Toggle_P3_1(void);
void TestMode_LoopbackDetect(void);
void FactoryTest_RelaySequence(void);

/* outputs.c */
void Outputs_UpdateP4(void);
void Outputs_AllOff(void);
void Out_P4_6_SteamEnable(void);
void Out_P4_5_Abluft(void);
void Out_P4_3_Light(void);
void Out_P4_0_FragrancePump(void);
void Out_P4_2_OptionRelay(void);
void Out_DirectFromFlags(void);

/* temperature.c / heater.c */
void Temp_AcquireAndLinearise(void);
void Heater_Regulate(void);

/* clock_nvram.c */
unsigned int RTC_GetMinutesSinceMidnight(void);
void RTC_SetTimeOfDay(unsigned int minutes, unsigned char stopOscillator);
void NVRAM_ValidateAll(void);
void NVRAM_LoadFactoryDefaults(void);

/* schedule.c */
void Auto_EvaluateSchedule(void);
void FragrancePump_DoseTimer(void);
void Option_HashKeyTogglesP4_2(void);

/* ui.c */
void Ui_Dispatch(void);
void Key_TopLevelMenu(void);
void Key_FastRepeatTick(void);
void Key_Automatik_ShortPress(void);
void Key_Automatik_EnterProgramming(void);
void Key_Abluft_AndFanRunOn(void);
void Key_Licht_AndLightTimeout(void);
void Key_Duft(void);
void Key_Duft_BeginAmountEdit(void);
void Setpoint_BeginEdit(void);
void Setpoint_Edit(void);
void Clock_Edit(void);
void Clock_Save(void);
void Clock_PlusHour(void);
void Clock_PlusMinute(void);
void Clock_WrapAndShow(void);
void Fragrance_AmountEdit(void);
void Fragrance_Plus1(void);
void Fragrance_Minus1(void);
void Fragrance_ClampAndShow(void);
void Prog_EditOnTime(void);
void Prog_EditOffTime(void);
void Prog_EditFragrance(void);
void Prog_DriveMatrixAndDispatch(void);
void Error_DisplayAndAck(void);

/* service.c */
void Service_MenuStateMachine(void);
void Service_EditByteParam(unsigned char xdata *value, unsigned char minValue);
void Service_EditTempTrim(void);
void Key_ToggleHelper(unsigned char shown);

/* init.c - the C51 initialisation table, generated from the ROM */
void C51_ApplyInitTable(void);

/* main.c */
void Timer0_Init(void);
void ADC_Init(void);
void Loop_WaitTickAndDivide(void);
void Watchdog_ServiceAndCheck(void);
void ControlLoop(void);
void Panel_And_Outputs_Update(void);

#endif /* DGPLUS_H */


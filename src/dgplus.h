/* dgplus.h - shared declarations for the reconstructed source.
 *
 * Keil C51 style. Addresses are the real ones, so this doubles as the memory
 * map. Generated from the Ghidra database by DgExportC and then hand-extended
 * with the struct, the prototypes and the bit-variable declarations that a
 * header would have carried but that are not recoverable from the image.
 *
 * Unlike decompiled/dgplus-sdcc.h this needs no byte-pair workaround for the
 * NVRAM: Keil C51 stores integers big-endian, which is the order the original
 * firmware wrote them in.
 */

#ifndef DGPLUS_H
#define DGPLUS_H

/* One programme record in the TimeKeeper, 5 bytes. */
typedef struct {
    unsigned int  on_time;      /* minutes since midnight */
    unsigned int  off_time;
    unsigned char fragrance;
} SteamProgramme;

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
    ScreenNum_Nibbles          = 0x06,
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
 * Special function registers (C515)
 */
sfr   P0                         = 0x80;
sfr   SP                         = 0x81;
sfr   DPL                        = 0x82;
sfr   DPH                        = 0x83;
sfr   rsv_84                     = 0x84;
sfr   PCON                       = 0x87;
sfr   TCON                       = 0x88;
sfr   TMOD                       = 0x89;
sfr   TL0                        = 0x8A;
sfr   TL1                        = 0x8B;
sfr   TH0                        = 0x8C;
sfr   TH1                        = 0x8D;
sfr   rsv_8f                     = 0x8F;
sfr   P1                         = 0x90;
sfr   rsv_93                     = 0x93;
sfr   rsv_97                     = 0x97;
sfr   SCON                       = 0x98;
sfr   SBUF                       = 0x99;
sfr   P2                         = 0xA0;
sfr   rsv_a1                     = 0xA1;
sfr   rsv_a2                     = 0xA2;
sfr   rsv_a3                     = 0xA3;
sfr   rsv_a6                     = 0xA6;
sfr   rsv_a7                     = 0xA7;
sfr   IEN0                       = 0xA8;
sfr   IP0                        = 0xA9;
sfr   rsv_ae                     = 0xAE;
sfr   P3                         = 0xB0;
sfr   SYSCON                     = 0xB1;
sfr   rsv_b2                     = 0xB2;
sfr   rsv_b3                     = 0xB3;
sfr   rsv_b7                     = 0xB7;
sfr   IEN1                       = 0xB8;
sfr   IP1                        = 0xB9;
sfr   rsv_be                     = 0xBE;
sfr   IRCON                      = 0xC0;
sfr   CCEN                       = 0xC1;
sfr   CCL1                       = 0xC2;
sfr   CCH1                       = 0xC3;
sfr   CCL2                       = 0xC4;
sfr   CCH2                       = 0xC5;
sfr   CCL3                       = 0xC6;
sfr   CCH3                       = 0xC7;
sfr   T2CON                      = 0xC8;
sfr   rsv_c9                     = 0xC9;
sfr   CRCL                       = 0xCA;
sfr   CRCH                       = 0xCB;
sfr   TL2                        = 0xCC;
sfr   TH2                        = 0xCD;
sfr   rsv_cf                     = 0xCF;
sfr   PSW                        = 0xD0;
sfr   rsv_d1                     = 0xD1;
sfr   rsv_d2                     = 0xD2;
sfr   rsv_d4                     = 0xD4;
sfr   rsv_d5                     = 0xD5;
sfr   rsv_d7                     = 0xD7;
sfr   ADCON                      = 0xD8;
sfr   ADDAT                      = 0xD9;
sfr   DAPR                       = 0xDA;
sfr   P6                         = 0xDB;
sfr   rsv_dc                     = 0xDC;
sfr   rsv_dd                     = 0xDD;
sfr   rsv_de                     = 0xDE;
sfr   rsv_df                     = 0xDF;
sfr   ACC                        = 0xE0;
sfr   rsv_e1                     = 0xE1;
sfr   rsv_e2                     = 0xE2;
sfr   rsv_e3                     = 0xE3;
sfr   rsv_e4                     = 0xE4;
sfr   rsv_e5                     = 0xE5;
sfr   rsv_e6                     = 0xE6;
sfr   rsv_e7                     = 0xE7;
sfr   P4                         = 0xE8;
sfr   rsv_e9                     = 0xE9;
sfr   rsv_ea                     = 0xEA;
sfr   rsv_eb                     = 0xEB;
sfr   rsv_ec                     = 0xEC;
sfr   rsv_ed                     = 0xED;
sfr   rsv_ee                     = 0xEE;
sfr   B                          = 0xF0;
sfr   rsv_f1                     = 0xF1;
sfr   rsv_f2                     = 0xF2;
sfr   rsv_f3                     = 0xF3;
sfr   rsv_f4                     = 0xF4;
sfr   rsv_f5                     = 0xF5;
sfr   rsv_f6                     = 0xF6;
sfr   rsv_f7                     = 0xF7;
sfr   P5                         = 0xF8;
sfr   rsv_f9                     = 0xF9;
sfr   rsv_fa                     = 0xFA;
sfr   rsv_fb                     = 0xFB;
sfr   rsv_fc                     = 0xFC;
sfr   rsv_fd                     = 0xFD;
sfr   rsv_fe                     = 0xFE;

/* --------------------------------------------------------------------
 * Bit-addressable flags, IRAM 0x20-0x26
 */
sbit  Req_P4_2_Option_On         = 0x00;
sbit  Led_Hand                   = 0x01;
sbit  Want_Abluft                = 0x02;
sbit  Want_Heater_ServiceMode    = 0x03;
sbit  Req_P4_4_On                = 0x04;
sbit  SteamDemand                = 0x05;
sbit  Req_P4_7_Heater_On         = 0x06;
sbit  Led_Temperatur             = 0x07;
sbit  Tick_1Hz_Blink             = 0x08;
sbit  Led_Automatik              = 0x09;
sbit  Want_Light_Panel           = 0x0A;
sbit  Want_OptionRelay           = 0x0B;
sbit  Led_Raute                  = 0x0C;
sbit  Led_Duft                   = 0x0D;
sbit  Req_P4_0_Pump_On           = 0x0E;
sbit  Led_Uhrzeit                = 0x0F;
sbit  Req_P4_1_Unused_Off        = 0x10;
sbit  Req_P4_5_Abluft_Off        = 0x11;
sbit  Want_FragrancePump         = 0x12;
sbit  Want_P4_4_ServiceMode      = 0x13;
sbit  Req_P4_6_Steam_Off         = 0x14;
sbit  In_P3_0_Loopback           = 0x15;
sbit  Dead_Bit16                 = 0x16;
sbit  In_ServiceModeSelected     = 0x17;
sbit  Req_P4_3_Light_Off         = 0x18;
sbit  Req_P4_2_Option_Off        = 0x19;
sbit  Tick_5s_Alternate          = 0x1A;
sbit  Tick_100ms_RepeatPhase     = 0x1B;
sbit  Prog_FragranceEnabled      = 0x1C;
sbit  Tick_25ms                  = 0x1D;
sbit  Req_P4_4_Off               = 0x1E;
sbit  Led_Abluft                 = 0x1F;
sbit  Req_P4_7_Heater_Off        = 0x20;
sbit  Req_P4_1_Unused_On         = 0x21;
sbit  Req_P4_5_Abluft_On         = 0x22;
sbit  In_ExtLightSwitchToggle    = 0x23;
sbit  In_P1_0_SafetyChain        = 0x24;
sbit  Req_P4_6_Steam_On          = 0x25;
sbit  Led_Licht                  = 0x26;
sbit  Req_P4_3_Light_On          = 0x27;
sbit  Req_P4_0_Pump_Off          = 0x28;
sbit  DuftScreenActive           = 0x29;
sbit  Blink_ColonOff             = 0x2A;
sbit  In_P1_2_EdgeState          = 0x2B;
sbit  Heat_HystA                 = 0x2C;
sbit  Heat_HystB                 = 0x2D;
sbit  Dead_Bit2E                 = 0x2E;
sbit  ToggleHelper_Result        = 0x2F;
sbit  Scratch_Bool               = 0x30;
sbit  I2C_SendNackOrBit          = 0x31;
sbit  Eep_BitValue               = 0x32;
sbit  Panel_I2C_BitValue         = 0x33;
sbit  P0.0                       = 0x80;
sbit  P0.1                       = 0x81;
sbit  P0.2                       = 0x82;
sbit  P0.3                       = 0x83;
sbit  P0.4                       = 0x84;
sbit  P0.5                       = 0x85;
sbit  P0.6                       = 0x86;
sbit  P0.7                       = 0x87;
sbit  IT0                        = 0x88;
sbit  IE0                        = 0x89;
sbit  IT1                        = 0x8A;
sbit  IE1                        = 0x8B;
sbit  TR0                        = 0x8C;
sbit  TF0                        = 0x8D;
sbit  TR1                        = 0x8E;
sbit  TF1                        = 0x8F;
sbit  P1.0                       = 0x90;
sbit  P1.1                       = 0x91;
sbit  P1.2                       = 0x92;
sbit  P1.3                       = 0x93;
sbit  P1.4                       = 0x94;
sbit  P1.5                       = 0x95;
sbit  P1.6                       = 0x96;
sbit  P1.7                       = 0x97;
sbit  RI                         = 0x98;
sbit  TI                         = 0x99;
sbit  RB8                        = 0x9A;
sbit  TB8                        = 0x9B;
sbit  REN                        = 0x9C;
sbit  SM2                        = 0x9D;
sbit  SM1                        = 0x9E;
sbit  SM0                        = 0x9F;
sbit  P2.0                       = 0xA0;
sbit  P2.1                       = 0xA1;
sbit  P2.2                       = 0xA2;
sbit  P2.3                       = 0xA3;
sbit  P2.4                       = 0xA4;
sbit  P2.5                       = 0xA5;
sbit  P2.6                       = 0xA6;
sbit  P2.7                       = 0xA7;
sbit  EX0                        = 0xA8;
sbit  ET0                        = 0xA9;
sbit  EX1                        = 0xAA;
sbit  ET1                        = 0xAB;
sbit  ES                         = 0xAC;
sbit  ET2                        = 0xAD;
sbit  WDT                        = 0xAE;
sbit  EAL                        = 0xAF;
sbit  RXD                        = 0xB0;
sbit  TXD                        = 0xB1;
sbit  INT0                       = 0xB2;
sbit  INT1                       = 0xB3;
sbit  T0                         = 0xB4;
sbit  T1                         = 0xB5;
sbit  WR                         = 0xB6;
sbit  RD                         = 0xB7;
sbit  EADC                       = 0xB8;
sbit  EX2                        = 0xB9;
sbit  EX3                        = 0xBA;
sbit  EX4                        = 0xBB;
sbit  EX5                        = 0xBC;
sbit  EX6                        = 0xBD;
sbit  SWDT                       = 0xBE;
sbit  EXEN2                      = 0xBF;
sbit  IADC                       = 0xC0;
sbit  IEX2                       = 0xC1;
sbit  IEX3                       = 0xC2;
sbit  IEX4                       = 0xC3;
sbit  IEX5                       = 0xC4;
sbit  IEX6                       = 0xC5;
sbit  TF2                        = 0xC6;
sbit  EXF2                       = 0xC7;
sbit  T2I0                       = 0xC8;
sbit  T2I1                       = 0xC9;
sbit  T2CM                       = 0xCA;
sbit  T2R0                       = 0xCB;
sbit  T2R1                       = 0xCC;
sbit  I2FR                       = 0xCD;
sbit  I3FR                       = 0xCE;
sbit  T2PS                       = 0xCF;
sbit  P                          = 0xD0;
sbit  F1                         = 0xD1;
sbit  OV                         = 0xD2;
sbit  RS0                        = 0xD3;
sbit  RS1                        = 0xD4;
sbit  F0                         = 0xD5;
sbit  AC                         = 0xD6;
sbit  CY                         = 0xD7;
sbit  MX0                        = 0xD8;
sbit  MX1                        = 0xD9;
sbit  MX2                        = 0xDA;
sbit  ADM                        = 0xDB;
sbit  BSY                        = 0xDC;
sbit  ADCON_5                    = 0xDD;
sbit  CLK                        = 0xDE;
sbit  BD                         = 0xDF;
sbit  ACC.0                      = 0xE0;
sbit  ACC.1                      = 0xE1;
sbit  ACC.2                      = 0xE2;
sbit  ACC.3                      = 0xE3;
sbit  ACC.4                      = 0xE4;
sbit  ACC.5                      = 0xE5;
sbit  ACC.6                      = 0xE6;
sbit  ACC.7                      = 0xE7;
sbit  P4.0                       = 0xE8;
sbit  P4.1                       = 0xE9;
sbit  P4.2                       = 0xEA;
sbit  P4.3                       = 0xEB;
sbit  P4.4                       = 0xEC;
sbit  P4.5                       = 0xED;
sbit  P4.6                       = 0xEE;
sbit  P4.7                       = 0xEF;
sbit  B.0                        = 0xF0;
sbit  B.1                        = 0xF1;
sbit  B.2                        = 0xF2;
sbit  B.3                        = 0xF3;
sbit  B.4                        = 0xF4;
sbit  B.5                        = 0xF5;
sbit  B.6                        = 0xF6;
sbit  B.7                        = 0xF7;
sbit  P5.0                       = 0xF8;
sbit  P5.1                       = 0xF9;
sbit  P5.2                       = 0xFA;
sbit  P5.3                       = 0xFB;
sbit  P5.4                       = 0xFC;
sbit  P5.5                       = 0xFD;
sbit  P5.6                       = 0xFE;
sbit  P5.7                       = 0xFF;

/* --------------------------------------------------------------------
 * Internal RAM
 */
data   unsigned char        KeyRepeat_SubCount         _at_ 0x08;
data   int                  AutoKeyHold                _at_ 0x09;
data   int                  PumpDoseCount              _at_ 0x0B;
data   int                  FragrancePeriod            _at_ 0x0D;
data   unsigned char        Dead_Iram0F                _at_ 0x0F;
data   unsigned char        Dead_Iram10                _at_ 0x10;
data   unsigned char        Defaults_StepCount         _at_ 0x11;
data   int                  AbluftRunOnA               _at_ 0x12;
data   int                  AbluftRunOnB               _at_ 0x14;
data   unsigned char        KeysNew_S21                _at_ 0x16;
data   unsigned char        KeysNew_S20                _at_ 0x17;
data   unsigned int         KeysStable                 _at_ 0x18;
data   unsigned int         KeysPrev                   _at_ 0x1A;
data   unsigned char        Dead_Iram1C                _at_ 0x1C;
data   unsigned char        Dead_Iram1D                _at_ 0x1D;
data   unsigned char        Dead_Iram1E                _at_ 0x1E;
data   unsigned char        Dead_Iram1F                _at_ 0x1F;
data   unsigned char        Tick_SubCount              _at_ 0x27;
data   unsigned char        Div_1Hz                    _at_ 0x28;
data   unsigned char        Div_5s                     _at_ 0x29;
data   unsigned char        Div_FastRepeat             _at_ 0x2A;
data   unsigned char        ServiceMenuIndex           _at_ 0x2B;
xdata unsigned char * data  Ptr_RtcCtl                 _at_ 0x2C;
data   unsigned char        RauteLedFlashTimer         _at_ 0x2E;
data   unsigned char        I2C_ShiftScratch           _at_ 0x2F;
data   int                  Dead_Iram30                _at_ 0x30;
data   unsigned char        I2C_RxByte                 _at_ 0x32;
xdata unsigned char * data  Ptr_Setpoint               _at_ 0x33;
data   int                  DispValue                  _at_ 0x35;
xdata unsigned char * data  Ptr_Nvram0791              _at_ 0x37;
data   unsigned int         Keys                       _at_ 0x39;
xdata unsigned char * data  Ptr_RtcMin                 _at_ 0x3B;
xdata unsigned char * data  Ptr_RtcHour                _at_ 0x3D;
xdata unsigned char * data  Ptr_RtcMonth               _at_ 0x3F;
xdata unsigned char * data  Ptr_Prog                   _at_ 0x41;
xdata unsigned char * data  Ptr_RtcYear                _at_ 0x43;
data   unsigned char        ErrorCode                  _at_ 0x45;
data   unsigned char        P1_1_DebounceState         _at_ 0x46;
data   unsigned char        LedMatrixIdx_Row1or2       _at_ 0x47;
data   unsigned char        LedMatrixIdx_Row3          _at_ 0x48;
xdata unsigned char * data  Ptr_RtcDay                 _at_ 0x49;
xdata unsigned char * data  Ptr_AutoMode               _at_ 0x4B;
data   int                  Setpoint                   _at_ 0x4D;
xdata unsigned char * data  Ptr_FragAmount             _at_ 0x4F;
data   int                  Temperature                _at_ 0x51;
data   unsigned char        Dead_Iram53                _at_ 0x53;
xdata unsigned char * data  Ptr_RtcDate                _at_ 0x54;
xdata unsigned char * data  Ptr_RtcSec                 _at_ 0x56;
data   unsigned char /*UiStateValue*/ UiState                    _at_ 0x58;
data   unsigned char        Dead_Iram59                _at_ 0x59;
data   unsigned char        Panel_I2C_AckBit           _at_ 0x5A;
data   int                  KeyHoldCount               _at_ 0x5B;
data   unsigned char /*ScreenNumValue*/ ScreenNum                  _at_ 0x5D;
data   unsigned char        P1_1_Prev                  _at_ 0x5E;
data   unsigned char        P1_1_Last                  _at_ 0x5F;
data   unsigned char        P3_4_Prev                  _at_ 0x60;
data   unsigned char        P3_4_Last                  _at_ 0x61;
data   unsigned char        P1_0_Prev                  _at_ 0x62;
data   unsigned char        P1_0_Last                  _at_ 0x63;
data   unsigned char        P1_2_Prev                  _at_ 0x64;
data   unsigned char        P1_2_Last                  _at_ 0x65;
data   int                  Heat_CycleCount            _at_ 0x66;
data   int                  Heat_OnTime                _at_ 0x68;
data   int                  Dead_HeatVar               _at_ 0x6A;
data   int                  Heat_Integral              _at_ 0x6C;
data   int                  Heat_Error                 _at_ 0x6E;
data   int                  Heat_Target                _at_ 0x70;
data   unsigned char        ToggleHelper_CountA        _at_ 0x72;
data   unsigned char        ToggleHelper_CountB        _at_ 0x73;
data   int                  Scratch16                  _at_ 0x74;
data   unsigned char        Scratch76                  _at_ 0x76;
data   unsigned char        OverlayGap_77              _at_ 0x77;
data   unsigned char        Service_MaxValue           _at_ 0x78;
data   unsigned char        OverlayGap_79              _at_ 0x79;
data   unsigned char        OverlayGap_7A              _at_ 0x7A;
data   unsigned char        Eep_SavedR7                _at_ 0x7B;
data   unsigned char        Eep_SavedR5                _at_ 0x7C;

/* --------------------------------------------------------------------
 * External RAM: the M48T02 TimeKeeper, 2 KiB
 */
xdata  unsigned char        Relay_Shadow               _at_ 0x0000;
xdata  unsigned char        Dead_Xdata0001             _at_ 0x0001;
xdata  unsigned char        Opt_HashTogglesP4_2        _at_ 0x0005;
xdata  unsigned char        Opt_P4_4_Hysteresis        _at_ 0x0006;
xdata  unsigned char        Nvram_ValidFlag            _at_ 0x0007;
xdata  unsigned char        Opt_PumpDoseTime           _at_ 0x0008;
xdata  unsigned char        Relay_ShadowInv            _at_ 0x0009;
xdata  unsigned char        TempCalTrim                _at_ 0x000A;
xdata  unsigned char        Dead_SkippedServiceParam   _at_ 0x000B;
xdata  int                  Light_TimerA               _at_ 0x000C;
xdata  int                  Light_TimerB               _at_ 0x000E;
xdata  unsigned char        Prog_EditIndex             _at_ 0x0010;
xdata  unsigned char        Prog_EditStep              _at_ 0x0011;
xdata  int                  Setpoint_EditBuf           _at_ 0x0012;
xdata  int                  Clock_EditBuf              _at_ 0x0014;
xdata  int                  Fragrance_Amount           _at_ 0x0016;
xdata  int                  Prog_TimeFloor             _at_ 0x0018;
xdata  int                  Fragrance_EditBuf          _at_ 0x001A;
xdata  unsigned char      Disp_Digit[4]              _at_ 0x001C;
xdata  unsigned char        LedByte_Slave22            _at_ 0x0020;
xdata  unsigned char        LedByte_Slave21            _at_ 0x0021;
xdata  unsigned char        LedByte_Slave23            _at_ 0x0022;
xdata  int                  Loopback_LowCount          _at_ 0x0023;
xdata  int                  RunMode                    _at_ 0x0025;
xdata  int                  FactoryTest_Step           _at_ 0x0027;
xdata  int                  Dead_TestCounter           _at_ 0x0029;
xdata  int                  Loopback_HighCount         _at_ 0x002B;
xdata  int                  Adc_Accum                  _at_ 0x002D;
xdata  unsigned char        Adc_SampleCount            _at_ 0x002F;
xdata  int                  Temp_Linearised            _at_ 0x0030;
xdata  int                  Dead_TempVar               _at_ 0x0032;
xdata  unsigned char        WriteOnly_TempPrevAsLong   _at_ 0x0034;
xdata  unsigned char        WriteOnly_TempPrevAsLong_1 _at_ 0x0035;
xdata  unsigned char        NVRAM_UnusedArea           _at_ 0x0038;
xdata  unsigned char        Nvram_AutoModeFlag         _at_ 0x0790;
xdata  unsigned char        Nvram_AutoModeFlagInv      _at_ 0x0791;
xdata  SteamProgramme     Nvram_Prog1                _at_ 0x07A0;
xdata  SteamProgramme     Nvram_Prog2                _at_ 0x07A5;
xdata  SteamProgramme     Nvram_Prog3                _at_ 0x07AA;
xdata  SteamProgramme     Nvram_Prog4                _at_ 0x07AF;
xdata  unsigned int         Nvram_FragranceAmount      _at_ 0x07C0;
xdata  unsigned int         Nvram_Setpoint             _at_ 0x07F0;
xdata  unsigned char        Rtc_Control                _at_ 0x07F8;
xdata  unsigned char        Rtc_Seconds                _at_ 0x07F9;
xdata  unsigned char        Rtc_Minutes                _at_ 0x07FA;
xdata  unsigned char        Rtc_Hours                  _at_ 0x07FB;
xdata  unsigned char        Rtc_Day                    _at_ 0x07FC;
xdata  unsigned char        Rtc_Date                   _at_ 0x07FD;
xdata  unsigned char        Rtc_Month                  _at_ 0x07FE;
xdata  unsigned char        Rtc_Year                   _at_ 0x07FF;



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
void I2C_SetSCL(bit level);
void I2C_SetSDA(bit level);
void I2C_BitDelay(void);
void I2C_ReadByte(void);
void I2C_WriteBit(bit value);
void I2C_WriteByte_GetAck(unsigned char value);
void I2C_Start_SendAddr(unsigned char slaveAddr, unsigned char readFlag);
void I2C_Stop(void);

/* eeprom_i2c.c */
void Eep_SetSCL(bit level);
void Eep_SetSDA(bit level);
bit  Eep_ReadSDA(void);
void Eep_WriteBit(bit value);
unsigned char Eep_ReadByte(bit sendNack);
bit  Eep_WriteByte_GetAck(unsigned char value);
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
void RTC_SetTimeOfDay(unsigned int minutes, bit stopOscillator);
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

/* main.c */
void Timer0_Init(void);
void ADC_Init(void);
void Loop_WaitTickAndDivide(void);
void Watchdog_ServiceAndCheck(void);
void ControlLoop(void);
void Panel_And_Outputs_Update(void);

#endif /* DGPLUS_H */

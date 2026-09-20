/* dgplus-sdcc.h - SDCC symbol map for DG-Plus V3.00 - NTC, #7F61, 12.03.01
 *
 * Hoesch Dampferzeuger COMFORT Plus, Basisplatine Plus 136 052,
 * Infineon SAB-C515-LN.  Generated from the Ghidra database; the SDCC
 * counterpart of decompiled/dgplus.h, which is in Keil C51 style.
 *
 * Addresses are the real ones, so this doubles as the memory map.
 *
 * Build:  sdcc -mmcs51 --model-small --code-size 0x8000 --xram-loc 0x0000 \
 *              --xram-size 0x0800 yourcode.c
 *
 * READ THIS BEFORE REUSING THE NVRAM LAYOUT
 * -----------------------------------------
 * Keil C51 stores multi-byte integers BIG-endian; SDCC's mcs51 port stores
 * them LITTLE-endian.  Every 16-bit value the original firmware wrote into
 * the battery-backed M48T02 is therefore high byte first.  Anything in this
 * header that survives a power cycle is declared as an explicit byte pair
 * with DG_BE16 accessors so that an SDCC build reads the existing contents
 * correctly instead of silently byte-swapping the user's settings.
 *
 * Volatile RAM (IRAM, and XDATA below 0x0038) is left as plain int: it is
 * rebuilt from scratch on every reset, so only self-consistency matters.
 */

#ifndef DGPLUS_SDCC_H
#define DGPLUS_SDCC_H

/* SDCC ships a Siemens 80515 header, and it agrees with the corrected C515
 * map on all 41 registers this firmware touches.  Do NOT substitute
 * regc515c.h: the C515C has a 10-bit ADC with ADDATH/ADDATL at 0xD9/0xDA,
 * where this part has ADDAT/DAPR - and DAPR is exactly what the firmware
 * programs (DAPR = 0x06, see FIRMWARE-ANALYSIS.md section 6). */
#include <mcs51/sab80515.h>

/* Present on the C515, absent from sab80515.h.  Never referenced by this
 * firmware; declared for completeness. */
SFR(SYSCON, 0xB1);

/* 0xE9-0xEE are left undeclared, as sab80515.h leaves them: the plain C515
 * has no programmable counter array.  The Ghidra database briefly carried
 * CL and CCAP0L..CCAP4L there, inherited from a generic 8051 profile; they
 * are now rsv_e9..rsv_ee, matching the PCA's high halves at 0xF9-0xFE which
 * were already reserved.  Nothing in the image references any of them. */

/* UI screen selector, the value in UiState (IRAM 0x58).  Declared as plain
 * constants rather than a C enum object: the width of an enum is
 * implementation-defined and this variable is exactly one byte at a fixed
 * address.  Ui_Dispatch tests 0xFF first, then range-checks 1..7.  It never
 * takes the value 0 - the only computed write copies Nvram_ValidFlag, which
 * only ever holds 1 or 0xFF. */
enum UiStateValue {
    UiState_Normal          = 0x01,   /* the whole handler chain runs */
    UiState_ClockEdit       = 0x02,
    UiState_SetpointEdit    = 0x03,
    UiState_ProgrammeEdit   = 0x04,
    UiState_FragranceAmount = 0x05,
    UiState_DuftScreen      = 0x06,
    UiState_LoadingDefaults = 0x07,
    UiState_ErrorDisplay    = 0xFF
};

/* Display screen selector, the value in ScreenNum (IRAM 0x5D).  Panel_Update
 * range-checks < ScreenNum_COUNT and jumps through the LJMP table at
 * CODE:166b.  Names describe what each screen renders.  Screen 6 is present
 * in the table but nothing ever selects it. */
enum ScreenNumValue {
    ScreenNum_Dashes           = 0x00,   /* '-- --'                        */
    ScreenNum_Clock            = 0x01,   /* HH:MM, steady colon            */
    ScreenNum_ClockBlink       = 0x02,   /* HH:MM, colon blinks at ~1 Hz   */
    ScreenNum_Temperature      = 0x03,   /* 'NN.N' + degree sign           */
    ScreenNum_TemperatureBlink = 0x04,   /* same, blinking (setpoint edit) */
    ScreenNum_Fault            = 0x05,   /* the F:xx fault display         */
    ScreenNum_Nibbles          = 0x06,   /* never assigned                 */
    ScreenNum_NibblesU         = 0x07,   /* 'U' + value, colon             */
    ScreenNum_Value            = 0x08,   /* 4 digits, colon on 0 and 1     */
    ScreenNum_ProgFragranceOn  = 0x09,   /* 'P' .. 'I'                     */
    ScreenNum_ProgFragranceOff = 0x0A,   /* 'P' .. '0'                     */
    ScreenNum_ValueBlink       = 0x0B,   /* 4 digits, blank-leading, blinks*/
    ScreenNum_COUNT            = 0x0C    /* not a screen: the upper bound  */
};

#define DG_BE16(hi, lo)     (((unsigned int)(hi) << 8) | (unsigned char)(lo))
#define DG_BE16_HI(v)       ((unsigned char)((v) >> 8))
#define DG_BE16_LO(v)       ((unsigned char)(v))


/* --------------------------------------------------------------------
 * Bit-addressable flags, IRAM 0x20-0x26
 *
 * Bit address n lives in byte 0x20 + n/8, bit n%8.
 */
__bit __at (0x00) Req_P4_2_Option_On        ;   /* 0x20.0 */
__bit __at (0x01) Led_Hand                  ;   /* 0x20.1 */
__bit __at (0x02) Want_Abluft               ;   /* 0x20.2 */
__bit __at (0x03) Want_Heater_ServiceMode   ;   /* 0x20.3 */
__bit __at (0x04) Req_P4_4_On               ;   /* 0x20.4 */
__bit __at (0x05) SteamDemand               ;   /* 0x20.5 */
__bit __at (0x06) Req_P4_7_Heater_On        ;   /* 0x20.6 */
__bit __at (0x07) Led_Temperatur            ;   /* 0x20.7 */
__bit __at (0x08) Tick_1Hz_Blink            ;   /* 0x21.0 */
__bit __at (0x09) Led_Automatik             ;   /* 0x21.1 */
__bit __at (0x0A) Want_Light_Panel          ;   /* 0x21.2 */
__bit __at (0x0B) Want_OptionRelay          ;   /* 0x21.3 */
__bit __at (0x0C) Led_Raute                 ;   /* 0x21.4 */
__bit __at (0x0D) Led_Duft                  ;   /* 0x21.5 */
__bit __at (0x0E) Req_P4_0_Pump_On          ;   /* 0x21.6 */
__bit __at (0x0F) Led_Uhrzeit               ;   /* 0x21.7 */
__bit __at (0x10) Req_P4_1_Unused_Off       ;   /* 0x22.0 */
__bit __at (0x11) Req_P4_5_Abluft_Off       ;   /* 0x22.1 */
__bit __at (0x12) Want_FragrancePump        ;   /* 0x22.2 */
__bit __at (0x13) Want_P4_4_ServiceMode     ;   /* 0x22.3 */
__bit __at (0x14) Req_P4_6_Steam_Off        ;   /* 0x22.4 */
__bit __at (0x15) In_P3_0_Loopback          ;   /* 0x22.5 */
__bit __at (0x16) Dead_Bit16                ;   /* 0x22.6 */
__bit __at (0x17) In_ServiceModeSelected    ;   /* 0x22.7 */
__bit __at (0x18) Req_P4_3_Light_Off        ;   /* 0x23.0 */
__bit __at (0x19) Req_P4_2_Option_Off       ;   /* 0x23.1 */
__bit __at (0x1A) Tick_5s_Alternate         ;   /* 0x23.2 */
__bit __at (0x1B) Tick_100ms_RepeatPhase    ;   /* 0x23.3 */
__bit __at (0x1C) Prog_FragranceEnabled     ;   /* 0x23.4 */
__bit __at (0x1D) Tick_25ms                 ;   /* 0x23.5 */
__bit __at (0x1E) Req_P4_4_Off              ;   /* 0x23.6 */
__bit __at (0x1F) Led_Abluft                ;   /* 0x23.7 */
__bit __at (0x20) Req_P4_7_Heater_Off       ;   /* 0x24.0 */
__bit __at (0x21) Req_P4_1_Unused_On        ;   /* 0x24.1 */
__bit __at (0x22) Req_P4_5_Abluft_On        ;   /* 0x24.2 */
__bit __at (0x23) In_ExtLightSwitchToggle   ;   /* 0x24.3 */
__bit __at (0x24) In_P1_0_SafetyChain       ;   /* 0x24.4 */
__bit __at (0x25) Req_P4_6_Steam_On         ;   /* 0x24.5 */
__bit __at (0x26) Led_Licht                 ;   /* 0x24.6 */
__bit __at (0x27) Req_P4_3_Light_On         ;   /* 0x24.7 */
__bit __at (0x28) Req_P4_0_Pump_Off         ;   /* 0x25.0 */
__bit __at (0x29) DuftScreenActive          ;   /* 0x25.1 */
__bit __at (0x2A) Blink_ColonOff            ;   /* 0x25.2 */
__bit __at (0x2B) In_P1_2_EdgeState         ;   /* 0x25.3 */
__bit __at (0x2C) Heat_HystA                ;   /* 0x25.4 */
__bit __at (0x2D) Heat_HystB                ;   /* 0x25.5 */
__bit __at (0x2E) Dead_Bit2E                ;   /* 0x25.6 */
__bit __at (0x2F) ToggleHelper_Result       ;   /* 0x25.7 */
__bit __at (0x30) Scratch_Bool              ;   /* 0x26.0 */
__bit __at (0x31) I2C_SendNackOrBit         ;   /* 0x26.1 */
__bit __at (0x32) Eep_BitValue              ;   /* 0x26.2 */
__bit __at (0x33) Panel_I2C_BitValue        ;   /* 0x26.3 */

/* --------------------------------------------------------------------
 * Internal RAM
 */
__data __at (0x08) unsigned char        KeyRepeat_SubCount;
__data __at (0x09) int                  AutoKeyHold;
__data __at (0x0B) int                  PumpDoseCount;
__data __at (0x0D) int                  FragrancePeriod;
__data __at (0x0F) unsigned char        Dead_Iram0F;
__data __at (0x10) unsigned char        Dead_Iram10;
__data __at (0x11) unsigned char        Defaults_StepCount;
__data __at (0x12) int                  AbluftRunOnA;
__data __at (0x14) int                  AbluftRunOnB;
__data __at (0x16) unsigned char        KeysNew_S21;
__data __at (0x17) unsigned char        KeysNew_S20;
__data __at (0x18) unsigned char        KeysStable_S21;
__data __at (0x19) unsigned char        KeysStable_S20;
__data __at (0x1A) unsigned char        KeysPrev_S21;
__data __at (0x1B) unsigned char        KeysPrev_S20;
__data __at (0x1C) unsigned char        Dead_Iram1C;
__data __at (0x1D) unsigned char        Dead_Iram1D;
__data __at (0x1E) unsigned char        Dead_Iram1E;
__data __at (0x1F) unsigned char        Dead_Iram1F;
__data __at (0x27) unsigned char        Tick_SubCount;
__data __at (0x28) unsigned char        Div_1Hz;
__data __at (0x29) unsigned char        Div_5s;
__data __at (0x2A) unsigned char        Div_FastRepeat;
__data __at (0x2B) unsigned char        ServiceMenuIndex;
__xdata unsigned char * __data __at (0x2C) Ptr_RtcCtl;
__data __at (0x2E) unsigned char        RauteLedFlashTimer;
__data __at (0x2F) unsigned char        I2C_ShiftScratch;
__data __at (0x30) int                  Dead_Iram30;
__data __at (0x32) unsigned char        I2C_RxByte;
__xdata unsigned char * __data __at (0x33) Ptr_Setpoint;
__data __at (0x35) int                  DispValue;
__xdata unsigned char * __data __at (0x37) Ptr_Nvram0791;
__data __at (0x39) unsigned char        Keys_S21;
__data __at (0x3A) unsigned char        Keys_S20;
__xdata unsigned char * __data __at (0x3B) Ptr_RtcMin;
__xdata unsigned char * __data __at (0x3D) Ptr_RtcHour;
__xdata unsigned char * __data __at (0x3F) Ptr_RtcMonth;
__xdata unsigned char * __data __at (0x41) Ptr_Prog;
__xdata unsigned char * __data __at (0x43) Ptr_RtcYear;
__data __at (0x45) unsigned char        ErrorCode;
__data __at (0x46) unsigned char        P1_1_DebounceState;
__data __at (0x47) unsigned char        LedMatrixIdx_Row1or2;
__data __at (0x48) unsigned char        LedMatrixIdx_Row3;
__xdata unsigned char * __data __at (0x49) Ptr_RtcDay;
__xdata unsigned char * __data __at (0x4B) Ptr_AutoMode;
__data __at (0x4D) int                  Setpoint;
__xdata unsigned char * __data __at (0x4F) Ptr_FragAmount;
__data __at (0x51) int                  Temperature;
__data __at (0x53) unsigned char        Dead_Iram53;
__xdata unsigned char * __data __at (0x54) Ptr_RtcDate;
__xdata unsigned char * __data __at (0x56) Ptr_RtcSec;
__data __at (0x58) unsigned char        UiState;   /* enum UiStateValue */
__data __at (0x59) unsigned char        Dead_Iram59;
__data __at (0x5A) unsigned char        Panel_I2C_AckBit;
__data __at (0x5B) int                  KeyHoldCount;
__data __at (0x5D) unsigned char        ScreenNum;  /* enum ScreenNumValue */
__data __at (0x5E) unsigned char        P1_1_Prev;
__data __at (0x5F) unsigned char        P1_1_Last;
__data __at (0x60) unsigned char        P3_4_Prev;
__data __at (0x61) unsigned char        P3_4_Last;
__data __at (0x62) unsigned char        P1_0_Prev;
__data __at (0x63) unsigned char        P1_0_Last;
__data __at (0x64) unsigned char        P1_2_Prev;
__data __at (0x65) unsigned char        P1_2_Last;
__data __at (0x66) int                  Heat_CycleCount;
__data __at (0x68) int                  Heat_OnTime;
__data __at (0x6A) int                  Dead_HeatVar;
__data __at (0x6C) int                  Heat_Integral;
__data __at (0x6E) int                  Heat_Error;
__data __at (0x70) int                  Heat_Target;
__data __at (0x72) unsigned char        ToggleHelper_CountA;
__data __at (0x73) unsigned char        ToggleHelper_CountB;
__data __at (0x74) int                  Scratch16;
__data __at (0x76) unsigned char        Scratch76;
__data __at (0x77) unsigned char        OverlayGap_77;
__data __at (0x78) unsigned char        Service_MaxValue;
__data __at (0x79) unsigned char        OverlayGap_79;
__data __at (0x7A) unsigned char        OverlayGap_7A;
__data __at (0x7B) unsigned char        Eep_SavedR7;
__data __at (0x7C) unsigned char        Eep_SavedR5;

/* --------------------------------------------------------------------
 * External RAM: ST M48T02 TimeKeeper, 2 KiB battery-backed SRAM + RTC
 *
 *   0x0000-0x0037   working variables, rebuilt on every reset
 *   0x0038-0x078F   unused
 *   0x0790-0x07F7   persistent settings  <-- big-endian 16-bit fields
 *   0x07F8-0x07FF   the clock registers
 */

/* One programme record, 5 bytes.  The two times are big-endian as written
 * by the original Keil build - use DG_BE16() to read them. */
typedef struct {
    unsigned char on_time_hi,  on_time_lo;
    unsigned char off_time_hi, off_time_lo;
    unsigned char fragrance;
} SteamProgramme;

__xdata __at (0x0000) unsigned char     Relay_Shadow;
__xdata __at (0x0001) unsigned char     Dead_Xdata0001;
__xdata __at (0x0005) unsigned char     Opt_HashTogglesP4_2;
__xdata __at (0x0006) unsigned char     Opt_P4_4_Hysteresis;
__xdata __at (0x0007) unsigned char     Nvram_ValidFlag;
__xdata __at (0x0008) unsigned char     Opt_PumpDoseTime;
__xdata __at (0x0009) unsigned char     Relay_ShadowInv;
__xdata __at (0x000A) unsigned char     TempCalTrim;
__xdata __at (0x000B) unsigned char     Dead_SkippedServiceParam;
__xdata __at (0x000C) int               Light_TimerA;
__xdata __at (0x000E) int               Light_TimerB;
__xdata __at (0x0010) unsigned char     Prog_EditIndex;
__xdata __at (0x0011) unsigned char     Prog_EditStep;
__xdata __at (0x0012) int               Setpoint_EditBuf;
__xdata __at (0x0014) int               Clock_EditBuf;
__xdata __at (0x0016) int               Fragrance_Amount;
__xdata __at (0x0018) int               Prog_TimeFloor;
__xdata __at (0x001A) int               Fragrance_EditBuf;
__xdata __at (0x001C) unsigned char     Disp_Digit[4];
__xdata __at (0x0020) unsigned char     LedByte_Slave22;
__xdata __at (0x0021) unsigned char     LedByte_Slave21;
__xdata __at (0x0022) unsigned char     LedByte_Slave23;
__xdata __at (0x0023) int               Loopback_LowCount;
__xdata __at (0x0025) int               RunMode;
__xdata __at (0x0027) int               FactoryTest_Step;
__xdata __at (0x0029) int               Dead_TestCounter;
__xdata __at (0x002B) int               Loopback_HighCount;
__xdata __at (0x002D) int               Adc_Accum;
__xdata __at (0x002F) unsigned char     Adc_SampleCount;
__xdata __at (0x0030) int               Temp_Linearised;
__xdata __at (0x0032) int               Dead_TempVar;
__xdata __at (0x0034) unsigned char     WriteOnly_TempPrevAsLong;
__xdata __at (0x0035) unsigned char     WriteOnly_TempPrevAsLong_1;
__xdata __at (0x0038) unsigned char      NVRAM_UnusedArea[0x0790 - 0x0038];
__xdata __at (0x0790) unsigned char     Nvram_AutoModeFlag;
__xdata __at (0x0791) unsigned char     Nvram_AutoModeFlagInv;
__xdata __at (0x07A0) SteamProgramme    Nvram_Prog1;
__xdata __at (0x07A5) SteamProgramme    Nvram_Prog2;
__xdata __at (0x07AA) SteamProgramme    Nvram_Prog3;
__xdata __at (0x07AF) SteamProgramme    Nvram_Prog4;
__xdata __at (0x07C0) unsigned char      Nvram_FragranceAmount[2];  /* big-endian */
__xdata __at (0x07F0) unsigned char      Nvram_Setpoint[2];         /* big-endian, 0x0064..0x0226 = 10.0..55.0 C */
__xdata __at (0x07F8) volatile unsigned char     Rtc_Control;
__xdata __at (0x07F9) volatile unsigned char     Rtc_Seconds;
__xdata __at (0x07FA) volatile unsigned char     Rtc_Minutes;
__xdata __at (0x07FB) volatile unsigned char     Rtc_Hours;
__xdata __at (0x07FC) volatile unsigned char     Rtc_Day;
__xdata __at (0x07FD) volatile unsigned char     Rtc_Date;
__xdata __at (0x07FE) volatile unsigned char     Rtc_Month;
__xdata __at (0x07FF) volatile unsigned char     Rtc_Year;

/* Accessors for the persistent big-endian fields. */
#define DG_SETPOINT()        DG_BE16(Nvram_Setpoint[0],        Nvram_Setpoint[1])
#define DG_FRAGRANCE_AMT()   DG_BE16(Nvram_FragranceAmount[0], Nvram_FragranceAmount[1])
#define DG_PROG_ON(p)        DG_BE16((p).on_time_hi,  (p).on_time_lo)
#define DG_PROG_OFF(p)       DG_BE16((p).off_time_hi, (p).off_time_lo)

#endif /* DGPLUS_SDCC_H */

/* init.c - the Keil C51 initialisation table, as C.
 *
 * GENERATED from the ROM by sim/geninit.py; do not edit by hand.
 *
 * The original is a 105-record table at CODE:024E-03B0 that ?C_START walks
 * before calling main (FIRMWARE-ANALYSIS.md section 17). It exists to apply
 * declared initial values, which is why most records write zero.
 *
 * The reconstruction needs an explicit equivalent. C says statics are
 * zero-initialised, but every one of this firmware\'s variables is declared
 * __at an absolute address, and SDCC does not initialise absolute variables -
 * it only clears the storage it allocates itself. Without this the working
 * variables start as whatever the battery-backed RAM happened to hold, which
 * is exactly what simulation caught: RunMode came up non-zero, so
 * Inputs_SampleAll was never called and the machine never read its sensors.
 */

#include "dgplus.h"

void C51_ApplyInitTable(void)
{
    /* internal RAM */
    *(unsigned char __idata *)0x0046 = 0x00;   /* P1_1_DebounceState */
    *(unsigned char __idata *)0x0039 = 0x00;   /* Keys */
    *(unsigned char __idata *)0x003A = 0x00;
    *(unsigned char __idata *)0x005B = 0x00;   /* KeyHoldCount */
    *(unsigned char __idata *)0x005C = 0x00;
    *(unsigned char __idata *)0x0051 = 0x00;   /* Temperature */
    *(unsigned char __idata *)0x0052 = 0x00;
    *(unsigned char __idata *)0x0035 = 0x00;   /* DispValue */
    *(unsigned char __idata *)0x0036 = 0x00;
    *(unsigned char __idata *)0x005D = 0x00;   /* ScreenNum */
    *(unsigned char __idata *)0x0047 = 0x00;   /* LedMatrixIdx_Row1or2 */
    *(unsigned char __idata *)0x0048 = 0x00;   /* LedMatrixIdx_Row3 */
    *(unsigned char __idata *)0x0045 = 0x00;   /* ErrorCode */
    *(unsigned char __idata *)0x0058 = 0x01;   /* UiState */
    *(unsigned char __idata *)0x002B = 0x00;   /* ServiceMenuIndex */
    *(unsigned char __idata *)0x002E = 0x00;   /* RauteLedFlashTimer */
    *(unsigned char __idata *)0x004D = 0x00;   /* Setpoint */
    *(unsigned char __idata *)0x004E = 0x00;
    *(unsigned char __idata *)0x0030 = 0x00;   /* Dead_Iram30 */
    *(unsigned char __idata *)0x0031 = 0x00;
    *(unsigned char __idata *)0x002F = 0x00;   /* I2C_ShiftScratch */
    *(unsigned char __idata *)0x0032 = 0x00;   /* I2C_RxByte */
    *(unsigned char __idata *)0x0059 = 0x00;   /* Dead_Iram59 */
    *(unsigned char __idata *)0x005A = 0x00;   /* Panel_I2C_AckBit */
    *(unsigned char __idata *)0x0053 = 0x00;   /* Dead_Iram53 */
    *(unsigned char __idata *)0x0028 = 0x00;   /* Div_1Hz */
    *(unsigned char __idata *)0x0029 = 0x00;   /* Div_5s */
    *(unsigned char __idata *)0x002A = 0x00;   /* Div_FastRepeat */
    *(unsigned char __idata *)0x0012 = 0x00;   /* AbluftRunOnA */
    *(unsigned char __idata *)0x0013 = 0x00;
    *(unsigned char __idata *)0x0014 = 0x5D;   /* AbluftRunOnB */
    *(unsigned char __idata *)0x0015 = 0xC0;
    *(unsigned char __idata *)0x0009 = 0x00;   /* AutoKeyHold */
    *(unsigned char __idata *)0x000A = 0x00;
    *(unsigned char __idata *)0x000B = 0x00;   /* PumpDoseCount */
    *(unsigned char __idata *)0x000C = 0x00;
    *(unsigned char __idata *)0x000F = 0x00;   /* Dead_Iram0F */
    *(unsigned char __idata *)0x0010 = 0x00;   /* Dead_Iram10 */
    *(unsigned char __idata *)0x0011 = 0x00;   /* Defaults_StepCount */
    *(unsigned char __idata *)0x001C = 0x00;   /* Dead_Iram1C */
    *(unsigned char __idata *)0x001D = 0x00;   /* Dead_Iram1D */
    *(unsigned char __idata *)0x001E = 0x00;   /* Dead_Iram1E */
    *(unsigned char __idata *)0x001F = 0x00;   /* Dead_Iram1F */
    *(unsigned char __idata *)0x0016 = 0x00;   /* KeysNew_S21 */
    *(unsigned char __idata *)0x0017 = 0x00;   /* KeysNew_S20 */
    *(unsigned char __idata *)0x0018 = 0x00;   /* KeysStable */
    *(unsigned char __idata *)0x0019 = 0x00;
    *(unsigned char __idata *)0x001A = 0x00;   /* KeysPrev */
    *(unsigned char __idata *)0x001B = 0x00;
    *(unsigned char __idata *)0x005E = 0x00;   /* P1_1_Prev */
    *(unsigned char __idata *)0x005F = 0x00;   /* P1_1_Last */
    *(unsigned char __idata *)0x0060 = 0x00;   /* P3_4_Prev */
    *(unsigned char __idata *)0x0061 = 0x00;   /* P3_4_Last */
    *(unsigned char __idata *)0x0062 = 0x00;   /* P1_0_Prev */
    *(unsigned char __idata *)0x0063 = 0x00;   /* P1_0_Last */
    *(unsigned char __idata *)0x0064 = 0x00;   /* P1_2_Prev */
    *(unsigned char __idata *)0x0065 = 0x00;   /* P1_2_Last */
    *(unsigned char __idata *)0x006E = 0x00;   /* Heat_Error */
    *(unsigned char __idata *)0x006F = 0x00;
    *(unsigned char __idata *)0x006C = 0x00;   /* Heat_Integral */
    *(unsigned char __idata *)0x006D = 0x00;
    *(unsigned char __idata *)0x0070 = 0x00;   /* Heat_Target */
    *(unsigned char __idata *)0x0071 = 0x00;
    *(unsigned char __idata *)0x0066 = 0x00;   /* Heat_CycleCount */
    *(unsigned char __idata *)0x0067 = 0x00;
    *(unsigned char __idata *)0x0068 = 0x00;   /* Heat_OnTime */
    *(unsigned char __idata *)0x0069 = 0x00;
    *(unsigned char __idata *)0x006A = 0x00;   /* Dead_HeatVar */
    *(unsigned char __idata *)0x006B = 0x00;
    *(unsigned char __idata *)0x0072 = 0x00;   /* ToggleHelper_CountA */
    *(unsigned char __idata *)0x0073 = 0x00;   /* ToggleHelper_CountB */

    /* external RAM - the working area only; the persistent
     * settings above 0x0790 are deliberately left alone */
    *(unsigned char __xdata *)0x0008 = 0x00;   /* Opt_PumpDoseTime */
    *(unsigned char __xdata *)0x0005 = 0x00;   /* Opt_HashTogglesP4_2 */
    *(unsigned char __xdata *)0x0006 = 0x00;   /* Opt_P4_4_Hysteresis */
    *(unsigned char __xdata *)0x000B = 0x00;   /* Dead_SkippedServiceParam */
    *(unsigned char __xdata *)0x000A = 0x00;   /* TempCalTrim */
    *(unsigned char __xdata *)0x0001 = 0x00;   /* Dead_Xdata0001 */
    *(unsigned char __xdata *)0x0002 = 0x00;
    *(unsigned char __xdata *)0x0003 = 0x00;
    *(unsigned char __xdata *)0x0004 = 0x00;
    *(unsigned char __xdata *)0x0007 = 0x01;   /* Nvram_ValidFlag */
    *(unsigned char __xdata *)0x001A = 0x00;   /* Fragrance_EditBuf */
    *(unsigned char __xdata *)0x001B = 0x00;
    *(unsigned char __xdata *)0x0016 = 0x00;   /* Fragrance_Amount */
    *(unsigned char __xdata *)0x0017 = 0x32;
    *(unsigned char __xdata *)0x0014 = 0x00;   /* Clock_EditBuf */
    *(unsigned char __xdata *)0x0015 = 0x00;
    *(unsigned char __xdata *)0x0012 = 0x00;   /* Setpoint_EditBuf */
    *(unsigned char __xdata *)0x0013 = 0x00;
    *(unsigned char __xdata *)0x0010 = 0x01;   /* Prog_EditIndex */
    *(unsigned char __xdata *)0x0011 = 0x01;   /* Prog_EditStep */
    *(unsigned char __xdata *)0x0018 = 0x00;   /* Prog_TimeFloor */
    *(unsigned char __xdata *)0x0019 = 0x00;
    *(unsigned char __xdata *)0x000C = 0x00;   /* Light_TimerA */
    *(unsigned char __xdata *)0x000D = 0x00;
    *(unsigned char __xdata *)0x000E = 0x00;   /* Light_TimerB */
    *(unsigned char __xdata *)0x000F = 0x00;
    *(unsigned char __xdata *)0x0023 = 0x00;   /* Loopback_LowCount */
    *(unsigned char __xdata *)0x0024 = 0x00;
    *(unsigned char __xdata *)0x002B = 0x00;   /* Loopback_HighCount */
    *(unsigned char __xdata *)0x002C = 0x00;
    *(unsigned char __xdata *)0x0025 = 0x00;   /* RunMode */
    *(unsigned char __xdata *)0x0026 = 0x00;
    *(unsigned char __xdata *)0x0027 = 0x00;   /* FactoryTest_Step */
    *(unsigned char __xdata *)0x0028 = 0x00;
    *(unsigned char __xdata *)0x0029 = 0x00;   /* Dead_TestCounter */
    *(unsigned char __xdata *)0x002A = 0x00;
    *(unsigned char __xdata *)0x0034 = 0x00;   /* WriteOnly_TempPrevAsLong */
    *(unsigned char __xdata *)0x0035 = 0x00;   /* WriteOnly_TempPrevAsLong_1 */
    *(unsigned char __xdata *)0x0036 = 0x00;
    *(unsigned char __xdata *)0x0037 = 0x00;
    *(unsigned char __xdata *)0x0032 = 0x00;   /* Dead_TempVar */
    *(unsigned char __xdata *)0x0033 = 0x00;
    *(unsigned char __xdata *)0x002D = 0x00;   /* Adc_Accum */
    *(unsigned char __xdata *)0x002E = 0x00;
    *(unsigned char __xdata *)0x002F = 0x00;   /* Adc_SampleCount */
    *(unsigned char __xdata *)0x0030 = 0x01;   /* Temp_Linearised */
    *(unsigned char __xdata *)0x0031 = 0xE0;

    /* bit flags - every record in the table CLEARS its bit */
    *(unsigned char __idata *)0x22 &= ~0x80;   /* In_ServiceModeSelected */
    *(unsigned char __idata *)0x24 &= ~0x10;   /* In_P1_0_SafetyChain */
    *(unsigned char __idata *)0x24 &= ~0x08;   /* In_ExtLightSwitchToggle */
    *(unsigned char __idata *)0x22 &= ~0x20;   /* In_P3_0_Loopback */
    *(unsigned char __idata *)0x22 &= ~0x40;   /* Dead_Bit16 */
    *(unsigned char __idata *)0x21 &= ~0x02;   /* Led_Automatik */
    *(unsigned char __idata *)0x20 &= ~0x02;   /* Led_Hand */
    *(unsigned char __idata *)0x20 &= ~0x80;   /* Led_Temperatur */
    *(unsigned char __idata *)0x21 &= ~0x80;   /* Led_Uhrzeit */
    *(unsigned char __idata *)0x24 &= ~0x40;   /* Led_Licht */
    *(unsigned char __idata *)0x21 &= ~0x20;   /* Led_Duft */
    *(unsigned char __idata *)0x23 &= ~0x80;   /* Led_Abluft */
    *(unsigned char __idata *)0x21 &= ~0x10;   /* Led_Raute */
    *(unsigned char __idata *)0x20 &= ~0x04;   /* Want_Abluft */
    *(unsigned char __idata *)0x20 &= ~0x20;   /* SteamDemand */
    *(unsigned char __idata *)0x21 &= ~0x04;   /* Want_Light_Panel */
    *(unsigned char __idata *)0x22 &= ~0x08;   /* Want_P4_4_ServiceMode */
    *(unsigned char __idata *)0x20 &= ~0x08;   /* Want_Heater_ServiceMode */
    *(unsigned char __idata *)0x23 &= ~0x10;   /* Prog_FragranceEnabled */
    *(unsigned char __idata *)0x22 &= ~0x04;   /* Want_FragrancePump */
    *(unsigned char __idata *)0x21 &= ~0x08;   /* Want_OptionRelay */
    *(unsigned char __idata *)0x21 &= ~0x01;   /* Tick_1Hz_Blink */
    *(unsigned char __idata *)0x23 &= ~0x04;   /* Tick_5s_Alternate */
    *(unsigned char __idata *)0x23 &= ~0x08;   /* Tick_100ms_RepeatPhase */
    *(unsigned char __idata *)0x25 &= ~0x02;   /* DuftScreenActive */
    *(unsigned char __idata *)0x25 &= ~0x08;   /* In_P1_2_EdgeState */
    *(unsigned char __idata *)0x25 &= ~0x40;   /* Dead_Bit2E */
    *(unsigned char __idata *)0x25 &= ~0x10;   /* Heat_HystA */
    *(unsigned char __idata *)0x25 &= ~0x20;   /* Heat_HystB */
    *(unsigned char __idata *)0x25 &= ~0x80;   /* ToggleHelper_Result */
}

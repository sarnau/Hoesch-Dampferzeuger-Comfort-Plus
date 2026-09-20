/* service.c - the installer's menu, reached by moving jumper S101 to
 * "Service". Ui_Dispatch hands over to it entirely while that is selected.
 *
 * ServiceMenuIndex is both the menu position and, for the editable
 * parameters, the EEPROM word address the value is saved to. The display
 * shows index * 100 + value, so the four digits read as "item:value".
 *
 * Indices above 0x5A are the output-exercise items, which is what
 * Out_DirectFromFlags tests for before letting the want-flags drive the
 * relays with no interlocks.
 */

#include "dgplus.h"

#define SVC_VERSION     0x00    /* shows the firmware version */
#define SVC_PUMP_DOSE   0x01
#define SVC_HASH_OPT    0x02
#define SVC_P44_HYST    0x03
#define SVC_TEMP_TRIM   0x04
#define SVC_SUMMARY     0x09
#define SVC_OUT_FIRST   0x5B
#define SVC_OUT_LAST    0x60
#define SVC_WRAP        0x61

#define TOGGLE_REARM    4       /* UP re-arms only while CountB is below this */
#define TOGGLE_TIMEOUT  0x78    /* 120 passes = 3 s, then it drops out again */

/* An output-exercise item: UP asserts the output, it drops out by itself after
 * 3 s, and '#' moves to the next item. The caller copies the result into
 * whichever want-flag and LED the item exercises.
 *
 * Note the sense of the counter. The FIRST press asserts - the test is
 * CountB < 4, not CountB >= 3 - and CountB then limits how many times the
 * output may be re-armed before '#' resets it. An earlier reconstruction had
 * this inverted, so nothing came on at all; simulation caught it as P4 reading
 * 0x3F in the original (steam and heater energised) against 0xFF here. */
void Key_ToggleHelper(unsigned char shown)
{
    switch (Keys) {

    case KEY_EDGE | KEY_UP:
        if (!ToggleHelper_Result)
            ToggleHelper_CountB++;
        if (ToggleHelper_CountB < TOGGLE_REARM) {
            ToggleHelper_Result = 1;
            shown = 1;
        }
        break;

    case KEY_EDGE | KEY_RAUTE:
        shown               = 0;
        ToggleHelper_CountB = 0;
        ToggleHelper_Result = 0;
        ToggleHelper_CountA = 0;
        ServiceMenuIndex++;
        return;

    default:
        break;
    }

    if (ToggleHelper_Result) {
        ToggleHelper_CountA++;
        shown = 1;
    }
    if (ToggleHelper_CountA >= TOGGLE_TIMEOUT) {
        ToggleHelper_CountA = 0;
        ToggleHelper_Result = 0;
        shown               = 0;
    }

    ScreenNum = ScreenNum_Value;
    DispValue = ServiceMenuIndex * 100 + shown;
}

/* One editable byte parameter. '#' writes it to the EEPROM at the word
 * address that IS the menu index, then steps to the next item. */
void Service_EditByteParam(unsigned char xdata *value, unsigned char minValue)
{
    switch (Keys) {

    case KEY_EDGE | KEY_UP:
        if (*value < Service_MaxValue)
            (*value)++;
        break;

    case KEY_EDGE | KEY_DOWN:
        if (*value > minValue)
            (*value)--;
        break;

    case KEY_EDGE | KEY_RAUTE:
        Eep_WriteByteAt(ServiceMenuIndex, *value);
        ServiceMenuIndex++;
        RauteLedFlashTimer = 40;
        break;

    default:
        break;
    }

    ScreenNum = ScreenNum_Value;
    DispValue = ServiceMenuIndex * 100 + *value;
}

/* The temperature calibration, in 0.1 C steps, clamped to +/- 10.0 C. The
 * live measurement is shown while editing so it can be set against a
 * reference thermometer. */
void Service_EditTempTrim(void)
{
    switch (Keys) {

    case KEY_EDGE | KEY_UP:
        if ((signed char)TempCalTrim < 100)
            TempCalTrim += 5;
        break;

    case KEY_EDGE | KEY_DOWN:
        if ((signed char)TempCalTrim > -100)
            TempCalTrim -= 5;
        break;

    case KEY_EDGE | KEY_RAUTE:
        Eep_WriteByteAt(ServiceMenuIndex, TempCalTrim);
        ServiceMenuIndex   = SVC_SUMMARY;
        RauteLedFlashTimer = 40;
        break;

    default:
        break;
    }

    DispValue = Temperature;
    ScreenNum = ScreenNum_TemperatureBlink;
}

void Service_MenuStateMachine(void)
{
    Led_Automatik      = 0;
    Led_Hand           = 0;
    Led_Temperatur     = 0;
    Led_Uhrzeit        = 0;
    Led_Licht          = 0;
    Led_Duft           = 0;
    Led_Abluft         = 0;
    Want_FragrancePump = 0;

    Led_Raute = (RauteLedFlashTimer != 0);
    if (Led_Raute)
        RauteLedFlashTimer--;

    /* the whole programme matrix blinks, so it is obvious the machine is not
     * in normal operation */
    if (Tick_1Hz_Blink) {
        LedMatrixIdx_Row1or2 = 9;
        LedMatrixIdx_Row3    = 9;
    } else {
        LedMatrixIdx_Row1or2 = 0;
        LedMatrixIdx_Row3    = 0;
    }

    if (ServiceMenuIndex > SVC_OUT_LAST)
        ServiceMenuIndex = 0;

    switch (ServiceMenuIndex) {

    case SVC_VERSION:
        /* 0x0300 through the nibble renderer with a 'U' prefix reads as
         * "U3.00" - the firmware version */
        DispValue = 0x0300;
        ScreenNum = ScreenNum_NibblesU;

        if (Keys == (KEY_EDGE | KEY_RAUTE)) {
            ServiceMenuIndex++;
            RauteLedFlashTimer = 40;
        }

        /* '#' + both arrows held for 2 s resets the service parameters */
        if (Keys == (KEY_RAUTE | KEY_DOWN | KEY_UP) &&
            KeyHoldCount >= LONGPRESS_2S_SVC) {
            Opt_PumpDoseTime    = 15;
            Opt_HashTogglesP4_2 = 0;
            Opt_P4_4_Hysteresis = 0;
            TempCalTrim         = 0;
            ScreenNum           = ScreenNum_Dashes;
        }
        break;

    case SVC_PUMP_DOSE:
        Service_MaxValue = 30;
        Service_EditByteParam(&Opt_PumpDoseTime, 0);
        break;

    case SVC_HASH_OPT:
        Service_MaxValue = 1;
        Service_EditByteParam(&Opt_HashTogglesP4_2, 0);
        break;

    case SVC_P44_HYST:
        Service_MaxValue = 1;
        Service_EditByteParam(&Opt_P4_4_Hysteresis, 0);
        break;

    case SVC_TEMP_TRIM:
        Service_EditTempTrim();
        break;

    case SVC_SUMMARY:
        ScreenNum = ScreenNum_Value;
        DispValue = ServiceMenuIndex * 100;

        if (Keys == (KEY_EDGE | KEY_DOWN)) {
            /* drop into the output-exercise section with everything off */
            SteamDemand              = 0;
            Want_Abluft              = 0;
            Want_Light_Panel         = 0;
            Want_OptionRelay         = 0;
            Prog_FragranceEnabled    = 0;
            Want_Heater_ServiceMode  = 0;
            Want_P4_4_ServiceMode    = 0;
            Setpoint_EditBuf         = 0;
            Clock_EditBuf            = 0x5DC0;
            ServiceMenuIndex         = SVC_OUT_FIRST;
        }

        if (Keys == (KEY_EDGE | KEY_RAUTE)) {
            ServiceMenuIndex   = SVC_WRAP;      /* > SVC_OUT_LAST: wraps to 0 */
            RauteLedFlashTimer = 40;
        }
        break;

    /* the output-exercise items: each drives one want-flag and its LED */
    case 0x5B:
        Key_ToggleHelper(0);
        SteamDemand             = ToggleHelper_Result;
        Want_Heater_ServiceMode = ToggleHelper_Result;
        Led_Hand                = ToggleHelper_Result;
        break;

    case 0x5C:
        Key_ToggleHelper(0);
        Want_Abluft = ToggleHelper_Result;
        Led_Abluft  = ToggleHelper_Result;
        break;

    case 0x5D:
        Key_ToggleHelper(0);
        Want_P4_4_ServiceMode = ToggleHelper_Result;
        Led_Uhrzeit           = ToggleHelper_Result;
        break;

    case 0x5E:
        Key_ToggleHelper(0);
        Want_Light_Panel = ToggleHelper_Result;
        Led_Licht        = ToggleHelper_Result;
        break;

    case 0x5F:
        Key_ToggleHelper(0);
        Want_OptionRelay = ToggleHelper_Result;
        Led_Raute        = ToggleHelper_Result;
        break;

    case 0x60:
        Key_ToggleHelper(0);
        Want_FragrancePump = ToggleHelper_Result;
        Led_Duft           = ToggleHelper_Result;
        break;

    default:
        break;
    }
}

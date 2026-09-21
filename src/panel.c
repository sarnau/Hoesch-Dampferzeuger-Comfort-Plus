/* panel.c - the devices on the panel I2C bus: keyboard, display, LEDs.
 *
 *      slave 0x20   PCF8574   8 key inputs
 *      slave 0x21   PCF8574   6 LEDs (bits 2..7) + 2 key inputs (bits 0,1)
 *      slave 0x22   PCF8574   8 LEDs - programme matrix rows 1 and 2
 *      slave 0x23   PCF8574   6 LEDs (bits 0,1,2,3,5,6); 4 and 7 unused
 *      slave 0x38   SAA1064   the four-digit display
 *
 * 20 LEDs and 10 keys, which is exactly what the Bedientableau has.
 *
 * NOTE: splitting the bus primitives (panel_i2c.c) from the devices here is a
 * judgement call. Nothing in the image says whether the author used one file
 * or two - the bit-bang routines touch only bit variables, so the init table
 * gives no evidence either way.
 */

#include "dgplus.h"

extern code const unsigned char SevenSegFont[16];   /* CODE:1745 */
extern code const unsigned char LedBitTable[];      /* CODE:1755, 1-of-N decoder */

/* Scan the keyboard.
 *
 * Both expanders read inverted, so a pressed key is a 1. A scan is accepted
 * only if neither slave failed to acknowledge and two consecutive scans agree.
 *
 * Keys is the pair (slave 0x21 << 8) | slave 0x20, and bit 15 is set on the
 * scan where the state CHANGED. That is why the code elsewhere tests for
 * 0x8000-something to mean "just pressed" and the same value without bit 15 to
 * mean "still held" - it is an edge flag, not a repeat counter.
 *
 * KeyHoldCount advances while the state is unchanged, so with nothing pressed
 * it doubles as the idle timer behind the 1 s, 2 s, 5 s and 15 s timeouts. It
 * saturates rather than wrapping. */
void Panel_ReadKeys_PCF8574(void)
{
    unsigned char failed;                 /* RECONSTRUCTION: a bit local; the compiler
                                 * placed it in the shared scratch bit 0x30 */

    Keys &= 0x7FFF;
    KeysPrev = KeysStable;

    failed = 0;

    I2C_Start_SendAddr(0x21, 1);
    I2C_SendNackOrBit = 1;
    I2C_ReadByte();
    I2C_Stop();
    KeysNew_S21 = ~I2C_RxByte & 0x03;
    KeysNew_S20 = 0;
    failed |= (Panel_I2C_AckBit != 0);

    I2C_Start_SendAddr(0x20, 1);
    I2C_SendNackOrBit = 1;
    I2C_ReadByte();
    I2C_Stop();
    KeysNew_S20 |= ~I2C_RxByte;
    failed |= (Panel_I2C_AckBit != 0);

    if (!failed)
        KeysStable = ((unsigned int)KeysNew_S21 << 8) | KeysNew_S20;

    if (!failed && KeysStable == KeysPrev) {
        if (KeysStable == Keys) {
            if (KeyHoldCount != 0xFFFF)
                KeyHoldCount++;
        } else {
            KeyHoldCount = 0;
            Keys = KeysStable | 0x8000;
        }
    }
}

/* Control byte 0x47: dynamic four-digit mode, both digit pairs on, 12 mA. */
void Panel_WriteDisplay_SAA1064(void)
{
    I2C_Start_SendAddr(0x38, 0);
    I2C_WriteByte_GetAck(0x00);         /* instruction: control register */
    I2C_WriteByte_GetAck(0x47);
    I2C_WriteByte_GetAck(Disp_Digit[0]);
    I2C_WriteByte_GetAck(Disp_Digit[1]);
    I2C_WriteByte_GetAck(Disp_Digit[2]);
    I2C_WriteByte_GetAck(Disp_Digit[3]);
    I2C_Stop();
}

/* LEDs are active low, hence the complement. Slave 0x20 is released to all
 * ones because it is the key input port. */
void Panel_WriteLeds_PCF8574(void)
{
    I2C_Start_SendAddr(0x20, 0);
    I2C_WriteByte_GetAck(0xFF);
    I2C_Stop();

    I2C_Start_SendAddr(0x22, 0);
    I2C_WriteByte_GetAck(~LedByte_Slave22);
    I2C_Stop();

    I2C_Start_SendAddr(0x21, 0);
    I2C_WriteByte_GetAck(~LedByte_Slave21);
    I2C_Stop();

    I2C_Start_SendAddr(0x23, 0);
    I2C_WriteByte_GetAck(~LedByte_Slave23);
    I2C_Stop();
}

/* Build the three LED bytes from the indicator flags.
 *
 * The programme indicators are a 4 x 3 matrix: columns are the four steam
 * programmes, rows are the steam ON time, the steam OFF time, and whether that
 * programme uses fragrance. Rows 1 and 2 are one decoded byte, row 3 is the
 * upper nibble of another - the caller adds 4 to the row-1 index to reach
 * row 2, which is why one table serves both. */
void Panel_PackLeds(void)
{
    LedByte_Slave22 = LedBitTable[LedMatrixIdx_Row1or2];
    LedByte_Slave21 = LedBitTable[LedMatrixIdx_Row3] << 4;

    if (Led_Hand)      LedByte_Slave21 |= 0x08;
    if (Led_Automatik) LedByte_Slave21 |= 0x04;
    LedByte_Slave21 &= 0xFC;            /* bits 1:0 are key inputs, never driven */

    LedByte_Slave23 = 0;
    if (Led_Temperatur) LedByte_Slave23 |= 0x01;
    if (Led_Uhrzeit)    LedByte_Slave23 |= 0x02;
    if (Led_Licht)      LedByte_Slave23 |= 0x04;
    if (Led_Duft)       LedByte_Slave23 |= 0x08;
    if (Led_Abluft)     LedByte_Slave23 |= 0x20;
    if (Led_Raute)      LedByte_Slave23 |= 0x40;
}

/* Choose a screen, fill the digits, then ship display, LEDs and key port.
 *
 * Runs once per main-loop pass. Screen 6 has a slot and a body but nothing in
 * the ROM ever selects it.
 *
 * Blink_ColonOff is the COMPLEMENT of the 1 Hz flag, and the tail strips the
 * decimal point from digits 0 and 1 when it is set - that is how the colon is
 * made to blink. */
void Panel_Update(void)
{
    Blink_ColonOff = 0;

    switch (ScreenNum) {
    case ScreenNum_Dashes:
        Disp_ShowDashes();
        break;

    case ScreenNum_Clock:
        Disp_RenderClock_HHMM();
        break;

    case ScreenNum_ClockBlink:
        Disp_RenderClock_HHMM();
        Blink_ColonOff = !Tick_1Hz_Blink;
        break;

    case ScreenNum_Temperature:
        Disp_RenderTemperature();
        break;

    case ScreenNum_TemperatureBlink:
        Disp_RenderTemperature();
        Blink_ColonOff = !Tick_1Hz_Blink;
        break;

    case ScreenNum_Fault:
        /* the whole display is blanked on the other half of the blink, so the
         * fault code flashes rather than just its colon */
        if (Tick_1Hz_Blink) {
            Disp_RenderNibbles();
            Disp_Digit[0] = 0x40;               /* bare g segment, a dash */
            Disp_Digit[1] = SevenSegFont[0x0F]; /* 'F' */
        } else {
            Disp_Digit[0] = 0;
            Disp_Digit[1] = 0;
            Disp_Digit[2] = 0;
            Disp_Digit[3] = 0;
        }
        break;

    /* ScreenNum_Nibbles (0x06) is DELIBERATELY ABSENT.
     *
     * The original has a case here, at CODE:16B2, whose whole body is a call
     * to Disp_RenderNibbles. Nothing can ever select it: every instruction in
     * the ROM that writes ScreenNum was enumerated - seventeen immediates
     * carrying 1, 2, 3, 4, 5, 7, 8, 9, 0x0A and 0x0B, and three computed
     * writes at CODE:1E06, CODE:111D and CODE:22F2, each preceded by CLR A
     * and so storing Dashes. No instruction stores 6. sim/states.py confirms
     * it from the other side: over every scenario in the harness, eleven of
     * the twelve screens are dispatched and this is the one that never is.
     *
     * It is dropped here because this file is meant to read as source. Note
     * what that costs: src/ no longer accounts for every case in the
     * original's dispatch table. decompiled/dgplus.c still does, and
     * FIRMWARE-ANALYSIS.md 30 records the value. */

    case ScreenNum_NibblesU:
        Disp_RenderNibbles();
        Disp_Digit[0] = 0x3E;           /* 'U' */
        Disp_Digit[1] |= 0x80;
        break;

    case ScreenNum_Value:
        Disp_Render4Digit();
        Disp_Digit[0] |= 0x80;
        Disp_Digit[1] |= 0x80;
        break;

    case ScreenNum_ProgFragranceOn:
        Disp_Digit[0] = 0x00;
        Disp_Digit[1] = 0x73;           /* 'P' */
        Disp_Digit[2] = 0x00;
        Disp_Digit[3] = 0x06;           /* 'I' - the steam-on-time row mark */
        break;

    case ScreenNum_ProgFragranceOff:
        Disp_Digit[0] = 0x00;
        Disp_Digit[1] = 0x73;           /* 'P' */
        Disp_Digit[2] = 0x00;
        Disp_Digit[3] = 0x3F;           /* '0' */
        break;

    case ScreenNum_ValueBlink:
        Disp_Render4Digit_BlankLeading();
        Blink_ColonOff = !Tick_1Hz_Blink;
        break;

    default:
        break;
    }

    if (Blink_ColonOff) {
        Disp_Digit[0] &= 0x7F;
        Disp_Digit[1] &= 0x7F;
    }

    Panel_WriteDisplay_SAA1064();
    Panel_PackLeds();
    Panel_WriteLeds_PCF8574();
}

/* Build the indicator flags for the normal display, and choose what the
 * digits show.
 *
 * Most key LEDs simply follow their function. Three of them instead FLASH at
 * 10 Hz while their key is held - Automatik, Temperatur, Uhrzeit, and Duft -
 * which is the feedback for the 2 s long press that the top-level menu is
 * waiting for. Holding the reset combination lights the whole matrix the same
 * way, using decoder index 9.
 *
 * With nothing held, the display alternates between the clock and the
 * measured temperature on the slow divider. Holding Uhrzeit or Temperatur
 * shows that value directly; holding an arrow previews the fragrance amount.
 */
void Panel_BuildIndicatorFlags(void)
{
    if (Keys == KEY_AUTOMATIK)
        Led_Automatik = Tick_100ms_RepeatPhase;
    else
        Led_Automatik = (Nvram_AutoModeFlag == 1);

    Led_Hand = (SteamDemand && Nvram_AutoModeFlag == 0);

    Led_Temperatur = (Keys == KEY_TEMPERATUR && Tick_100ms_RepeatPhase);
    Led_Uhrzeit    = (Keys == KEY_UHRZEIT    && Tick_100ms_RepeatPhase);

    /* the lamp state is the panel flag XORed with the wall switch */
    Led_Licht  = Want_Light_Panel ^ In_ExtLightSwitchToggle;
    Led_Abluft = Want_Abluft;

    if (Keys == KEY_DUFT)
        Led_Duft = Tick_100ms_RepeatPhase;
    else
        Led_Duft = (Prog_FragranceEnabled && Nvram_AutoModeFlag == 0);

    if (RauteLedFlashTimer != 0) {
        RauteLedFlashTimer--;
        Led_Raute = 1;                  /* the acknowledgement flash */
    } else {
        Led_Raute = (Want_OptionRelay && UiState == UiState_Normal);
    }

    /* the programme matrix shows which programme is running */
    if (Nvram_AutoModeFlag == 1) {
        LedMatrixIdx_Row1or2 = SteamDemand           ? Prog_EditIndex : 0;
        LedMatrixIdx_Row3    = Prog_FragranceEnabled ? Prog_EditIndex : 0;
    } else {
        LedMatrixIdx_Row1or2 = 0;
        LedMatrixIdx_Row3    = 0;
    }

    /* holding '#' + both arrows flashes everything: the reset is armed */
    if (Keys == (KEY_RAUTE | KEY_DOWN | KEY_UP)) {
        if (Tick_100ms_RepeatPhase) {
            LedMatrixIdx_Row1or2 = 9;   /* decoder index 9 = all on */
            LedMatrixIdx_Row3    = 9;
        } else {
            LedMatrixIdx_Row1or2 = 0;
            LedMatrixIdx_Row3    = 0;
        }
    }

    if (ErrorCode != 0) {
        ScreenNum = ScreenNum_Fault;
        DispValue = ErrorCode;
        return;
    }

    if (Keys != KEY_UHRZEIT && Keys != KEY_TEMPERATUR) {
        if (!Tick_5s_Alternate) {
            DispValue = RTC_GetMinutesSinceMidnight();
            ScreenNum = ScreenNum_Clock;
        } else {
            DispValue = Temperature;
            ScreenNum = ScreenNum_Temperature;
        }
        return;
    }

    if (Keys == KEY_UHRZEIT) {
        DispValue = RTC_GetMinutesSinceMidnight();
        ScreenNum = ScreenNum_Clock;
    }

    if (Keys == KEY_TEMPERATUR) {
        DispValue = BE16(Nvram_Setpoint);   /* the SETPOINT, not the measurement */
        ScreenNum = ScreenNum_Temperature;
    }

    if (Keys == (KEY_EDGE | KEY_UP) || Keys == (KEY_EDGE | KEY_DOWN)) {
        DispValue = Fragrance_Amount;
        ScreenNum = ScreenNum_ValueBlink;
    }
}

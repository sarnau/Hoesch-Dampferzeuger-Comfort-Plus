/* clock_nvram.c - the M48T02 TimeKeeper: battery-backed RAM plus a BCD clock.
 *
 * 2 KB at XDATA 0x0000..0x07FF, reached with MOVX. The last eight bytes are
 * the clock:
 *      0x07F8  control   bit 7 WRITE, unsigned char 6 READ
 *      0x07F9  seconds   bit 7 = ST, the oscillator stop
 *      0x07FA  minutes   0x07FB hours   0x07FC day
 *      0x07FD  date      0x07FE month   0x07FF year
 *
 * Setting READ freezes the user-visible registers so a reading cannot be torn
 * by a carry; setting WRITE lets them be updated. Both must be cleared again.
 *
 * This is the "Eprom Time Keeper" of the wiring diagram, and the reason
 * programmed times survive a power cut.
 *
 * The Ptr_Rtc* pointer variables that appear all over the disassembly here are
 * the compiler materialising XDATA pointers, reloaded at the top of every
 * function that uses them, so they are dropped here.
 *
 * That is NOT true of all of them. Ptr_Prog is a real cursor: the programme
 * editor sets it on entry and increments it as each programme is accepted,
 * so its value has to survive between calls. Dropping it made the editor
 * write through an uninitialised pointer and silently edit nothing - which
 * only showed up when the editor was actually driven in the simulator.
 */

#include "dgplus.h"

#define MINUTES_PER_DAY     1440
#define ERR_NVRAM           6       /* F:06, "Programmierdaten verlorengegangen" */

/* This is the code Ghidra lists as a separate function, RTC_CheckValid_SetF06
 * @CODE:0100: NVRAM_ValidateAll falls straight through into it and
 * RTC_GetMinutesSinceMidnight jumps to it. Two entries into one tail is what
 * a called function looks like once the compiler has turned the last call
 * into a jump, so it is written as one here.
 *
 * Shared tail of the two validity checks: latch the result and, on failure,
 * drop into the factory-defaults screen with F:06 showing. */
static void Nvram_SetValid(unsigned char ok)
{
    if (ok) {
        UiState         = UiState_Normal;
        Nvram_ValidFlag = UiState_Normal;
    } else {
        Nvram_AutoModeFlag    = 0;      /* leave automatic mode */
        Nvram_AutoModeFlagInv = 1;
        Nvram_ValidFlag       = UiState_ErrorDisplay;
        UiState               = UiState_LoadingDefaults;
        ErrorCode             = ERR_NVRAM;
    }
}

unsigned int RTC_GetMinutesSinceMidnight(void)
{
    unsigned char h, m;
    unsigned int minutes;

    Rtc_Control = 0x40;                 /* READ: freeze the registers */
    h = Rtc_Hours;
    m = Rtc_Minutes;
    Rtc_Control = 0;

    minutes = ((h & 0x30) >> 4) * 600   /* BCD tens of hours   */
            + ( h & 0x0F)       *  60   /* BCD units of hours  */
            + ((m & 0x70) >> 4) *  10   /* BCD tens of minutes */
            + ( m & 0x0F);

    if (minutes > MINUTES_PER_DAY) {
        ErrorCode       = ERR_NVRAM;
        UiState         = UiState_LoadingDefaults;
        Nvram_ValidFlag = UiState_ErrorDisplay;
    }

    return minutes;
}

/* stopOscillator sets the ST bit, which parks the crystal. */
void RTC_SetTimeOfDay(unsigned int minutes, unsigned char stopOscillator)
{
    unsigned char hoursTens, hoursUnits, minutesTens;

    Rtc_Control = 0x80;                 /* WRITE */

    hoursTens  = minutes / 600;  minutes -= hoursTens  * 600;
    hoursUnits = minutes /  60;  minutes -= hoursUnits *  60;
    Rtc_Hours = (hoursTens * 16 + hoursUnits) & 0x3F;

    /* binary to BCD by adding 6 for every ten */
    minutesTens = minutes / 10;
    Rtc_Minutes = (minutes + minutesTens * 6) & 0x7F;

    Rtc_Seconds = stopOscillator ? 0x80 : 0x00;

    Rtc_Control = 0;
}

/* Start-up plausibility check of everything held in the TimeKeeper.
 *
 *  - the auto-mode flag and its inverse must be a complementary pair
 *  - the setpoint must be 100..700, i.e. 10.0 .. 70.0 C. NOTE this is WIDER
 *    than the editor's own clamp of 10.0 .. 55.0 C
 *  - the four programmes must be in ascending, non-overlapping order: each
 *    on-time at or after the previous programme's off-time
 *  - the last off-time must still be inside the day
 *
 * Every test is ANDed into one flag, so the first failure is not reported
 * separately - any failure means F:06 and a reload of the defaults. */
void NVRAM_ValidateAll(void)
{
    unsigned char ok;
    unsigned char i;
    unsigned int prevOff;
    SteamProgramme xdata *prog;

    /* The auto-mode flag is stored as a complementary pair, the same Annex H
     * measure as the relay flags - but verified ONCE, here at power-on, and
     * NOT re-derived on the read path: every other use in the firmware reads
     * a lone Nvram_AutoModeFlag == 1. That is reasonable for battery-backed
     * memory, where the threats are bit rot, a failing cell and a torn write,
     * all of which are present at power-on. It does mean a corruption after
     * start-up is believed until the next reset. */
    ok = ((Nvram_AutoModeFlag == 1 && Nvram_AutoModeFlagInv == 0) ||
          (Nvram_AutoModeFlag == 0 && Nvram_AutoModeFlagInv == 1));

    ok &= (BE16(Nvram_Setpoint) >= 100 && BE16(Nvram_Setpoint) <= 700);

    prevOff = 0;
    prog = &Nvram_Prog1;
    for (i = 1; i <= 4; i++) {
        ok &= (BE16(prog->on_time) >= prevOff);
        ok &= (BE16(prog->off_time) >= BE16(prog->on_time));
        prevOff = BE16(prog->off_time);
        prog++;
    }
    ok &= (prevOff <= MINUTES_PER_DAY);

    Nvram_SetValid(ok);
}

/* Rewrite the TimeKeeper contents after F:06.
 *
 * This is a STEP function, not a loop: it is called once per main-loop pass
 * from Ui_Dispatch while UiState is UiState_LoadingDefaults, and counts 120
 * passes - about 3 seconds - before finishing. The defaults themselves are
 * rewritten on every one of those passes, which is harmless and simpler than
 * tracking whether they have been done.
 *
 * The oscillator handling is the M48T02 start-up procedure: clear the ST bit
 * in the seconds register, and set the bit in the hours register that the
 * datasheet calls FT, before finally zeroing the whole calendar.
 *
 * NOTE the last line but one. Nvram_ValidFlag is typed as a UiState, because
 * that is what it holds: its only two values are UiState_Normal and
 * UiState_ErrorDisplay, and its only read in the whole ROM is the one below,
 * which assigns it straight into UiState. Nothing ever tests it, so despite
 * the name it is not a validity flag at all - it carries the state to RESUME
 * into when the load finishes.
 *
 * Nor is it really persistent: the C51 init table writes UiState_Normal into
 * it on every reset. It lives in the TimeKeeper only because the M48T02 IS
 * this machine's entire XDATA space. */
void NVRAM_LoadFactoryDefaults(void)
{
    unsigned char i;
    SteamProgramme xdata *prog;

    ScreenNum            = ScreenNum_Dashes;
    LedMatrixIdx_Row1or2 = 0;
    LedMatrixIdx_Row3    = 0;

    prog = &Nvram_Prog1;
    for (i = 1; i <= 4; i++) {
        BE16_SET(prog->on_time,  0);
        BE16_SET(prog->off_time, 0);
        prog->fragrance = 1;
        prog++;
    }

    BE16_SET(Nvram_Setpoint,        480);   /* 48.0 C, documented default */
    BE16_SET(Nvram_FragranceAmount,  50);   /* documented default dose    */

    if (Defaults_StepCount == 0) {
        Rtc_Control  = 0x80;                /* WRITE */
        Rtc_Seconds &= 0x7F;                /* clear ST: start the oscillator */
        Rtc_Hours   |= 0x80;
        Rtc_Control  = 0;
    }

    Defaults_StepCount++;

    if (Defaults_StepCount > 120) {
        Rtc_Control  = 0x80;
        Rtc_Seconds  = 0;
        Rtc_Minutes  = 0;
        Rtc_Hours    = 0;
        Rtc_Day      = 0;
        Rtc_Date     = 0;
        Rtc_Month    = 0;
        Rtc_Year     = 0;
        Rtc_Control  = 0;

        Defaults_StepCount = 0;
        UiState            = Nvram_ValidFlag;   /* the resume state */
        Nvram_ValidFlag    = UiState_Normal;
    }
}

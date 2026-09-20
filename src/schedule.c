/* schedule.c - the 24-hour programme timer, the fragrance dosing cycle, and
 * the optional '#'-key relay.
 */

#include "dgplus.h"

#define ERR_NO_PROGRAMMES   3       /* F:03 */
#define FRAGRANCE_MIN_TEMP  350     /* 35.0 C - stated in the manual */
#define PASSES_PER_SECOND   40      /* 25 ms per pass */

/* Four programmes, each a switch-on and switch-off time in minutes since
 * midnight plus a fragrance flag.
 *
 * The whole thing is gated on the Muenz input first: with that contact open,
 * steam demand is forced to zero here on every pass regardless of mode. */
void Auto_EvaluateSchedule(void)
{
    unsigned char i;
    unsigned int now;
    unsigned int totalSpan;
    SteamProgramme xdata *prog;

    if (!P1_1_DebounceState) {
        SteamDemand = 0;
        return;
    }

    if (Nvram_AutoModeFlag == 1) {

        SteamDemand = 0;
        now = RTC_GetMinutesSinceMidnight();

        Prog_EditIndex = 1;
        prog = &Nvram_Prog1;
        totalSpan = 0;

        for (i = 1; i <= 4; i++) {
            totalSpan += BE16(prog->off_time) - BE16(prog->on_time);

            if (now >= BE16(prog->on_time) && now < BE16(prog->off_time)) {
                SteamDemand = 1;
                Setpoint = BE16(Nvram_Setpoint);
                if (prog->fragrance == 1)
                    Prog_FragranceEnabled = 1;
                else if (prog->fragrance == 0)
                    Prog_FragranceEnabled = 0;
                break;
            }

            prog++;
            Prog_EditIndex++;
        }

        /* all four programmes zero-length: there is nothing to run */
        if (totalSpan == 0) {
            ErrorCode             = ERR_NO_PROGRAMMES;
            Nvram_AutoModeFlag    = 0;
            Nvram_AutoModeFlagInv = 1;
            UiState               = UiState_ErrorDisplay;
        }

    } else {
        /* manual mode: the Hand key toggles steam */
        Setpoint = BE16(Nvram_Setpoint);

        if (Keys == (KEY_EDGE | KEY_HAND))
            SteamDemand = !Req_P4_6_Steam_On;
    }
}

/* The pump runs in bursts: a free-running counter of period
 * (amount * 40) passes, with the pump on for the first Opt_PumpDoseTime of
 * them - up to 30 passes, so at most 0.75 s per cycle.
 *
 * Note the sense of the stored amount. Fragrance_ClampAndShow displays
 * 100 - value, so the stored byte is the COMPLEMENT of the dose the user sees:
 * a higher displayed dose is a smaller stored value, a shorter period, and
 * therefore more frequent dosing. Displayed 99 gives a 1 s cycle, 50 gives
 * 50 s, 1 gives 99 s. */
void FragrancePump_DoseTimer(void)
{
    Fragrance_Amount  = BE16(Nvram_FragranceAmount);
    Fragrance_EditBuf = BE16(Nvram_FragranceAmount);
    FragrancePeriod   = BE16(Nvram_FragranceAmount) * PASSES_PER_SECOND;

    if (!SteamDemand) {
        Prog_FragranceEnabled = 0;
        return;
    }

    /* in manual mode the Duft key turns dosing on and off */
    if (Keys == (KEY_EDGE | KEY_DUFT) && Nvram_AutoModeFlag == 0)
        Prog_FragranceEnabled = !Prog_FragranceEnabled;

    if (Prog_FragranceEnabled && Temperature >= FRAGRANCE_MIN_TEMP) {

        if (PumpDoseCount < FragrancePeriod)
            PumpDoseCount++;
        else
            PumpDoseCount = 0;

        Want_FragrancePump = (PumpDoseCount < Opt_PumpDoseTime);

    } else {
        Want_FragrancePump = 0;
        PumpDoseCount      = 0;
    }
}

/* P4.2 exists for an installation-specific extra. Enabled by a service
 * parameter; when enabled, '#' from the normal display toggles it, and this is
 * its only driver outside service mode. */
void Option_HashKeyTogglesP4_2(void)
{
    if (Opt_HashTogglesP4_2 == 1) {
        if (UiState == UiState_Normal && Keys == (KEY_EDGE | KEY_RAUTE))
            Want_OptionRelay = !Want_OptionRelay;
    } else {
        Want_OptionRelay = 0;
    }
}

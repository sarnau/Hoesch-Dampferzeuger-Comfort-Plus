/* heater.c - time-proportional PI control of the heating contactor.
 *
 * The period is 400 main-loop passes = 10 s. Once per period the integral term
 * moves by one count toward the setpoint and the on-time is recomputed as
 * 8 * error; within the period the contactor is on while the pass counter is
 * below the on-time.
 *
 * Runs only while steam is enabled AND the water-level input is made. There is
 * no start-up timer: the manual's "heater comes on after about 10 minutes" is
 * simply how long the vessel takes to fill.
 *
 * P4.7 -> 74HCT540 -> ULN2003A -> K101 -> X101 -> STB 135 C -> contactor.
 * The limiter is in series and the firmware can neither see nor override it.
 */

#include "dgplus.h"

#define HEAT_PERIOD     400     /* main-loop passes: 10 s at 25 ms */
#define INTEGRAL_MAX    50
#define OVERSHOOT_STOP  50      /* 5.0 C above setpoint blocks the contactor */

void Heater_Regulate(void)
{
    if (Req_P4_6_Steam_On && In_P1_0_SafetyChain) {

        Req_P4_4_On = 1;  Req_P4_4_Off = 0;

        if (Heat_CycleCount < HEAT_PERIOD) {
            Heat_CycleCount++;
        } else {
            Heat_CycleCount = 0;

            if (Temperature <= Setpoint) {
                Heat_Integral++;
                if (Heat_Integral > INTEGRAL_MAX)
                    Heat_Integral = INTEGRAL_MAX;
            }
            if (Temperature > Setpoint) {
                Heat_Integral--;
                if (Heat_Integral < 0)
                    Heat_Integral = 0;
            }

            Heat_Target = Setpoint + Heat_Integral;

            if (Temperature > Heat_Target)
                Heat_Error = 0;
            else
                Heat_Error = Heat_Target - Temperature;

            if (Heat_Error == 0)
                Heat_OnTime = 0;
            else
                Heat_OnTime = Heat_Error << 3;      /* 8 * error */
        }

        if (Heat_CycleCount > Heat_OnTime ||
            Temperature > Setpoint + OVERSHOOT_STOP) {
            Req_P4_7_Heater_On = 0;  Req_P4_7_Heater_Off = 1;
        } else {
            Req_P4_7_Heater_On = 1;  Req_P4_7_Heater_Off = 0;
        }

    } else {
        Req_P4_4_On        = 0;  Req_P4_4_Off        = 1;
        Req_P4_7_Heater_On = 0;  Req_P4_7_Heater_Off = 1;
        Heat_CycleCount    = 0;
    }

    /* Service option: drive P4.4 from a latching hysteresis around the
     * setpoint instead of holding it on for the whole regulating period.
     * This runs after the block above and overwrites its P4.4 decision. */
    if (Opt_P4_4_Hysteresis) {

        if (Temperature <= Setpoint)
            Heat_HystA = !Heat_HystB;

        if (Temperature > Setpoint) {
            Heat_HystB = 1;
            Heat_HystA = 0;
        }

        if (!Heat_HystA || !Req_P4_6_Steam_On || !In_P1_0_SafetyChain) {
            Req_P4_4_On = 0;  Req_P4_4_Off = 1;
        } else {
            Req_P4_4_On = 1;  Req_P4_4_Off = 0;
        }

        if (!Req_P4_6_Steam_On) {
            Heat_HystA = 0;
            Heat_HystB = 0;
        }
        if (!In_P1_0_SafetyChain) {
            Heat_HystA = 0;
            Heat_HystB = 0;
        }
    }
}

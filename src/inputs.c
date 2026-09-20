/* inputs.c - the three isolated digital inputs, the service jumper, and the
 * production loopback test.
 *
 * All four inputs are active low and are debounced by requiring two
 * consecutive equal samples. Sampling is throttled by main(): Inputs_SampleAll
 * runs only while RunMode is zero, i.e. not in factory-test mode.
 *
 *      P1.0  X111 23-24  Wasser  water level  -> In_P1_0_SafetyChain
 *      P1.1  X111 21-22  Muenz   coin / external steam enable
 *      P1.2  X111 19-20  Licht   external changeover switch
 *      P3.4  jumper S101 on the base board, Normal / Service
 */

#include "dgplus.h"

/* Water level. Heater_Regulate is gated by this flag alone, with no start-up
 * timer - which is why the manual's "heater comes on after about 10 minutes"
 * is simply fill time. */
void Input_Debounce_P1_0(void)
{
    unsigned char sample;

    P1_0_Prev = P1_0_Last;
    sample = ~P1 & 0x01;
    P1_0_Last = sample;

    if (sample == P1_0_Prev)
        In_P1_0_SafetyChain = (sample != 0);
}

/* Coin timer / external steam enable.
 *
 * This is a LEVEL enable, not a toggle, and the packed state byte is why:
 * bit 1 holds the debounced level and bit 0 says the level has been confirmed.
 * With the contact open the byte never leaves zero, and Auto_EvaluateSchedule
 * forces SteamDemand to zero on every pass. An open Muenz pair means the
 * machine makes no steam at all, in auto and manual mode alike. */
void Input_Debounce_P1_1(void)
{
    unsigned char sample;

    P1_1_Last = P1_1_Prev;
    sample = ~P1 & 0x02;
    P1_1_DebounceState &= ~0x01;

    if (sample == P1_1_Prev && sample != P1_1_DebounceState)
        P1_1_DebounceState = sample | 0x01;

    P1_1_Prev = sample;
}

/* Normal / Service jumper. Switches Ui_Dispatch to the service menu and
 * enables Out_DirectFromFlags. */
void Input_Debounce_P3_4(void)
{
    unsigned char sample;

    P3_4_Prev = P3_4_Last;
    sample = ~P3 & 0x10;
    P3_4_Last = sample;

    if (sample == P3_4_Prev)
        In_ServiceModeSelected = (sample == 0x10);
}

/* External light switch. The schematic calls these "externe Wechsel-Schalter",
 * changeover switches, which is why the flag is XORed into P4.3 rather than
 * ORed: the wall switch and the panel key act as a two-way pair.
 *
 * Arms on a falling edge and toggles on the following pass if the input is
 * still low, which debounces the edge. */
void Input_Edge_P1_2(void)
{
    unsigned char before;

    before = P1_2_Last;
    P1_2_Prev = P1_2_Last;
    P1_2_Last = P1_2;

    if (In_P1_2_EdgeState) {
        if (P1_2_Last == 0 && before == 0)
            In_ExtLightSwitchToggle = !In_ExtLightSwitchToggle;
        In_P1_2_EdgeState = 0;
    }

    if (P1_2_Last == 0 && before == 1)
        In_P1_2_EdgeState = 1;
}

void Inputs_SampleAll(void)
{
    Input_Debounce_P1_1();
    Input_Debounce_P1_0();
    Input_Edge_P1_2();
    Panel_ReadKeys_PCF8574();
    Input_Debounce_P3_4();
    Temp_AcquireAndLinearise();
}

/* ------------------------------------------------------------------------
 * Production test
 *
 * ControlLoop toggles P3.1 on every pass and this routine samples P3.0. If
 * P3.0 follows P3.1 the two pins are strapped together on a test connector,
 * and after four matching high and four matching low samples RunMode becomes
 * 1, which routes ControlLoop to the relay sequence instead of the normal
 * chain. Eight highs with no matching lows resets everything.
 *
 * So the relay test is reachable only with a loopback fitted - it is a factory
 * jig, not anything that can happen in service.
 */

void Toggle_P3_1(void)
{
    /* RECONSTRUCTION: this must be ! and not ~. On a bit object ~ promotes to
     * int, so ~TXD is 0xFFFE or 0xFFFF - both non-zero - and the assignment
     * back to the bit writes 1 every time. The pin then never toggles, which
     * nothing in RAM shows; sim/signals.py caught it at the pin. The original
     * is a single CPL P3.1. */
    TXD = !TXD;
}

void TestMode_LoopbackDetect(void)
{
    In_P3_0_Loopback = RXD & 1;

    if (TXD && In_P3_0_Loopback)
        Loopback_HighCount++;
    if (!TXD && !In_P3_0_Loopback)
        Loopback_LowCount++;

    if (Loopback_HighCount == 8) {
        Loopback_HighCount = 0;
        Loopback_LowCount  = 0;
        RunMode            = 0;
        FactoryTest_Step   = FactoryTest_AllOff;
    }

    if (Loopback_LowCount == 4 && Loopback_HighCount == 4) {
        Loopback_HighCount = 0;
        Loopback_LowCount  = 0;
        RunMode            = 1;         /* enter the relay test */
    }
}

/* Walks ten steps, each gated on a pattern of the three isolated inputs so the
 * jig can advance the sequence, and each energising one relay. Step 8 turns
 * everything on at once; step 9 turns everything off and the dispatcher wraps
 * the index back to 1. */
void FactoryTest_RelaySequence(void)
{
    if (FactoryTest_Step < FactoryTest_Restart) {

        switch (FactoryTest_Step) {

        case FactoryTest_AllOff:      /* all relays off */
            Outputs_AllOff();
            Outputs_UpdateP4();
            if (P1_2 == 1 && P1_1 == 1 && P1_0 == 1)
                FactoryTest_Step++;
            break;

        case FactoryTest_Steam:       /* P4.6 steam enable */
            if (P1_2 == 1 && P1_1 == 1 && P1_0 == 0) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_6_Steam, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_Abluft:      /* P4.5 Abluft */
            if (P1_2 == 1 && P1_1 == 0 && P1_0 == 1) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_5_Abluft, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_P4_4:        /* P4.4 */
            if (P1_2 == 0 && P1_1 == 1 && P1_0 == 1) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_4, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_Light:       /* P4.3 light */
            if (P1_2 == 1 && P1_1 == 1 && P1_0 == 0) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_3_Light, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_Option:      /* P4.2 option relay */
            if (P1_2 == 1 && P1_1 == 0 && P1_0 == 1) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_2_Option, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_Pump:        /* P4.0 fragrance pump */
            if (P1_2 == 0 && P1_1 == 1 && P1_0 == 1) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_0_Pump, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_Heater:      /* P4.7 heater */
            if (P1_2 == 1 && P1_1 == 1 && P1_0 == 0) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_7_Heater, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_AllOn:       /* everything on together */
            /* CODE:1b33. These last two cases are close enough to the end of the
             * function to branch straight to the exit, so their tests read the
             * other way round from cases 0-7: there a Jxx goes to the NEXT check,
             * here it goes to the exit. Reading them as if they matched the
             * earlier ones inverts all six conditions. */
            if (P1_2 == 1 && P1_1 == 0 && P1_0 == 1) {
                Outputs_AllOff();
                Outputs_UpdateP4();
                RELAY_REQUEST(Req_P4_6_Steam, 1);
                RELAY_REQUEST(Req_P4_5_Abluft, 1);
                RELAY_REQUEST(Req_P4_4, 1);
                RELAY_REQUEST(Req_P4_3_Light, 1);
                RELAY_REQUEST(Req_P4_2_Option, 1);
                RELAY_REQUEST(Req_P4_0_Pump, 1);
                RELAY_REQUEST(Req_P4_7_Heater, 1);
                FactoryTest_Step++;
            }
            break;

        case FactoryTest_FinalOff:    /* off again, then wrap */
            if (P1_2 == 0 && P1_1 == 1 && P1_0 == 1) {   /* CODE:1b74 */
                Outputs_AllOff();
                Outputs_UpdateP4();
                FactoryTest_Step++;
            }
            break;
        }
    }

    /* CODE:1b97. Every path through the function falls into this, INCLUDING
     * the one that has just incremented the step - so step 10 wraps to 1 in
     * the same pass that reached it, not in the next one. Hoisting it to a
     * guard at the top of the function leaves the machine sitting on step 10
     * for one extra pass. */
    if (FactoryTest_Step == FactoryTest_Restart)
        FactoryTest_Step = FactoryTest_Steam;
}

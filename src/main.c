/* main.c - start-up, the 25 ms main loop, the timebase and the watchdog.
 *
 * Entered from the Keil ?C_START stub, which zeroes IDATA and runs the
 * initialisation table before jumping here.
 */

#include "dgplus.h"

/* Timer 0, mode 2 (8-bit auto-reload), reload 0x05 -> overflow every 251
 * machine cycles. The ISR divides by 100, giving 25100 cycles = 25.1 ms on the
 * 12 MHz crystal. (The crystal is inferred: the manual specifies a 5 second
 * alternation between temperature and clock, which is exactly 200 ticks.) */
void Timer0_Init(void)
{
    TL0 = 5;
    TH0 = 5;
    TMOD &= ~0x08;          /* GATE0 = 0 */
    TMOD &= ~0x04;          /* C/T0  = 0 */
    TMOD |=  0x02;          /* M1    = 1 */
    TMOD &= ~0x01;          /* M0    = 0 -> mode 2 */
    TR0 = 1;
    EAL = 1;
    ET0 = 1;
}

/* The only interrupt in the firmware. */
void Timer0_ISR(void) ISR(1)
{
    Tick_SubCount++;
    if (Tick_SubCount > 99) {
        Tick_25ms = 1;
        Tick_SubCount = 0;
    }
}

/* C515 on-chip 8-bit ADC: channel AN0, single conversion.
 * DAPR = 0x06 sets the lower reference to VAGND + 6/16 of the span, so the
 * 8-bit range is compressed onto the upper ~62% of the input - the window the
 * NTC divider actually uses over 20..60 C. Writing DAPR also starts a
 * conversion. */
void ADC_Init(void)
{
    ADCON = 0;
    MX0 = 0;
    MX1 = 0;
    MX2 = 0;
    ADM = 0;
    DAPR = 6;
}

/* Last call in main(), and the system timebase. Advances three cascaded
 * dividers, then BLOCKS until the Timer 0 ISR sets the tick again - which is
 * what fixes the whole main loop at 25 ms per pass.
 *
 *      /4  -> Tick_100ms_RepeatPhase   ~100 ms, key auto-repeat phase
 *      /10 -> Tick_1Hz_Blink           ~1 s, the blink clock, mirrored on P3.5
 *      /11 -> Tick_5s_Alternate        the temperature <-> clock swap
 *
 * NOTE the last divider is /11, not /10 like the one above it: the compare is
 * SETB CY before SUBB #10, which subtracts 11. The other two use CLR CY.
 *
 * The counter runs 1..11, the flag is set at 5 and cleared at 11, so the cycle
 * is 00001111110 - 5 s low, 6 s high, 11 s period - not the symmetric 5 / 5
 * the manual describes. Reproduced as found; whether the author intended the
 * asymmetry cannot be recovered, but this divider is the odd one out.
 *
 * (The 12 MHz crystal is inferred from the LOW phase being exactly 200 ticks
 * = 5 s, which is the "im Wechsel von 5 Sekunden" the manual states.) */
void Loop_WaitTickAndDivide(void)
{
    Tick_25ms = 0;

    Div_FastRepeat++;
    if (Div_FastRepeat == 2)
        Tick_100ms_RepeatPhase = 1;

    if (Div_FastRepeat >= 4) {
        Tick_100ms_RepeatPhase = 0;
        Div_FastRepeat = 0;

        Div_1Hz++;
        if (Div_1Hz == 5) {
            Tick_1Hz_Blink = 1;
            T1 = 1;                     /* P3.5, the 1 Hz square wave */
        }

        if (Div_1Hz >= 10) {
            Tick_1Hz_Blink = 0;
            T1 = 0;
            Div_1Hz = 0;

            Div_5s++;
            if (Div_5s == 5)
                Tick_5s_Alternate = 1;

            if (Div_5s > 10) {
                Tick_5s_Alternate = 0;
                Div_5s = 0;
            }
        }
    }

    while (!Tick_25ms)
        ;
}

/* Safety-RAM verification, run before every watchdog refresh.
 *
 *   1. all eight relay flag pairs must still be complementary
 *   2. the shadow byte must equal the complement of its inverse copy
 *   3. the shadow byte must equal what is actually read back from P4
 *
 * On any mismatch it spins writing P4 = 0xFF - every relay released - and
 * never refreshes the watchdog, so the C515 resets. On success it toggles P5.4,
 * which drives an external monoflop, and then performs the C515's two-step
 * watchdog refresh.
 *
 * The port writes at the top set the quasi-bidirectional input pins high so
 * they can be read. */
void Watchdog_ServiceAndCheck(void)
{
    unsigned char bad;

    P1 |= 0x0F;             /* P1.0-P1.3 */
    P3 |= 0x1C;             /* P3.2-P3.4 */
    P5 |= 0x8F;             /* P5.0-P5.3, P5.7 */

    bad = !(PAIR_OK(Req_P4_0_Pump_On,   Req_P4_0_Pump_Off)   &&
            PAIR_OK(Req_P4_1_Unused_On, Req_P4_1_Unused_Off) &&
            PAIR_OK(Req_P4_2_Option_On, Req_P4_2_Option_Off) &&
            PAIR_OK(Req_P4_3_Light_On,  Req_P4_3_Light_Off)  &&
            PAIR_OK(Req_P4_4_On,        Req_P4_4_Off)        &&
            PAIR_OK(Req_P4_5_Abluft_On, Req_P4_5_Abluft_Off) &&
            PAIR_OK(Req_P4_6_Steam_On,  Req_P4_6_Steam_Off)  &&
            PAIR_OK(Req_P4_7_Heater_On, Req_P4_7_Heater_Off));

    if (!bad && Relay_Shadow != (unsigned char)~Relay_ShadowInv)
        bad = 1;

    if (!bad && Relay_Shadow != P4)
        bad = 1;

    while (bad)
        P4 = 0xFF;          /* never returns: the watchdog will reset us */

    P5_4 = ~P5_4;           /* external monoflop / safety relay enable */

    EAL = 0;
    WDT  = 1;
    SWDT = 1;
    EAL = 1;
}

void ControlLoop(void)
{
    Toggle_P3_1();
    TestMode_LoopbackDetect();

    if (RunMode == 1) {
        FactoryTest_RelaySequence();
        return;
    }

    Ui_Dispatch();
    Out_P4_6_SteamEnable();
    Out_P4_5_Abluft();
    Out_P4_0_FragrancePump();
    Out_P4_3_Light();
    Out_P4_2_OptionRelay();
    Heater_Regulate();
    Out_DirectFromFlags();
}

void Panel_And_Outputs_Update(void)
{
    Panel_Update();
    Outputs_UpdateP4();
}

void main(void)
{
    /* The original applies this before main, from ?C_START. Here it has to be
     * explicit: every variable is declared __at an absolute address, and SDCC
     * does not initialise absolute variables. */
    C51_ApplyInitTable();

    Outputs_AllOff();
    Timer0_Init();
    ADC_Init();
    Eep_LoadServiceParams();
    NVRAM_ValidateAll();

    for (;;) {
        if (RunMode == 0)
            Inputs_SampleAll();

        ControlLoop();
        Panel_And_Outputs_Update();
        Watchdog_ServiceAndCheck();
        Loop_WaitTickAndDivide();
    }
}

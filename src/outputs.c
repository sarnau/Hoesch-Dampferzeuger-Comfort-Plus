/* outputs.c - turning what the UI wants into relay pins.
 *
 * Every output is held as a COMPLEMENTARY FLAG PAIR in bit-addressable IRAM.
 * The pin is driven only when on == 1 and off == 0; any other combination -
 * that is, any single corrupted RAM bit - releases the relay. The pair is
 * mirrored into a shadow byte and its complement, which the watchdog service
 * routine verifies against the port before it will refresh the watchdog.
 *
 * This is redundant storage with comparison, per IEC 60730-1 Annex H Class B.
 * See the block comment on RELAY_ON / PAIR_OK in dgplus.h for why each output
 * needs two bits and why the two predicates are not interchangeable.
 *
 * P4 is active low because the chain is
 *      P4.x -> 74HCT540 inverting buffer -> ULN2003A Darlington -> coil
 * A ULN2003 channel conducts on a HIGH input and the 540 inverts, so P4.x = 0
 * energises the relay.
 *
 *      P4.0 fragrance pump   P4.4 (Zuluft)
 *      P4.1 unused, spare    P4.5 Abluft
 *      P4.2 option relay     P4.6 steam enable
 *      P4.3 light            P4.7 heater
 */

#include "dgplus.h"

/* RECONSTRUCTION: the eight blocks in the image are identical in shape, which
 * is what a macro looks like after expansion. Written out longhand it would be
 * eight hand-copied paragraphs - possible, but the uniformity is total.
 * RELAY_ON and PAIR_OK live in dgplus.h, shared with the watchdog check. */

#define SHADOW(on, off, mask)                   \
    do {                                        \
        if (RELAY_ON(on, off)) {                \
            Relay_Shadow    &= ~(mask);         \
            Relay_ShadowInv |=  (mask);         \
        } else {                                \
            Relay_Shadow    |=  (mask);         \
            Relay_ShadowInv &= ~(mask);         \
        }                                       \
    } while (0)

/* The sensor-fault sentinel: Temp_AcquireAndLinearise parks 0xFFxx in
 * Temperature when the NTC reads open or shorted. */
#define TEMP_FAULT()            (((Temperature >> 8) & 0xFF) == 0xFF)

/* The only place the relay port is written. */
void Outputs_UpdateP4(void)
{
    P4_0 = !RELAY_ON(Req_P4_0_Pump_On,   Req_P4_0_Pump_Off);
    P4_1 = !RELAY_ON(Req_P4_1_Unused_On, Req_P4_1_Unused_Off);
    P4_2 = !RELAY_ON(Req_P4_2_Option_On, Req_P4_2_Option_Off);
    P4_3 = !RELAY_ON(Req_P4_3_Light_On,  Req_P4_3_Light_Off);
    P4_4 = !RELAY_ON(Req_P4_4_On,        Req_P4_4_Off);
    P4_5 = !RELAY_ON(Req_P4_5_Abluft_On, Req_P4_5_Abluft_Off);
    P4_6 = !RELAY_ON(Req_P4_6_Steam_On,  Req_P4_6_Steam_Off);
    P4_7 = !RELAY_ON(Req_P4_7_Heater_On, Req_P4_7_Heater_Off);

    /* shadow image: a 1 bit means that relay is OFF */
    SHADOW(Req_P4_0_Pump_On,   Req_P4_0_Pump_Off,   0x01);
    SHADOW(Req_P4_1_Unused_On, Req_P4_1_Unused_Off, 0x02);
    SHADOW(Req_P4_2_Option_On, Req_P4_2_Option_Off, 0x04);
    SHADOW(Req_P4_3_Light_On,  Req_P4_3_Light_Off,  0x08);
    SHADOW(Req_P4_4_On,        Req_P4_4_Off,        0x10);
    SHADOW(Req_P4_5_Abluft_On, Req_P4_5_Abluft_Off, 0x20);
    SHADOW(Req_P4_6_Steam_On,  Req_P4_6_Steam_Off,  0x40);
    SHADOW(Req_P4_7_Heater_On, Req_P4_7_Heater_Off, 0x80);
}

/* Called from main() at start-up. Clears every on-flag and sets every
 * off-flag, leaving the pair invariant intact, and resets the display state
 * with it. */
void Outputs_AllOff(void)
{
    DispValue            = 0;
    ScreenNum            = ScreenNum_Dashes;
    LedMatrixIdx_Row1or2 = 0;
    LedMatrixIdx_Row3    = 0;

    Led_Automatik  = 0;
    Led_Hand       = 0;
    Led_Temperatur = 0;
    Led_Uhrzeit    = 0;
    Led_Licht      = 0;
    Led_Duft       = 0;
    Led_Abluft     = 0;
    Led_Raute      = 0;

    RELAY_REQUEST(Req_P4_0_Pump, 0);
    RELAY_REQUEST(Req_P4_1_Unused, 0);
    RELAY_REQUEST(Req_P4_2_Option, 0);
    RELAY_REQUEST(Req_P4_3_Light, 0);
    RELAY_REQUEST(Req_P4_4, 0);
    RELAY_REQUEST(Req_P4_5_Abluft, 0);
    RELAY_REQUEST(Req_P4_6_Steam, 0);
    RELAY_REQUEST(Req_P4_7_Heater, 0);

    Relay_Shadow    = 0xFF;     /* all off */
    Relay_ShadowInv = 0x00;
}

/* Steam enable - and, oddly, Abluft as well. Both are inhibited by a sensor
 * fault. Out_P4_5_Abluft below repeats the Abluft half without that check;
 * whichever runs last in the chain wins. */
void Out_P4_6_SteamEnable(void)
{
    if (!SteamDemand || TEMP_FAULT()) {
        RELAY_REQUEST(Req_P4_6_Steam, 0);
    } else {
        RELAY_REQUEST(Req_P4_6_Steam, 1);
    }

    if (Want_Abluft && !TEMP_FAULT()) {
        RELAY_REQUEST(Req_P4_5_Abluft, 1);
    } else {
        RELAY_REQUEST(Req_P4_5_Abluft, 0);
    }
}

void Out_P4_5_Abluft(void)
{
    if (Want_Abluft) {
        RELAY_REQUEST(Req_P4_5_Abluft, 1);
    } else {
        RELAY_REQUEST(Req_P4_5_Abluft, 0);
    }
}

/* The external switch is a CHANGEOVER, so it XORs with the panel flag rather
 * than overriding it: wall switch and panel key behave as a two-way pair. */
void Out_P4_3_Light(void)
{
    unsigned char want;

    want = Want_Light_Panel;
    if (In_ExtLightSwitchToggle)
        want = !want;

    if (want) {
        RELAY_REQUEST(Req_P4_3_Light, 1);
    } else {
        RELAY_REQUEST(Req_P4_3_Light, 0);
    }
}

/* The pump only runs while steam is actually being demanded - except on the
 * Duft screen, where it is driven directly so the installer can prime it. */
void Out_P4_0_FragrancePump(void)
{
    if (!Want_FragrancePump || !SteamDemand) {
        RELAY_REQUEST(Req_P4_0_Pump, 0);
    } else {
        RELAY_REQUEST(Req_P4_0_Pump, 1);
    }

    if (Temperature == TEMP_INVALID) {
        RELAY_REQUEST(Req_P4_0_Pump, 0);
    }

    if (DuftScreenActive) {
        RELAY_REQUEST(Req_P4_0_Pump, 1);
    }
}

void Out_P4_2_OptionRelay(void)
{
    if (Want_OptionRelay) {
        RELAY_REQUEST(Req_P4_2_Option, 1);
    } else {
        RELAY_REQUEST(Req_P4_2_Option, 0);
    }
}

/* Service mode, past menu index 0x5A: every relay follows its want-flag with
 * no interlocks at all, so the installer can exercise each output. This is the
 * one path that bypasses the conditions above - it is still gated through the
 * same flag pairs and the same watchdog check.
 *
 * NOTE these six deliberately do NOT use RELAY_REQUEST. The image writes them
 * the other way round: it computes the OFF bit from the want-flag and then
 * derives ON by reading the OFF bit back, rather than evaluating the want-flag
 * twice. That guarantees the pair is complementary even if the source were to
 * change between the two reads. It is a different idiom from every other
 * request site in the ROM and it is kept as found - swapping in the macro
 * compiles to different code, which is how the difference was noticed. */
void Out_DirectFromFlags(void)
{
    if (In_ServiceModeSelected && ServiceMenuIndex > 0x5A) {
        Req_P4_7_Heater_Off = !Want_Heater_ServiceMode;
        Req_P4_7_Heater_On  = !Req_P4_7_Heater_Off;
        Req_P4_6_Steam_Off = !SteamDemand;
        Req_P4_6_Steam_On  = !Req_P4_6_Steam_Off;
        Req_P4_5_Abluft_Off = !Want_Abluft;
        Req_P4_5_Abluft_On  = !Req_P4_5_Abluft_Off;
        Req_P4_4_Off = !Want_P4_4_ServiceMode;
        Req_P4_4_On  = !Req_P4_4_Off;
        Req_P4_3_Light_Off = !Want_Light_Panel;
        Req_P4_3_Light_On  = !Req_P4_3_Light_Off;
        Req_P4_2_Option_Off = !Want_OptionRelay;
        Req_P4_2_Option_On  = !Req_P4_2_Option_Off;

        if (Want_FragrancePump) {
            RELAY_REQUEST(Req_P4_0_Pump, 1);
        } else {
            RELAY_REQUEST(Req_P4_0_Pump, 0);
        }
    }
}

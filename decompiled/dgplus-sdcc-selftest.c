/* dgplus-sdcc-selftest.c - compile check for dgplus-sdcc.h
 *
 *   sdcc -c -mmcs51 --model-small --std-c99 dgplus-sdcc-selftest.c
 *
 * Verified with SDCC 4.6.0: compiles clean, every symbol lands on its
 * documented address, and the __bit declarations produce real setb/clr
 * instructions rather than byte read-modify-write.
 *
 * It also demonstrates the byte-order trap: 'Setpoint = 300' assembles to
 *     mov _Setpoint,#0x2c ; mov (_Setpoint + 1),#0x01
 * i.e. low byte first.  SDCC is little-endian, the original Keil C51 build
 * was big-endian, which is why every field that persists in the M48T02 is
 * declared as a byte pair with DG_BE16 accessors.
 */

#include "dgplus-sdcc.h"

/* touch a representative symbol of every kind so nothing is optimised away
   before the compiler has had to place it */
void probe(void)
{
    P4 = 0xFF;                       /* SFR from sab80515.h            */
    DAPR = 0x06;                     /* the register that proves C515  */
    SYSCON = 0;                      /* our addition                   */
    EAL = 0;                         /* SFR bit                        */
    SteamDemand = 1;                 /* bit-addressable IRAM flag      */
    Req_P4_7_Heater_On = 0;
    Setpoint = 300;                  /* IRAM int                       */
    UiState = UiState_SetpointEdit;  /* enumerated UI state            */
    ScreenNum = ScreenNum_ClockBlink;/* enumerated screen selector     */
    Ptr_RtcCtl = &Rtc_Control;       /* IRAM pointer into xdata        */
    Temp_Linearised = 0;             /* XDATA int                      */
    Disp_Digit[3] = 0x63;            /* XDATA array                    */
    Rtc_Seconds = 0;                 /* volatile RTC byte              */
    Nvram_Prog1.fragrance = 1;       /* struct in xdata                */
}

unsigned int read_setpoint(void)      { return DG_SETPOINT(); }
unsigned int prog1_on(void)           { return DG_PROG_ON(Nvram_Prog1); }

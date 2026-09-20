/* temperature.c - read the NTC on ADC channel AN0 and turn it into 0.1 C.
 *
 * Oversampled: 40 samples are summed, then the sum is divided by 10 - which
 * is four times the mean, i.e. the extra resolution is kept rather than
 * averaged away. The result is linearised against a four-segment
 * approximation of the NTC curve, quantised to 0.5 C, and inverted, because a
 * higher ADC reading means a lower temperature.
 */

#include "dgplus.h"

#define TEMP_MIN        1       /*  0.1 C */
#define TEMP_MAX        700     /* 70.0 C */
#define ERR_SENSOR      5       /* shown as F:05 */

void Temp_AcquireAndLinearise(void)
{
    Adc_SampleCount++;

    if (Adc_SampleCount < 41) {
        Adc_Accum += ADDAT;
        /* nothing else until the 41st pass, about once a second */
    } else {
        /* written every cycle and never read anywhere in the ROM */
        WriteOnly_TempPrevAsLong = Temp_Linearised;

        Adc_SampleCount = 0;
        Temp_Linearised = Adc_Accum / 10;
        Adc_Accum = 0;

        /* Four straight segments, all in 0.1 C. These are separate ifs, not
         * else-ifs, exactly as the image has them: each re-reads the variable
         * the previous one may have rewritten. It is safe only because a
         * converted value always falls below the next segment's lower bound. */
        if (Temp_Linearised <= 590)
            Temp_Linearised = Temp_Linearised *  7 / 10 -  82;
        if (Temp_Linearised >  590 && Temp_Linearised <= 700)
            Temp_Linearised = Temp_Linearised *  4 /  5 - 139;
        if (Temp_Linearised >  700 && Temp_Linearised <= 825)
            Temp_Linearised = Temp_Linearised * 21 / 20 - 315;
        if (Temp_Linearised >  825)
            Temp_Linearised = Temp_Linearised * 14 / 10 - 603;

        Temp_Linearised = 5 * (Temp_Linearised / 5);    /* quantise to 0.5 C */
        Temp_Linearised = 700 - Temp_Linearised;        /* and invert */
    }

    /* the trim is applied every pass, not just on the pass that recomputes */
    Temperature = Temp_Linearised + (signed char)TempCalTrim;

    if (Temperature < TEMP_MIN || Temperature > TEMP_MAX) {
        Temperature = TEMP_INVALID;     /* the sentinel the output stage tests */
        ErrorCode = ERR_SENSOR;
    } else if (ErrorCode == ERR_SENSOR) {
        ErrorCode = 0;
    }

    DAPR = 6;                           /* starts the next conversion */
}

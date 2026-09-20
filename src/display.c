/* display.c - render a value into the four SAA1064 digit bytes.
 *
 * Every renderer takes its input from DispValue and writes Disp_Digit[0..3],
 * which panel_i2c.c later ships to the display driver. Segment patterns come
 * from SevenSegFont at CODE:1745, 16 entries, unsigned char 0 = segment a .. bit 6 = g.
 * Bit 7 of a digit byte lights that digit's decimal point; on digits 0 and 1
 * the two decimal points are wired as the colon.
 *
 * The repeated "divide, emit, subtract" shape is what the C51 code generator
 * makes of plain integer division on a part with no divide instruction - the
 * calls to the runtime's 16-bit divide and multiply are the compiler's, not
 * the author's.
 */

#include "dgplus.h"

extern code const unsigned char SevenSegFont[16];   /* CODE:1745 */

#define DP          0x80        /* decimal point / colon segment */
#define SEG_DEGREE  0x63        /* a+b+f+g - the degree sign */
#define SEG_MINUS   0xC0
#define SEG_F       0x40

void Disp_ShowDashes(void)
{
    Disp_Digit[0] = SEG_MINUS;
    Disp_Digit[1] = SEG_MINUS;
    Disp_Digit[2] = SEG_F;      /* 0x40 in both - the bare g segment */
    Disp_Digit[3] = SEG_F;
}

/* DispValue is minutes since midnight. Colon on. */
void Disp_RenderClock_HHMM(void)
{
    unsigned char d;

    d = DispValue / 600;  Disp_Digit[0] = SevenSegFont[d] | DP;  DispValue -= d * 600;
    d = DispValue / 60;   Disp_Digit[1] = SevenSegFont[d] | DP;  DispValue -= d * 60;
    d = DispValue / 10;   Disp_Digit[2] = SevenSegFont[d];       DispValue -= d * 10;
    Disp_Digit[3] = SevenSegFont[DispValue];
}

/* DispValue is tenths of a degree: 300 shows as "30.0" and the degree sign. */
void Disp_RenderTemperature(void)
{
    unsigned char d;

    d = DispValue / 100;  Disp_Digit[0] = SevenSegFont[d];       DispValue -= d * 100;
    d = DispValue / 10;   Disp_Digit[1] = SevenSegFont[d] | DP;  DispValue -= d * 10;
    Disp_Digit[2] = SevenSegFont[DispValue];
    Disp_Digit[3] = SEG_DEGREE;
}

/* Four nibbles straight through the font, so DispValue reads as hex. The fault
 * screen calls this and then overwrites digits 0 and 1 with '-' and 'F',
 * leaving the low byte visible - that is how F:03, F:05 and F:06 are shown. */
void Disp_RenderNibbles(void)
{
    unsigned char d;

    Disp_Digit[0] = SevenSegFont[(DispValue >> 12) & 0x0F];
    Disp_Digit[1] = SevenSegFont[(DispValue >>  8) & 0x0F];

    d = (DispValue >> 4) & 0x0F;
    Disp_Digit[2] = SevenSegFont[d];

    /* Like the decimal renderers, this one CONSUMES DispValue: it subtracts
     * each digit as it goes, so on return only the low nibble is left. The
     * caller must not expect its value to survive. Simulation caught this -
     * the service menu's version display left DispValue at 0x0300 here and 0
     * in the original. */
    DispValue = DispValue & 0x000F;

    Disp_Digit[3] = SevenSegFont[DispValue];
}

void Disp_Render4Digit(void)
{
    unsigned char d;

    d = DispValue / 1000; Disp_Digit[0] = SevenSegFont[d]; DispValue -= d * 1000;
    d = DispValue / 100;  Disp_Digit[1] = SevenSegFont[d]; DispValue -= d * 100;
    d = DispValue / 10;   Disp_Digit[2] = SevenSegFont[d]; DispValue -= d * 10;
    Disp_Digit[3] = SevenSegFont[DispValue];
}

/* Two significant digits at most: the thousands and hundreds digits are blanked
 * unconditionally, and the tens digit is blanked when zero.
 *
 * Note it still divides out the thousands and hundreds it will not show, so a
 * value of 100 or more displays only its low two digits. Reproduced as found. */
void Disp_Render4Digit_BlankLeading(void)
{
    unsigned char d;

    d = DispValue / 1000; Disp_Digit[0] = 0; DispValue -= d * 1000;
    d = DispValue / 100;  Disp_Digit[1] = 0; DispValue -= d * 100;

    d = DispValue / 10;
    if (d == 0)
        Disp_Digit[2] = 0;
    else
        Disp_Digit[2] = SevenSegFont[d];
    DispValue -= d * 10;

    Disp_Digit[3] = SevenSegFont[DispValue];
}

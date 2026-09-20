/* tables.c - the two constant tables in CODE.
 *
 * Read straight out of the ROM. The font is 16 entries so it can render a
 * nibble directly, which is what the fault display relies on; the decoder is
 * indexed 0..9, where 0 lights nothing and 9 lights everything.
 */

#include "dgplus.h"

/* CODE:1745 - seven-segment patterns, unsigned char 0 = segment a .. bit 6 = g */
code const unsigned char SevenSegFont[16] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,     /* 0 1 2 3 4 5 6 7 */
    0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71      /* 8 9 A b C d E F */
};

/* CODE:1755 - 1-of-N decoder for the programme matrix */
code const unsigned char LedBitTable[10] = {
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0xFF
};

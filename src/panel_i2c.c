/* panel_i2c.c - bit-banged I2C master for the control panel, on port 1.
 *
 * Two independent buses are driven with identical traffic: SCL on P1.6 and
 * P1.4, SDA on P1.7 and P1.5. Both go through 74HCT540 inverting buffers and
 * SFH6106 optocouplers, so the software writes the COMPLEMENT of the level it
 * wants on the wire. Only bus A has a return optocoupler; SDA is read back on
 * P1.3. Bus B is therefore write-only - it feeds the Anzeige display
 * repeaters, which cannot report keys.
 *
 * Because the link is optocoupled it is not bidirectional I2C on the wire:
 * SDA-out and SDA-in are separate conductors.
 */

#include "dgplus.h"

/* RECONSTRUCTION: these take a bit parameter. Keil C51 passes a single bit
 * argument in a fixed bit of the function's parameter segment, which is what
 * the "Panel_I2C_BitValue = x; I2C_SetSCL();" pattern in the disassembly is.
 * BL51 overlays that segment, which is why SCL and SDA share bit 0x33. */

void I2C_SetSCL(unsigned char level)
{
    P1_6 = !level;   /* the drivers invert */
    P1_4 = !level;
}

void I2C_SetSDA(unsigned char level)
{
    P1_7 = !level;   /* the drivers invert */
    P1_5 = !level;
}

void I2C_BitDelay(void)
{
    unsigned char i;

    for (i = 0; i < 3; i++)
        ;
}

/* Clock in 8 bits MSB first, sampling SDA on P1.3 into I2C_RxByte.
 * I2C_SendNackOrBit selects what is driven back to the slave: 0 = ACK. */
void I2C_ReadByte(void)
{
    unsigned char i;

    I2C_ShiftScratch = 0;   /* shifted in step with I2C_RxByte but never read -
                             * dead in the original, kept as found */
    I2C_RxByte = 0;

    for (i = 0; i < 8; i++) {
        I2C_SetSCL(0);
        I2C_SetSCL(1);
        I2C_ShiftScratch <<= 1;
        I2C_RxByte <<= 1;
        if (P1_3)
            I2C_RxByte++;
    }

    I2C_SetSCL(0);
    I2C_SetSDA(I2C_SendNackOrBit);
    I2C_SetSCL(1);
    I2C_SetSCL(0);
    I2C_SetSDA(1);
}

void I2C_WriteBit(unsigned char value)
{
    I2C_SetSCL(0);
    I2C_SetSDA(value);
    I2C_SetSCL(1);
}

/* Shift out MSB first, then release SDA and latch the slave's acknowledge
 * from P1.3 into Panel_I2C_AckBit (0 = ACK). */
void I2C_WriteByte_GetAck(unsigned char value)
{
    unsigned char i;

    for (i = 0; i < 8; i++) {
        I2C_WriteBit((value & 0x80) != 0);
        value <<= 1;
        I2C_BitDelay();
    }

    I2C_SetSCL(0);
    I2C_BitDelay();
    I2C_SetSDA(1);
    I2C_BitDelay();
    I2C_SetSCL(1);
    I2C_BitDelay();
    Panel_I2C_AckBit = P1_3 & 1;
    I2C_BitDelay();
    I2C_SetSCL(0);
    I2C_BitDelay();
}

/* SDA high, SCL high, SDA low = START; then the address byte. */
void I2C_Start_SendAddr(unsigned char slaveAddr, unsigned char readFlag)
{
    I2C_SetSDA(1);
    I2C_SetSCL(1);
    I2C_SetSDA(0);
    I2C_WriteByte_GetAck((unsigned char)(slaveAddr * 2 + readFlag));
}

/* SCL low, SDA low, SCL high, SDA high = STOP. */
void I2C_Stop(void)
{
    I2C_SetSCL(0);
    I2C_SetSDA(0);
    I2C_SetSCL(1);
    I2C_SetSDA(1);
}

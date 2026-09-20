/* eeprom_i2c.c - bit-banged I2C master for the 24Cxx serial EEPROM, on port 5.
 *
 * Entirely separate from the panel bus of panel_i2c.c:
 *      P5.6 = SCL, P5.5 = SDA (read back on the same pin)
 * These are driven DIRECTLY, not through inverting buffers, so the pin follows
 * the bit rather than its complement. The only slave is the EEPROM at 0x50.
 *
 * Separate again from the M48T02 TimeKeeper, which is on the external memory
 * bus and reached with MOVX.
 */

#include "dgplus.h"

#define EEP_ADDR    0x50
#define EEP_SCL     0x40        /* P5.6 */
#define EEP_SDA     0x20        /* P5.5 */

void Eep_SetSCL(unsigned char level)
{
    if (level)
        P5 |= EEP_SCL;
    else
        P5 &= ~EEP_SCL;
}

void Eep_SetSDA(unsigned char level)
{
    if (level)
        P5 |= EEP_SDA;
    else
        P5 &= ~EEP_SDA;
}

/* RECONSTRUCTION: returns bit, which C51 passes back in CY. The decompiler
 * renders this as an empty function because it cannot model a carry return. */
unsigned char Eep_ReadSDA(void)
{
    return (P5 & EEP_SDA) != 0;
}

void Eep_WriteBit(unsigned char value)
{
    Eep_SetSCL(0);
    Eep_SetSDA(value);
    Eep_SetSCL(1);
}

/* sendNack selects what is driven back after the byte: 0 acknowledges and asks
 * for another, 1 refuses and ends a sequential read. */
unsigned char Eep_ReadByte(unsigned char sendNack)
{
    unsigned char i, value = 0;

    for (i = 0; i < 8; i++) {
        Eep_SetSCL(0);
        Eep_SetSCL(1);
        value <<= 1;
        if (Eep_ReadSDA())
            value++;
    }

    Eep_SetSCL(0);
    Eep_SetSDA(sendNack);
    Eep_SetSCL(1);
    Eep_SetSCL(0);
    Eep_SetSDA(1);

    return value;
}

/* RECONSTRUCTION: the acknowledge is returned in CY. No caller anywhere in the
 * ROM tests it - every EEPROM access here is fire-and-forget. The decompiler's
 * rendering of this tail is unreliable (it folds the loop's exit condition into
 * the acknowledge), so the sequence below is read from the disassembly. */
unsigned char Eep_WriteByte_GetAck(unsigned char value)
{
    unsigned char i;
    unsigned char ack;

    for (i = 0; i < 8; i++) {
        Eep_WriteBit((value & 0x80) != 0);
        value <<= 1;
    }

    Eep_SetSCL(0);
    Eep_SetSDA(1);
    Eep_SetSCL(1);
    ack = Eep_ReadSDA();
    Eep_SetSCL(0);

    return ack;
}

void Eep_Start_SendAddr(unsigned char slaveAddr, unsigned char readFlag)
{
    Eep_SetSDA(1);
    Eep_SetSCL(1);
    Eep_SetSDA(0);
    Eep_WriteByte_GetAck((unsigned char)(slaveAddr * 2 + readFlag));
}

void Eep_Stop(void)
{
    Eep_SetSCL(0);
    Eep_SetSDA(0);
    Eep_SetSCL(1);
    Eep_SetSDA(1);
}

/* One byte write: START, 0x50+W, word address, value, STOP.
 * The disassembly spills both arguments into IRAM 0x7B/0x7C first; that is the
 * compiler preserving register arguments across the nested calls, not
 * something the author wrote. */
void Eep_WriteByteAt(unsigned char wordAddr, unsigned char value)
{
    Eep_Start_SendAddr(EEP_ADDR, 0);
    Eep_WriteByte_GetAck(wordAddr);
    Eep_WriteByte_GetAck(value);
    Eep_Stop();
}

/* Called once from main(). Sets the word address to 1 and reads four bytes
 * sequentially - note the NACK on the last one.
 *
 * The four are the values the service menu edits. Declaration order here is
 * NOT the EEPROM order: the init table shows a fifth variable, XDATA[0x0B],
 * declared fourth in this module and skipped by this loader. It is a parameter
 * that was dropped while the EEPROM layout was compacted around it. */
void Eep_LoadServiceParams(void)
{
    Eep_Start_SendAddr(EEP_ADDR, 0);
    Eep_WriteByte_GetAck(1);            /* word address = 1 */
    Eep_Start_SendAddr(EEP_ADDR, 1);

    Opt_PumpDoseTime    = Eep_ReadByte(0);  /* EEPROM[1] dose time, 0..30    */
    Opt_HashTogglesP4_2 = Eep_ReadByte(0);  /* EEPROM[2] '#' toggles P4.2    */
    Opt_P4_4_Hysteresis = Eep_ReadByte(0);  /* EEPROM[3] P4.4 hysteresis     */
    TempCalTrim         = Eep_ReadByte(1);  /* EEPROM[4] trim, signed 0.1 C  */

    Eep_Stop();
}

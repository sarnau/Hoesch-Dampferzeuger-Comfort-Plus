// Mark CODE:024E..03B0 as the Keil C51 initialisation table, not code.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.ArrayDataType;
import ghidra.program.model.data.ByteDataType;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class DgInitTable extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        SymbolTable st = currentProgram.getSymbolTable();

        // the one remaining unnamed dead flag
        AddressSpace b = currentProgram.getAddressFactory().getAddressSpace("BITS");
        Symbol[] s16 = st.getSymbols(b.getAddress(0x16));
        if (s16 != null && s16.length > 0) s16[0].setName("Dead_Bit16", SourceType.USER_DEFINED);
        else st.createLabel(b.getAddress(0x16), "Dead_Bit16", SourceType.USER_DEFINED);

        Address from = c.getAddress(0x024e), to = c.getAddress(0x03b0);
        clearListing(from, to);
        createData(from, new ArrayDataType(ByteDataType.dataType, 0x03b1 - 0x024e, 1));
        st.createLabel(from, "C51_InitTable", SourceType.USER_DEFINED);
        setPlateComment(from,
          "C51_InitTable - the Keil ?C_INITSEG data, CODE:024E..03B0, NOT code.\n" +
          "_RESET points DPTR here at 0x25F9 and the interpreter at 0x25FC walks it,\n" +
          "then jumps to main().  Terminated by the 0x00 at 0x03B0.\n" +
          "\n" +
          "Record = control byte, an extra count byte when bit 5 is set, then payload:\n" +
          "   ctl & 0xC0 = 0x00  IDATA fill : 1-byte dest, then count bytes (MOV @R0,A)\n" +
          "   ctl & 0xC0 = 0x80  PDATA fill : same, but MOVX @R0,A\n" +
          "   ctl & 0xC0 = 0x40  XDATA block: 2-byte big-endian dest, then count bytes\n" +
          "   ctl & 0xC0 = 0xC0  bit fill   : count bit addresses\n" +
          "Types 0x00 and 0x80 share the handler at 0x25C1 and are told apart by the\n" +
          "carry left from the ADD A,A at 0x2615.\n" +
          "\n" +
          "Bit records CLEAR their bit.  The carry tested at 0x25E5 is not the record\n" +
          "type - it is clobbered by the CLR CY / RLC A at 0x25DC and is therefore bit 7\n" +
          "of the bit ADDRESS.  Every address here is < 0x80, so every bit is cleared.\n" +
          "The mask table it indexes with MOVC A,@A+PC is at 0x25F1..0x25F8.\n" +
          "\n" +
          "IDATA 0x01..0x7F is already zeroed by _RESET before this runs, so the many\n" +
          "zero records are simply Keil emitting one record per initialised variable.\n" +
          "The non-zero power-on values are:\n" +
          "   IRAM[0x58]        = 1        UiState, normal display\n" +
          "   XDATA[0x0007]     = 1        Nvram_ValidFlag\n" +
          "   XDATA[0x0010]     = 1        Prog_EditIndex\n" +
          "   XDATA[0x0011]     = 1        Prog_EditStep = on-time\n" +
          "   XDATA[0x0016:17]  = 50       Fragrance_Amount, the factory dose\n" +
          "   IRAM[0x14:15]     = 0x5DC0   AbluftRunOnB, already expired (10 min)\n" +
          "   XDATA[0x0030:31]  = 0x01E0   Temp_Linearised = 48.0 C, so the heater\n" +
          "                                cannot demand anything before the first\n" +
          "                                40-sample average completes about 1 s later\n" +
          "\n" +
          "Every variable with static storage appears here exactly once, so this table\n" +
          "is also the firmware's complete global inventory.");
        println("done");
    }
}

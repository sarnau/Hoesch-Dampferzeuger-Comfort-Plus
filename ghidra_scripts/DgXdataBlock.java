// Create the XDATA memory block and give the NVRAM structures real types.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;

public class DgXdataBlock extends GhidraScript {
    @Override public void run() throws Exception {
        Memory mem = currentProgram.getMemory();
        AddressSpace ext = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        Address zero = ext.getAddress(0);

        if (mem.getBlock(zero) == null) {
            MemoryBlock b = mem.createUninitializedBlock("XDATA", zero, 0x800, false);
            b.setRead(true); b.setWrite(true); b.setExecute(false); b.setVolatile(true);
            b.setComment("External data memory: one M48T02-class TimeKeeper NVRAM, 2 KiB, "
                + "battery backed. 0x0000-0x0037 working variables, 0x0038-0x078F unused, "
                + "0x0790-0x07F7 persisted settings, 0x07F8-0x07FF the real-time clock. "
                + "Sized to 2 KiB because that is what the part provides and what the "
                + "firmware addresses; nothing above 0x07FF is ever accessed.");
            println("created block XDATA, EXTMEM:0000-07FF, 2048 bytes");
        } else println("block already present");

        // programme record type
        StructureDataType prog = new StructureDataType("SteamProgramme", 0);
        prog.add(WordDataType.dataType, 2, "on_time",   "switch-on time, minutes since midnight");
        prog.add(WordDataType.dataType, 2, "off_time",  "switch-off time, minutes since midnight");
        prog.add(ByteDataType.dataType, 1, "fragrance", "1 = with fragrance, 0 = without");
        prog.setDescription("One of the four automatic steam programmes at NVRAM 0x07A0 + 5n.");
        DataType progT = currentProgram.getDataTypeManager()
                 .addDataType(prog, DataTypeConflictHandler.REPLACE_HANDLER);

        for (int n = 0; n < 4; n++) def(ext.getAddress(0x07a0 + 5*n), progT, "Nvram_Prog" + (n+1));
        def(ext.getAddress(0x07c0), WordDataType.dataType, "Nvram_FragranceAmount");
        def(ext.getAddress(0x07f0), WordDataType.dataType, "Nvram_Setpoint");
        for (int a = 0x07f8; a <= 0x07ff; a++) def(ext.getAddress(a), ByteDataType.dataType, null);

        setPlateComment(ext.getAddress(0x0790),
            "Persisted settings, 0x0790-0x07F7.\n" +
            "  0x0790 Nvram_AutoModeFlag      1 = automatic mode active\n" +
            "  0x0791 Nvram_AutoModeFlagInv   the complement, checked by NVRAM_ValidateAll\n" +
            "  0x07A0 Nvram_Prog1 .. 0x07AF Nvram_Prog4   SteamProgramme, 5 bytes each\n" +
            "  0x07C0 Nvram_FragranceAmount   stored as 100 - the displayed dose\n" +
            "  0x07F0 Nvram_Setpoint          0.1 C, default 480 = 48.0 C");
        setPlateComment(ext.getAddress(0x07f8),
            "M48T02 TimeKeeper clock registers, all BCD.\n" +
            "  0x07F8 control  bit7 WRITE, bit6 READ - set READ to freeze the registers\n" +
            "                  before reading, set WRITE before updating them\n" +
            "  0x07F9 seconds  bit7 = ST, the oscillator stop bit\n" +
            "  0x07FA minutes  0x07FB hours   0x07FC day\n" +
            "  0x07FD date     0x07FE month   0x07FF year");
        println("done");
    }

    private void def(Address a, DataType t, String nm) {
        try {
            clearListing(a, a.add(t.getLength() - 1));
            createData(a, t);
        } catch (Exception e) { println("data at " + a + ": " + e.getMessage()); }
    }
}

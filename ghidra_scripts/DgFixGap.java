// Repair the misaligned instruction at 0x0D8E and audit every address space.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.ArrayDataType;
import ghidra.program.model.data.ByteDataType;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class DgFixGap extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");

        // 0x0D8E is 'LJMP 0x0E4E' (02 0E 4E); the old decode started one byte late
        clearListing(c.getAddress(0x0d8e), c.getAddress(0x0d90));
        disassemble(c.getAddress(0x0d8e));
        println("re-disassembled 0x0D8E: " + getInstructionAt(c.getAddress(0x0d8e)));

        // the orphaned 48-byte block
        clearListing(c.getAddress(0x175f), c.getAddress(0x178e));
        createData(c.getAddress(0x175f), new ArrayDataType(ByteDataType.dataType, 48, 1));
        currentProgram.getSymbolTable().createLabel(c.getAddress(0x175f),
                "OrphanTable_ChaseAnimation", SourceType.USER_DEFINED);
        setPlateComment(c.getAddress(0x175f),
          "48 orphaned bytes, 0x175F..0x178E.  NOTHING in the ROM references them:\n" +
          "no 'MOV DPTR,#imm' points here, and a scan of every 16-bit word in the\n" +
          "image finds only two values in this range, both coincidental byte pairs\n" +
          "inside instructions (0x0AEE is 'JNZ' + 'MOV', 0x1D6B is 'JNB 0x17,...').\n" +
          "\n" +
          "Read as 8 bytes then ten 4-byte groups, the groups look like whole-display\n" +
          "segment frames and they trace a single lit segment right around the\n" +
          "perimeter of the 4-digit display:\n" +
          "   21 01 00 00   a+f , a\n" +
          "   31 00 00 00   a+e+f\n" +
          "   38 00 00 00   d+e+f\n" +
          "   18 08 00 00   d+e , d\n" +
          "   08 08 08 00   d , d , d          <- travelling left to right along\n" +
          "   00 08 08 08   d , d , d             the bottom\n" +
          "   00 00 08 0c   d , c+d\n" +
          "   00 00 00 0e   b+c+d\n" +
          "   00 00 00 07   a+b+c\n" +
          "   00 00 01 03   a , a+b            <- and back along the top\n" +
          "i.e. a rotating 'busy' animation, most likely for the heat-up phase, that\n" +
          "was left in the image when whatever drove it was removed.  The leading\n" +
          "8 bytes 00 01 01 01 01 01 01 00 would fit per-frame durations.\n" +
          "This reading is plausible but UNPROVEN - there is no code to check it against.");

        // ---- audit ----
        report("INTMEM", 0x00, 0xFF);
        report("BITS",   0x00, 0x7F);
        report("EXTMEM", 0x0000, 0x07FF);
    }

    private void report(String space, int lo, int hi) throws Exception {
        AddressSpace sp = currentProgram.getAddressFactory().getAddressSpace(space);
        StringBuilder gaps = new StringBuilder();
        int named = 0, run = -1;
        for (int a = lo; a <= hi + 1; a++) {
            boolean ok = false;
            if (a <= hi) {
                Symbol[] s = currentProgram.getSymbolTable().getSymbols(sp.getAddress(a));
                if (s != null && s.length > 0) {
                    String n = s[0].getName();
                    ok = !(n.startsWith("DAT_") || n.startsWith("BANK") || n.matches("^[0-9a-f]{2}\\.[0-7]$"));
                }
            }
            if (ok) { named++; if (run >= 0) { gaps.append(String.format(" %04X-%04X", run, a-1)); run = -1; } }
            else if (run < 0) run = a;
        }
        if (run >= 0 && run <= hi) gaps.append(String.format(" %04X-%04X", run, hi));
        println(String.format("%-7s %04X-%04X : %d named, unnamed:%s",
                space, lo, hi, named, gaps.length() == 0 ? " none" : gaps.toString()));
    }
}

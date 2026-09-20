// Execute the Keil C51 initialisation table against Ghidra's memory, so IRAM and
// XDATA hold the state main() is entered with.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;

public class DgApplyInit extends GhidraScript {
    private Memory mem;
    private AddressSpace IM, EX, CO;
    private int nIram = 0, nXdata = 0, nBits = 0, nz = 0;

    @Override public void run() throws Exception {
        mem = currentProgram.getMemory();
        IM = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        EX = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        CO = currentProgram.getAddressFactory().getAddressSpace("CODE");

        for (MemoryBlock b : mem.getBlocks())
            if (!b.isInitialized() && (b.getName().equals("XDATA")
                || b.getName().startsWith("REG_BANK") || b.getName().equals("INTMEM"))) {
                mem.convertToInitialized(b, (byte) 0);
                println("converted " + b.getName() + " to initialised");
            }

        // 1. _RESET clears IDATA 0x7F..0x01 (note: 0x00 is NOT cleared by that loop)
        for (int a = 0x01; a <= 0x7f; a++) mem.setByte(IM.getAddress(a), (byte) 0);

        // 2. walk the table exactly as the interpreter at 0x25FC does
        int p = 0x024e;
        while (true) {
            int ctl = u(CO, p);
            if (ctl == 0) { println("terminator at 0x" + Integer.toHexString(p)); break; }
            p++;
            int cnt = ctl & 0x3f;
            if ((cnt & 0x20) != 0) { cnt = (cnt & 0x1f) * 256 + u(CO, p); p++; }
            int typ = ctl & 0xc0;
            if (typ == 0x00 || typ == 0x80) {            // IDATA / PDATA byte fill
                int dst = u(CO, p); p++;
                AddressSpace sp = (typ == 0x00) ? IM : EX;
                for (int k = 0; k < cnt; k++) {
                    int v = u(CO, p + k);
                    mem.setByte(sp.getAddress(dst + k), (byte) v);
                    if (typ == 0x00) nIram++; else nXdata++;
                    if (v != 0) nz++;
                }
                p += cnt;
            } else if (typ == 0xc0) {                     // bit fill - clears, see 0x25DD
                for (int k = 0; k < cnt; k++) {
                    int b = u(CO, p + k);
                    Address ba = IM.getAddress(0x20 + (b >> 3));
                    mem.setByte(ba, (byte) (u(IM, 0x20 + (b >> 3)) & ~(1 << (b & 7))));
                    nBits++;
                }
                p += cnt;
            } else {                                      // XDATA block, 16-bit address
                int dst = (u(CO, p) << 8) | u(CO, p + 1); p += 2;
                for (int k = 0; k < cnt; k++) {
                    int v = u(CO, p + k);
                    mem.setByte(EX.getAddress(dst + k), (byte) v);
                    nXdata++; if (v != 0) nz++;
                }
                p += cnt;
            }
        }
        println(String.format("applied: %d IRAM bytes, %d XDATA bytes, %d bit clears, %d non-zero",
                nIram, nXdata, nBits, nz));

        println("non-zero locations after initialisation:");
        for (int a = 0; a <= 0xff; a++) { int v = u(IM, a);
            if (v != 0) println(String.format("   IRAM  0x%02X = 0x%02X  %s", a, v, nm(IM, a))); }
        for (int a = 0; a <= 0x7ff; a++) { int v = u(EX, a);
            if (v != 0) println(String.format("   XDATA 0x%04X = 0x%02X  %s", a, v, nm(EX, a))); }
    }

    private int u(AddressSpace sp, int off) throws Exception { return mem.getByte(sp.getAddress(off)) & 0xff; }
    private String nm(AddressSpace sp, int off) {
        var s = currentProgram.getSymbolTable().getSymbols(sp.getAddress(off));
        return (s != null && s.length > 0) ? s[0].getName() : "";
    }
}

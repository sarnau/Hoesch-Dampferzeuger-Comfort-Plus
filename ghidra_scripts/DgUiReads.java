// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgUiReads extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        for (long site : new long[]{0x0931L, 0x0a6eL, 0x1200L}) {
            println("--- from CODE:" + Long.toHexString(site) + " ---");
            InstructionIterator it = l.getInstructions(c.getAddress(site), true);
            int n = 0;
            while (it.hasNext() && n++ < 12) {
                Instruction i = it.next();
                println("   " + i.getAddress() + "  " + i.toString());
            }
        }
    }
}

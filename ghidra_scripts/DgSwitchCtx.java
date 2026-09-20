// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgSwitchCtx extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        for (long site : new long[]{0x0c7fL, 0x096cL}) {
            println("--- 16 instructions before the call at CODE:" + Long.toHexString(site) + " ---");
            java.util.List<String> buf = new java.util.ArrayList<>();
            InstructionIterator it = l.getInstructions(c.getAddress(site - 0x30), true);
            while (it.hasNext()) {
                Instruction i = it.next();
                if (i.getAddress().getOffset() > site) break;
                buf.add(i.getAddress() + "  " + i.toString());
            }
            for (String s : buf.subList(Math.max(0, buf.size()-16), buf.size())) println("   " + s);
        }
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
public class DgSwitchDump extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        for (long start : new long[]{0x273eL, 0x2764L}) {
            Address a = c.getAddress(start);
            Function f = l.getFunctionAt(a);
            println("===== " + (f!=null?f.getName():"?") + " @ " + a + " =====");
            Address end = c.getAddress(start + 0x40);
            InstructionIterator it = l.getInstructions(a, true);
            while (it.hasNext()) {
                Instruction i = it.next();
                if (i.getAddress().compareTo(end) > 0) break;
                println(String.format("%s  %-24s", i.getAddress(), i.toString()));
            }
        }
    }
}

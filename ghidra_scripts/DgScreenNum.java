// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgScreenNum extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        println("--- dispatch table at CODE:166b (12 x 3 bytes) ---");
        InstructionIterator it = l.getInstructions(c.getAddress(0x166b), true);
        int n = 0;
        while (it.hasNext() && n < 12) {
            Instruction i = it.next();
            long tgt = -1;
            if (i.getNumOperands() > 0 && i.getOpObjects(0).length > 0
                && i.getOpObjects(0)[0] instanceof Address)
                tgt = ((Address)i.getOpObjects(0)[0]).getOffset();
            Function f = tgt >= 0 ? l.getFunctionAt(c.getAddress(tgt)) : null;
            ghidra.program.model.symbol.Symbol sy =
                tgt >= 0 ? getSymbolAt(c.getAddress(tgt)) : null;
            println(String.format("  %2d  %s  %-20s -> %s", n, i.getAddress(), i.toString(),
                    f != null ? f.getName() : (sy != null ? sy.getName()+" (label)" : "unnamed")));
            n++;
        }
        println("\n--- every instruction mentioning IRAM 0x5d ---");
        it = l.getInstructions(c.getAddress(0), true);
        while (it.hasNext()) {
            Instruction i = it.next();
            String s = i.toString();
            if (!s.matches(".*\\b0x5d\\b.*")) continue;
            Function f = l.getFunctionContaining(i.getAddress());
            println(String.format("  %s  %-24s  %s", i.getAddress(), s, f!=null?f.getName():"-"));
        }
    }
}

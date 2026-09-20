// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgFtScan extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        println("--- instructions loading DPTR with 0x27 or 0x28 (FactoryTest_Step) ---");
        InstructionIterator it = l.getInstructions(c.getAddress(0), true);
        Instruction prev2 = null, prev1 = null;
        while (it.hasNext()) {
            Instruction i = it.next();
            String s = i.toString();
            if (s.equals("MOV DPTR,#0x27") || s.equals("MOV DPTR,#0x28")) {
                Function f = l.getFunctionContaining(i.getAddress());
                println(String.format("%s  %-18s  in %s", i.getAddress(), s,
                        f != null ? f.getName() : "-"));
                if (prev2 != null) println("        prev: " + prev2 + " / " + prev1);
                // print the next four instructions
                Instruction n = i.getNext();
                for (int k = 0; k < 4 && n != null; k++, n = n.getNext())
                    println("        next: " + n.getAddress() + "  " + n);
            }
            prev2 = prev1; prev1 = i;
        }
    }
}

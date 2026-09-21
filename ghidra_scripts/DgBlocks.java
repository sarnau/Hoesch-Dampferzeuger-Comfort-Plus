// Emit every basic block and every conditional branch in the program.
// Used by sim/branches.py to measure BLOCK coverage rather than the
// optimistic per-function coverage of sim/coverage.py.
//@category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.block.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class DgBlocks extends GhidraScript {
    @Override
    public void run() throws Exception {
        PrintWriter w = new PrintWriter(new FileWriter("/tmp/dg_blocks.txt"));
        BasicBlockModel bbm = new BasicBlockModel(currentProgram);
        CodeBlockIterator it = bbm.getCodeBlocks(monitor);
        int n = 0;
        while (it.hasNext()) {
            CodeBlock b = it.next();
            Address a = b.getFirstStartAddress();
            if (!a.getAddressSpace().getName().equals("CODE")) continue;
            Function f = getFunctionContaining(a);
            w.printf("BLOCK %04x %d %s%n", a.getOffset(), b.getNumAddresses(),
                     f == null ? "-" : f.getName());
            n++;
        }
        // conditional branches, with both successors
        int c = 0;
        InstructionIterator ii = currentProgram.getListing().getInstructions(true);
        while (ii.hasNext()) {
            Instruction ins = ii.next();
            if (ins.getFlowType().isConditional() && ins.getFlowType().isJump()) {
                Address[] fl = ins.getFlows();
                if (fl.length != 1) continue;
                Address fall = ins.getFallThrough();
                if (fall == null) continue;
                Function f = getFunctionContaining(ins.getAddress());
                w.printf("COND %04x taken=%04x fall=%04x %s%n",
                         ins.getAddress().getOffset(), fl[0].getOffset(),
                         fall.getOffset(), f == null ? "-" : f.getName());
                c++;
            }
        }
        w.close();
        println("blocks: " + n + "  conditional branches: " + c);
        println("written to /tmp/dg_blocks.txt");
    }
}

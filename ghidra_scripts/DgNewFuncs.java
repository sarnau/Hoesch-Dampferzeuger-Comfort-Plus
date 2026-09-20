// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;
public class DgNewFuncs extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        // collect every switch-table target
        Set<Long> targets = new TreeSet<>();
        for (long disp : new long[]{0x273eL, 0x2764L}) {
            int step = (disp==0x273eL)?3:4;
            for (Reference r : getReferencesTo(c.getAddress(disp))) {
                if (!r.getReferenceType().isCall()) continue;
                long p = r.getFromAddress().getOffset()
                       + l.getInstructionAt(r.getFromAddress()).getLength();
                while (true) {
                    int hi = currentProgram.getMemory().getByte(c.getAddress(p))&0xff;
                    int lo = currentProgram.getMemory().getByte(c.getAddress(p+1))&0xff;
                    long t=(hi<<8)|lo;
                    if (t==0) { int a=currentProgram.getMemory().getByte(c.getAddress(p+2))&0xff;
                                int b=currentProgram.getMemory().getByte(c.getAddress(p+3))&0xff;
                                targets.add((long)((a<<8)|b)); break; }
                    targets.add(t); p+=step;
                }
            }
        }
        println("switch targets: " + targets.size());
        int isFunc=0;
        List<String> funcsAtTargets = new ArrayList<>();
        for (long t : targets) {
            Function f = l.getFunctionAt(c.getAddress(t));
            if (f != null) { isFunc++; funcsAtTargets.add(String.format("CODE:%04x %s", t, f.getName())); }
        }
        println("of which now have a FUNCTION at them: " + isFunc);
        for (String s : funcsAtTargets) println("   " + s);
        println("\ntotal functions: " + currentProgram.getFunctionManager().getFunctionCount());
        println("\nfunctions named FUN_* (auto-created, unnamed):");
        int n=0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true))
            if (f.getName().startsWith("FUN_")) { println("   " + f.getEntryPoint() + " " + f.getName()); n++; }
        println("   count: " + n);
    }
}

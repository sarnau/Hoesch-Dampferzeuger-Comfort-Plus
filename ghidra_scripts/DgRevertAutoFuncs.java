// @category Dampfsauna
// Undo the functions auto-analysis created at switch-case bodies when
// DgSwitchFix re-created the table data. Restores them to plain labels.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
public class DgRevertAutoFuncs extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        long[] addrs = {0x07d4,0x080c,0x0831,0x0987,0x0d74,0x0db9,0x0fcd,0x1008};
        for (long a : addrs) {
            Address ad = c.getAddress(a);
            Function f = currentProgram.getListing().getFunctionAt(ad);
            if (f == null) { println(String.format("CODE:%04x  no function", a)); continue; }
            String name = f.getName();
            boolean auto = name.startsWith("FUN_");
            removeFunction(f);
            if (auto) {
                // drop the placeholder symbol too; leave the address unlabelled
                for (Symbol s : currentProgram.getSymbolTable().getSymbols(ad))
                    if (s.getName().startsWith("FUN_")) s.delete();
                println(String.format("CODE:%04x  removed function %s (and its symbol)", a, name));
            } else {
                println(String.format("CODE:%04x  removed function, label %s kept", a, name));
            }
        }
        println("functions now: " + currentProgram.getFunctionManager().getFunctionCount());
    }
}

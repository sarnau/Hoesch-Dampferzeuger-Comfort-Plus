// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;
public class DgXdata0B extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        println("reference counts around the service-parameter block:");
        for (int a = 0x04; a <= 0x0c; a++) {
            var ad = e.getAddress(a);
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(ad);
            String nm = ""; for (Symbol x : s) if (!x.isDynamic()) { nm = x.getName(); break; }
            StringBuilder who = new StringBuilder();
            for (Reference r : currentProgram.getReferenceManager().getReferencesTo(ad)) {
                var f = currentProgram.getListing().getFunctionContaining(r.getFromAddress());
                who.append(" ").append(f == null ? r.getFromAddress() : f.getName());
            }
            println(String.format("  0x%04X %-24s refs=%-2d %s", a, nm.isEmpty()?"-":nm,
                currentProgram.getReferenceManager().getReferenceCountTo(ad), who));
        }
    }
}

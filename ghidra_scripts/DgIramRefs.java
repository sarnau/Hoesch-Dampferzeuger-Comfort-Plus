// Reference counts for the top of IRAM, to see which slots are really used.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;
import java.util.*;

public class DgIramRefs extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        println("IRAM 0x66-0x7F, reference counts and who touches them:");
        for (int a = 0x66; a <= 0x7f; a++) {
            Address ad = im.getAddress(a);
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(ad);
            String nm = "";
            for (Symbol x : s) if (!x.isDynamic()) { nm = x.getName(); break; }
            Set<String> who = new TreeSet<>();
            for (Reference r : currentProgram.getReferenceManager().getReferencesTo(ad)) {
                var f = currentProgram.getListing().getFunctionContaining(r.getFromAddress());
                who.add(f == null ? r.getFromAddress().toString() : f.getName());
            }
            println(String.format("  0x%02X %-22s refs=%-3d %s", a, nm.isEmpty() ? "-" : nm,
                    currentProgram.getReferenceManager().getReferenceCountTo(ad),
                    who.isEmpty() ? "" : who));
        }
        println("\nSP initial value from _RESET: stack occupies 0x7D upward");
        int tot = 0, zero = 0;
        for (int a = 0x00; a <= 0xff; a++) {
            int c = currentProgram.getReferenceManager().getReferenceCountTo(im.getAddress(a));
            tot++; if (c == 0) zero++;
        }
        println("IRAM addresses with no references at all: " + zero + " of " + tot);
    }
}

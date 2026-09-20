// Report defined data in the RAM spaces and any labels now buried inside a data item.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.DataIterator;
import ghidra.program.model.symbol.Symbol;

public class DgDataAudit extends GhidraScript {
    @Override public void run() throws Exception {
        println("=== defined data in INTMEM / EXTMEM");
        int n = 0, interior = 0;
        StringBuilder bad = new StringBuilder();
        for (DataIterator it = currentProgram.getListing().getDefinedData(true); it.hasNext();) {
            Data d = it.next();
            String sp = d.getMinAddress().getAddressSpace().getName();
            if (!sp.equals("INTMEM") && !sp.equals("EXTMEM")) continue;
            n++;
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(d.getMinAddress());
            println(String.format("  %-13s %-10s len=%d  %s", d.getMinAddress(),
                d.getDataType().getName(), d.getLength(), s.length > 0 ? s[0].getName() : ""));
            // labels covered by, but not at the start of, this item
            for (int k = 1; k < d.getLength(); k++) {
                Address a = d.getMinAddress().add(k);
                Symbol[] si = currentProgram.getSymbolTable().getSymbols(a);
                if (si != null && si.length > 0) {
                    interior++;
                    bad.append(String.format("    %s  %-22s inside %s at %s%n",
                        a, si[0].getName(), d.getDataType().getName(), d.getMinAddress()));
                }
            }
        }
        println("total defined data items: " + n);
        println("=== labels now buried inside a data item: " + interior);
        print(bad.toString());
    }
}

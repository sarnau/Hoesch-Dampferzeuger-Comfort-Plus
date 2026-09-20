// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.DataIterator;
import ghidra.program.model.symbol.Symbol;
public class DgShowXdata extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        println("--- defined data in XDATA");
        for (DataIterator it = currentProgram.getListing().getDefinedData(true); it.hasNext();) {
            Data d = it.next();
            if (!d.getMinAddress().getAddressSpace().equals(e)) continue;
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(d.getMinAddress());
            println(String.format("  %s  %-16s %-18s len=%d", d.getMinAddress(),
                d.getDataType().getName(), s.length>0?s[0].getName():"", d.getLength()));
        }
        println("--- labelled XDATA locations with incoming references");
        int withRefs=0, total=0;
        for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(false)) {
            if (!s.getAddress().getAddressSpace().equals(e)) continue;
            total++;
            int n = currentProgram.getReferenceManager().getReferenceCountTo(s.getAddress());
            if (n>0) withRefs++;
        }
        println("  " + withRefs + " of " + total + " XDATA symbols have incoming references");
    }
}

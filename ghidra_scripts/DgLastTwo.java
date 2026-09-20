// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Data;
import ghidra.program.model.symbol.Symbol;
public class DgLastTwo extends GhidraScript {
    @Override public void run() throws Exception {
        for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(false)) {
            if (s.isDynamic()) continue;
            String n = s.getName();
            if (!n.endsWith("_Hi") && !n.endsWith("_Lo")) continue;
            Data d = currentProgram.getListing().getDataContaining(s.getAddress());
            boolean buried = d != null && d.isDefined() && !d.getMinAddress().equals(s.getAddress());
            println(String.format("%s  %-26s buried=%s  container=%s", s.getAddress(), n, buried,
                d != null && d.isDefined() ? d.getDataType().getName()+"@"+d.getMinAddress() : "-"));
            if (buried) { s.delete(); println("   -> deleted (redundant, inside the 16-bit item)"); }
            else if (d != null && d.isDefined() && d.getLength() == 2) {
                s.setName(n.substring(0, n.length()-3), ghidra.program.model.symbol.SourceType.USER_DEFINED);
                println("   -> renamed to " + n.substring(0, n.length()-3));
            }
        }
        println("done");
    }
}

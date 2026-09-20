// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgDead2 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        SymbolTable st = currentProgram.getSymbolTable();
        String[][] v = {{"53","Dead_Iram53"},{"59","Dead_Iram59"},
                        {"6a","Dead_HeatVar_Hi"},{"6b","Dead_HeatVar_Lo"}};
        for (String[] x : v) {
            var a = im.getAddress(Integer.parseInt(x[0],16));
            Symbol[] s = st.getSymbols(a);
            if (s!=null && s.length>0) s[0].setName(x[1], SourceType.USER_DEFINED);
            else st.createLabel(a, x[1], SourceType.USER_DEFINED);
        }
        println("marked 4 dead IRAM bytes");
    }
}

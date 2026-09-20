// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgDead extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        SymbolTable st = currentProgram.getSymbolTable();
        String[][] v = {
            {"000b","Dead_ServiceParam5"},
            {"0029","Dead_TestCounter_Hi"}, {"002a","Dead_TestCounter_Lo"},
            {"0032","Dead_TempVar_Hi"},     {"0033","Dead_TempVar_Lo"},
        };
        for (String[] x : v) {
            var a = e.getAddress(Integer.parseInt(x[0],16));
            Symbol[] s = st.getSymbols(a);
            if (s!=null && s.length>0) s[0].setName(x[1], SourceType.USER_DEFINED);
            else st.createLabel(a, x[1], SourceType.USER_DEFINED);
        }
        var a34 = e.getAddress(0x34);
        Symbol[] s34 = st.getSymbols(a34);
        if (s34!=null && s34.length>0) s34[0].setName("WriteOnly_TempPrevAsLong", SourceType.USER_DEFINED);
        println("marked 6 dead/write-only XDATA variables");
    }
}

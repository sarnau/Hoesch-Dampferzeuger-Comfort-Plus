// @category Dampfsauna
// Remove the bogus PCA register names at SFR 0xE9-0xEE.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgFixCCAP extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace sfr = currentProgram.getAddressFactory().getAddressSpace("SFR");
        SymbolTable st = currentProgram.getSymbolTable();
        String why =
            "Not a C515 register. The plain SAB-C515 has no programmable counter\n" +
            "array; CL and CCAP0L..CCAP4L at 0xE9-0xEE belong to the Atmel/Philips\n" +
            "PCA and leaked in from a generic 8051 profile. The matching high\n" +
            "halves at 0xF9-0xFE were already marked reserved by FixC515, which\n" +
            "missed these six. Nothing in the image references them - zero hits\n" +
            "across 100% CODE coverage - and SDCC's own mcs51/sab80515.h leaves\n" +
            "0xE9-0xEE undeclared too.";
        int n = 0;
        for (int a = 0xE9; a <= 0xEE; a++) {
            Address ad = sfr.getAddress(a);
            String want = String.format("rsv_%02x", a);
            for (Symbol s : st.getSymbols(ad)) {
                println(String.format("SFR:%02X  %s -> %s", a, s.getName(), want));
                s.setName(want, SourceType.USER_DEFINED);
                n++;
            }
            setEOLComment(ad, "reserved on the C515");
            setPreComment(ad, why);
        }
        println("renamed " + n);
    }
}

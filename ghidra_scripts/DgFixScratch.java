// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.ShortDataType;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
public class DgFixScratch extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        for (Symbol s : currentProgram.getSymbolTable().getSymbols(im.getAddress(0x31)))
            if (!s.isDynamic()) s.delete();
        clearListing(im.getAddress(0x30), im.getAddress(0x31));
        createData(im.getAddress(0x30), ShortDataType.dataType);
        for (Symbol s : currentProgram.getSymbolTable().getSymbols(im.getAddress(0x30)))
            if (!s.isDynamic()) { s.setName("Dead_Iram30", SourceType.USER_DEFINED); break; }
        println("INTMEM:30 -> short Dead_Iram30 (never referenced; earlier 'Temp_Scratch' was a guess)");
        int n=0; for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(false))
            if (!s.isDynamic() && (s.getName().endsWith("_Hi")||s.getName().endsWith("_Lo"))) n++;
        println("remaining _Hi/_Lo labels: " + n);
    }
}

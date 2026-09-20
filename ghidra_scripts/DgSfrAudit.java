// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.Symbol;
public class DgSfrAudit extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace sfr = currentProgram.getAddressFactory().getAddressSpace("SFR");
        StringBuilder sb = new StringBuilder();
        for (int a = 0x80; a <= 0xFF; a++)
            for (Symbol s : currentProgram.getSymbolTable().getSymbols(sfr.getAddress(a)))
                sb.append(String.format("%02x %s%n", a, s.getName()));
        print(sb.toString());
    }
}

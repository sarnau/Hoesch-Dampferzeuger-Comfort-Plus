// @category Dampfsauna
// Audit the SFR space: dump every label and summarise the counts.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.Symbol;
public class DgSfrAudit extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace sfr = currentProgram.getAddressFactory().getAddressSpace("SFR");
        StringBuilder sb = new StringBuilder();
        int total = 0, reserved = 0;
        for (int a = 0x80; a <= 0xFF; a++)
            for (Symbol s : currentProgram.getSymbolTable().getSymbols(sfr.getAddress(a))) {
                sb.append(String.format("%02x %s%n", a, s.getName()));
                total++;
                if (s.getName().startsWith("rsv_")) reserved++;
            }
        print(sb.toString());
        println(String.format("%n%d SFR labels, %d marked reserved, %d named.",
                total, reserved, total - reserved));
        println("Compare against SDCC's mcs51/sab80515.h: the only register named here that");
        println("it does not also name should be SYSCON at 0xB1, a C515 addition.");
    }
}

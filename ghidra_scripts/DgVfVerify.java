// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
public class DgVfVerify extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        for (long a : new long[]{0x0100, 0x10ce}) {
            Function f = currentProgram.getListing().getFunctionAt(c.getAddress(a));
            println("--- " + f.getName() + " ---");
            for (String ln : di.decompileFunction(f, 60, monitor).getDecompiledFunction().getC().split("\n"))
                if (ln.contains("ValidFlag") || ln.contains("UiState")) println("   " + ln.trim());
        }
        di.dispose();
    }
}

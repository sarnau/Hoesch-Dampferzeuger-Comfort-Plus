// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgUiVerify extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        println("--- listing with equates applied ---");
        for (long a : new long[]{0x0127,0x0664,0x0992,0x09cf,0x0933,0x0a70}) {
            Instruction i = l.getInstructionAt(c.getAddress(a));
            println(String.format("   %s  %s", i.getAddress(), i.toString()));
        }
        println("\n--- Ui_Dispatch decompiled ---");
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        Function f = l.getFunctionAt(c.getAddress(0x11f0));
        DecompileResults r = di.decompileFunction(f, 60, monitor);
        String s = r.getDecompiledFunction().getC();
        for (String ln : s.split("\n")) if (ln.contains("UiState") || ln.contains("case") || ln.contains("switch")) println("   " + ln.trim());
        di.dispose();
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.lang.Register;
public class DgRegs extends GhidraScript {
    @Override public void run() throws Exception {
        for (Register r : currentProgram.getLanguage().getRegisters())
            println(String.format("%-10s %2d bits  base=%s", r.getName(), r.getBitLength(), r.getBaseRegister().getName()));
    }
}

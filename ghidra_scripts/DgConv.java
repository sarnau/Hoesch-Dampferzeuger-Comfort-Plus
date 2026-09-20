// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.lang.Register;
public class DgConv extends GhidraScript {
    @Override public void run() throws Exception {
        println("calling conventions: ");
        for (String s : currentProgram.getFunctionManager().getCallingConventionNames()) println("   " + s);
        println("default: " + currentProgram.getCompilerSpec().getDefaultCallingConvention().getName());
        println("\nregisters of interest:");
        for (String r : new String[]{"A","B","R0","R1","R2","R3","R4","R5","R6","R7","DPTR"}) {
            Register reg = currentProgram.getRegister(r);
            println("   " + r + " -> " + (reg==null ? "(none)" : reg.getName()+" "+reg.getBitLength()+" bits"));
        }
        // try a custom-storage prototype on I2C_WriteByte_GetAck (byte in R7)
        Function f = getFunctionAt(currentProgram.getAddressFactory()
                        .getAddressSpace("CODE").getAddress(0x17f4));
        Register r7 = currentProgram.getRegister("R7");
        try {
            ParameterImpl p = new ParameterImpl("value", ByteDataType.dataType, r7, currentProgram);
            f.updateFunction(null, new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
                Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
            println("\nprototype set: " + f.getPrototypeString(true, false));
        } catch (Exception e) { println("\ncustom storage failed: " + e); }
    }
}

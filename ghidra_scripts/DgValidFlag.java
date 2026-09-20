// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class DgValidFlag extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        println("--- every access to XDATA 0x0007 (Nvram_ValidFlag) ---");
        InstructionIterator it = l.getInstructions(c.getAddress(0), true);
        while (it.hasNext()) {
            Instruction i = it.next();
            if (!i.toString().equals("MOV DPTR,#0x7")) continue;
            Function f = l.getFunctionContaining(i.getAddress());
            StringBuilder sb = new StringBuilder();
            Instruction n = i.getNext();
            for (int k = 0; k < 4 && n != null; k++, n = n.getNext())
                sb.append(n.toString()).append(" ; ");
            String kind = sb.toString().startsWith("MOVX A,@DPTR") ? "READ " : "WRITE";
            println(String.format("%s  %s  %-28s %s", i.getAddress(), kind,
                    f != null ? f.getName() : "-", sb));
        }
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.DataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
public class DgValidFlagType extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c  = currentProgram.getAddressFactory().getAddressSpace("CODE");
        AddressSpace xm = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        Listing l = currentProgram.getListing();

        DataType ui = currentProgram.getDataTypeManager()
                        .getDataType(new ghidra.program.model.data.CategoryPath("/Dampfsauna"), "UiState");
        if (ui == null) { println("!! /Dampfsauna/UiState not found"); return; }

        Address var = xm.getAddress(0x0007);
        clearListing(var, var);
        createData(var, ui);
        println("EXTMEM:0007 -> " + l.getDataAt(var).getDataType().getName()
                + " (" + l.getDataAt(var).getLength() + " byte)");

        /* equate the immediate that each write loads into A */
        EquateTable et = currentProgram.getEquateTable();
        int n = 0;
        InstructionIterator it = l.getInstructions(c.getAddress(0), true);
        while (it.hasNext()) {
            Instruction i = it.next();
            if (!i.toString().equals("MOV DPTR,#0x7")) continue;
            Instruction a = i.getNext();
            if (a == null) continue;
            /* pattern 1: MOV A,#k ; MOVX @DPTR,A       (a plain write) */
            /* pattern 2: MOVX A,@DPTR ; ... ; MOV A,#k ; MOVX @DPTR,A  (read then write) */
            for (int k = 0; k < 4 && a != null; k++, a = a.getNext()) {
                if (!a.getMnemonicString().equals("MOV")) continue;
                Scalar s = a.getScalar(1);
                Instruction nx = a.getNext();
                if (s == null || nx == null || !nx.toString().equals("MOVX @DPTR,A")) continue;
                long v = s.getUnsignedValue();
                String name = (v == 0xFF) ? "UiState_ErrorDisplay"
                            : (v == 0x01) ? "UiState_Normal" : null;
                if (name == null) continue;
                Equate eq = et.getEquate(name);
                if (eq == null) eq = et.createEquate(name, v);
                eq.addReference(a.getAddress(), 1);
                println("  equated " + a.getAddress() + "  " + a + "  -> " + name);
                n++;
                break;
            }
        }
        println("writes equated: " + n);
    }
}

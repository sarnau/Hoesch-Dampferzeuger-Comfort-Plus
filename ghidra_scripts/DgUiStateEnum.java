// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
public class DgUiStateEnum extends GhidraScript {
    @Override public void run() throws Exception {
        String[][] members = {
            {"UiState_Normal",          "0x01"},
            {"UiState_ClockEdit",       "0x02"},
            {"UiState_SetpointEdit",    "0x03"},
            {"UiState_ProgrammeEdit",   "0x04"},
            {"UiState_FragranceAmount", "0x05"},
            {"UiState_DuftScreen",      "0x06"},
            {"UiState_LoadingDefaults", "0x07"},
            {"UiState_ErrorDisplay",    "0xFF"},
        };
        EnumDataType e = new EnumDataType(new CategoryPath("/Dampfsauna"), "UiState", 1);
        for (String[] m : members) e.add(m[0], Long.decode(m[1]));
        e.setDescription("UI screen selector, IRAM 0x58. Ui_Dispatch @CODE:11f0 "
            + "tests 0xFF first, then range-checks 1..7 and jumps through the "
            + "LJMP table at CODE:1213. Never takes the value 0.");
        DataType dt = currentProgram.getDataTypeManager()
            .addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        println("enum: " + dt.getPathName() + " (" + dt.getLength() + " byte)");

        // apply it to the variable itself
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        Address var = im.getAddress(0x58);
        clearListing(var, var);
        createData(var, dt);
        println("applied at " + var + " -> " + currentProgram.getListing().getDataAt(var).getDataType().getName());

        // equate the immediates
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        long[][] sites = {
            {0x0127,7},{0x012e,1},{0x042f,7},{0x0664,0xff},{0x07ac,1},{0x07f7,1},
            {0x095c,5},{0x0992,2},{0x09ae,3},{0x09c7,4},{0x09cb,7},{0x09cf,6},
            {0x0b81,1},{0x0b97,1},{0x0ca9,1},{0x0cc9,1},{0x0fd6,1},{0x10c7,1},
            {0x0933,1},{0x0a70,1},              // the two CJNE comparisons
        };
        EquateTable et = currentProgram.getEquateTable();
        int done = 0;
        for (long[] s : sites) {
            Address a = c.getAddress(s[0]);
            Instruction i = currentProgram.getListing().getInstructionAt(a);
            if (i == null) { println("  !! no instruction at " + a); continue; }
            int op = -1;
            for (int k = 0; k < i.getNumOperands(); k++) {
                Scalar sc = i.getScalar(k);
                if (sc != null && (sc.getUnsignedValue() & 0xff) == s[1]) { op = k; break; }
            }
            if (op < 0) { println("  !! no scalar " + s[1] + " in " + i + " at " + a); continue; }
            String name = null;
            for (String[] m : members) if (Long.decode(m[1]) == s[1]) name = m[0];
            Equate eq = et.getEquate(name);
            if (eq == null) eq = et.createEquate(name, s[1]);
            eq.addReference(a, op);
            done++;
        }
        println("equates applied: " + done + "/" + sites.length);
    }
}

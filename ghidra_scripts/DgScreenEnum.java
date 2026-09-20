// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
public class DgScreenEnum extends GhidraScript {
    @Override public void run() throws Exception {
        String[][] m = {
            {"ScreenNum_Dashes",            "0x00"},
            {"ScreenNum_Clock",             "0x01"},
            {"ScreenNum_ClockBlink",        "0x02"},
            {"ScreenNum_Temperature",       "0x03"},
            {"ScreenNum_TemperatureBlink",  "0x04"},
            {"ScreenNum_Fault",             "0x05"},
            {"ScreenNum_Nibbles",           "0x06"},
            {"ScreenNum_NibblesU",          "0x07"},
            {"ScreenNum_Value",             "0x08"},
            {"ScreenNum_ProgFragranceOn",   "0x09"},
            {"ScreenNum_ProgFragranceOff",  "0x0A"},
            {"ScreenNum_ValueBlink",        "0x0B"},
            {"ScreenNum_COUNT",             "0x0C"},   // the bound in Panel_Update
        };
        EnumDataType e = new EnumDataType(new CategoryPath("/Dampfsauna"), "ScreenNum", 1);
        for (String[] x : m) e.add(x[0], Long.decode(x[1]));
        e.setDescription("Display screen selector, IRAM 0x5D. Panel_Update @CODE:1658 "
            + "range-checks < 12 and jumps through the LJMP table at CODE:166b. "
            + "Names describe what each screen renders. ScreenNum_Nibbles (6) is "
            + "present in the table but never assigned. ScreenNum_COUNT is not a "
            + "screen: it is the exclusive upper bound Panel_Update checks against.");
        DataType dt = currentProgram.getDataTypeManager()
            .addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        println("enum: " + dt.getPathName() + " (" + dt.getLength() + " byte)");

        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        Address var = im.getAddress(0x5D);
        clearListing(var, var);
        createData(var, dt);
        println("applied at " + var + " -> "
            + currentProgram.getListing().getDataAt(var).getDataType().getName());

        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        long[][] sites = {
            {0x079f,0x0b},{0x0897,0x0b},{0x0ae4,0x01},{0x0b03,0x03},{0x0b29,0x0b},
            {0x0b36,0x03},{0x0b41,0x01},{0x0b4b,0x05},{0x0c72,0x02},{0x0d4c,0x04},
            {0x102a,0x02},{0x1091,0x0a},{0x1096,0x09},{0x10b7,0x05},{0x2163,0x08},
            {0x21d5,0x08},{0x2244,0x04},{0x22b4,0x07},{0x2326,0x08},
        };
        EquateTable et = currentProgram.getEquateTable();
        int done = 0;
        for (long[] s : sites) {
            Address a = c.getAddress(s[0]);
            Instruction i = currentProgram.getListing().getInstructionAt(a);
            if (i == null) { println("  !! no instruction at " + a); continue; }
            // must be a write to the ScreenNum byte, not a use of the constant 0x5d
            if (!i.toString().startsWith("MOV 0x5d,#")) {
                println("  !! not a ScreenNum write: " + a + "  " + i); continue;
            }
            int op = -1;
            for (int k = 0; k < i.getNumOperands(); k++) {
                Scalar sc = i.getScalar(k);
                if (sc != null && (sc.getUnsignedValue() & 0xff) == s[1]) { op = k; break; }
            }
            if (op < 0) { println("  !! no scalar " + s[1] + " at " + a + " (" + i + ")"); continue; }
            String name = null;
            for (String[] x : m) if (Long.decode(x[1]) == s[1]) name = x[0];
            Equate eq = et.getEquate(name);
            if (eq == null) eq = et.createEquate(name, s[1]);
            eq.addReference(a, op);
            done++;
        }
        println("equates applied: " + done + "/" + sites.length);
    }
}

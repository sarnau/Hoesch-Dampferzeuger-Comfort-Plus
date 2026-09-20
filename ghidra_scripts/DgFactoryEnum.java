// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
public class DgFactoryEnum extends GhidraScript {
    @Override public void run() throws Exception {
        String[][] m = {
            {"FactoryTest_AllOff",   "0"},   /* everything released          */
            {"FactoryTest_Steam",    "1"},   /* P4.6 steam enable            */
            {"FactoryTest_Abluft",   "2"},   /* P4.5 extract fan             */
            {"FactoryTest_P4_4",     "3"},   /* P4.4                         */
            {"FactoryTest_Light",    "4"},   /* P4.3 cabin light             */
            {"FactoryTest_Option",   "5"},   /* P4.2 option relay            */
            {"FactoryTest_Pump",     "6"},   /* P4.0 fragrance pump          */
            {"FactoryTest_Heater",   "7"},   /* P4.7 heating contactor       */
            {"FactoryTest_AllOn",    "8"},   /* all eight together           */
            {"FactoryTest_FinalOff", "9"},   /* released again               */
            {"FactoryTest_Restart", "10"},   /* not a step: wraps back to 1  */
        };
        /* two bytes: the variable is a 16-bit big-endian pair at 0x27:0x28 */
        EnumDataType e = new EnumDataType(new CategoryPath("/Dampfsauna"), "FactoryTestStep", 2);
        for (String[] x : m) e.add(x[0], Long.parseLong(x[1]));
        e.setDescription("Index into the production relay test, XDATA 0x0027. "
            + "FactoryTest_RelaySequence @CODE:1964 range-checks it below "
            + "FactoryTest_Restart and jumps through the LJMP table at "
            + "CODE:1982; reaching Restart sends it back to FactoryTest_Steam, "
            + "so the jig cycles rather than stopping. Only reachable with a "
            + "P3.1 -> P3.0 loopback fitted.");
        DataType dt = currentProgram.getDataTypeManager()
            .addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        println("enum: " + dt.getPathName() + " (" + dt.getLength() + " bytes)");

        AddressSpace xm = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        Address var = xm.getAddress(0x0027);
        clearListing(var, xm.getAddress(0x0028));
        createData(var, dt);
        println("applied at " + var + " -> "
            + currentProgram.getListing().getDataAt(var).getDataType().getName());

        /* the only two symbolic immediates: the bound and the wrap target */
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        EquateTable et = currentProgram.getEquateTable();
        long[][] sites = {{0x1973, 10}, {0x1b9f, 10}};
        for (long[] s : sites) {
            Instruction i = currentProgram.getListing().getInstructionAt(c.getAddress(s[0]));
            if (i == null) { println("  no instruction at " + Long.toHexString(s[0])); continue; }
            int op = -1;
            for (int k = 0; k < i.getNumOperands(); k++) {
                Scalar sc = i.getScalar(k);
                if (sc != null && sc.getUnsignedValue() == s[1]) { op = k; break; }
            }
            if (op < 0) { println("  " + i.getAddress() + "  no scalar " + s[1] + " in: " + i); continue; }
            String name = null;
            for (String[] x : m) if (Long.parseLong(x[1]) == s[1]) name = x[0];
            Equate eq = et.getEquate(name);
            if (eq == null) eq = et.createEquate(name, s[1]);
            eq.addReference(c.getAddress(s[0]), op);
            println("  equated " + i.getAddress() + "  " + i + "  -> " + name);
        }
    }
}

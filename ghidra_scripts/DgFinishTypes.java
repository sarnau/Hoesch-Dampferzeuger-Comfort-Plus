// Finish the 16-bit conversion: an XDATA-targeted pointer typedef, and the
// five counter pairs that were still bytes.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class DgFinishTypes extends GhidraScript {
    private AddressSpace im;

    @Override public void run() throws Exception {
        im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        DataTypeManager dtm = currentProgram.getDataTypeManager();

        // a 2-byte pointer that actually resolves into EXTMEM
        DataType xp = null;
        try {
            TypedefDataType td = new TypedefDataType("xdata_ptr", new PointerDataType(null, 2));
            AddressSpaceSettingsDefinition.DEF.setValue(td.getDefaultSettings(), "EXTMEM");
            xp = dtm.addDataType(td, DataTypeConflictHandler.REPLACE_HANDLER);
            println("created typedef xdata_ptr -> EXTMEM");
        } catch (Throwable t) {
            println("could not set the pointer address space (" + t.getClass().getSimpleName()
                    + "); leaving the Ptr_* entries alone");
        }

        if (xp != null) {
            int[] ptrs = {0x2c,0x33,0x37,0x3b,0x3d,0x3f,0x41,0x43,0x49,0x4b,0x4f,0x54,0x56};
            for (int a : ptrs) retype(a, xp);
        }

        // the five 16-bit counters still stored as _Hi / _Lo byte pairs
        String[][] pairs = {
            {"09","AutoKeyHold"}, {"0b","PumpDoseCount"}, {"0d","FragrancePeriod"},
            {"12","AbluftRunOnA"}, {"14","AbluftRunOnB"},
        };
        for (String[] e : pairs) {
            int a = Integer.parseInt(e[0], 16);
            // drop the _Lo label before the 2-byte item swallows it
            for (Symbol s : currentProgram.getSymbolTable().getSymbols(im.getAddress(a + 1)))
                if (!s.isDynamic() && s.getName().endsWith("_Lo")) s.delete();
            retype(a, ShortDataType.dataType);
            for (Symbol s : currentProgram.getSymbolTable().getSymbols(im.getAddress(a)))
                if (!s.isDynamic()) { s.setName(e[1], SourceType.USER_DEFINED); break; }
            println("  " + e[1] + " -> short at INTMEM:" + e[0]);
        }
        println("done");
    }

    private void retype(int off, DataType t) {
        try {
            Address a = im.getAddress(off);
            clearListing(a, a.add(t.getLength() - 1));
            createData(a, t);
        } catch (Exception e) {
            println("  retype INTMEM:" + Integer.toHexString(off) + " failed: " + e.getMessage());
        }
    }
}

// @category Dampfsauna
// Normalise the Keil switch-dispatch tables: uniform 2-byte pointers for every
// target slot (including terminators), and typed case selectors.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;
public class DgSwitchFix extends GhidraScript {
    AddressSpace c; Listing l; DataType PTR;
    int nPtr=0, nCase=0;

    void put(long a, DataType dt) throws Exception {
        Address ad = c.getAddress(a);
        Data d = l.getDataAt(ad);
        if (d != null && d.isDefined()
            && d.getDataType().getName().equals(dt.getName())
            && d.getLength() == dt.getLength()) return;              // already right
        clearListing(ad, c.getAddress(a + dt.getLength() - 1));
        createData(ad, dt);
        println(String.format("   CODE:%04x  -> %s", a, dt.getName()));
    }

    @Override public void run() throws Exception {
        c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        l = currentProgram.getListing();
        // reuse the exact pointer type the good entries already use
        Data good = l.getDataAt(c.getAddress(0x2289));
        PTR = good.getDataType();
        println("pointer type: " + PTR.getName() + " (" + PTR.getLength() + " bytes)");

        for (long disp : new long[]{0x273eL, 0x2764L}) {
            int step = (disp == 0x273eL) ? 3 : 4;
            DataType caseDt = (step == 3) ? ByteDataType.dataType : WordDataType.dataType;
            List<Address> callers = new ArrayList<>();
            for (Reference r : getReferencesTo(c.getAddress(disp)))
                if (r.getReferenceType().isCall()) callers.add(r.getFromAddress());
            Collections.sort(callers);
            for (Address call : callers) {
                long p = call.getOffset() + l.getInstructionAt(call).getLength();
                while (true) {
                    int thi = currentProgram.getMemory().getByte(c.getAddress(p)) & 0xff;
                    int tlo = currentProgram.getMemory().getByte(c.getAddress(p+1)) & 0xff;
                    put(p, PTR); nPtr++;                       // target / terminator
                    if (((thi<<8)|tlo) == 0) { put(p+2, PTR); nPtr++; break; }  // default
                    put(p+2, caseDt); nCase++;                 // case selector
                    p += step;
                }
            }
        }
        println(String.format("done: %d pointer slots, %d case selectors", nPtr, nCase));
    }
}

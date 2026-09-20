// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.DataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;
public class DgSwitchAudit2 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        Map<String,Integer> dtCount = new TreeMap<>();
        List<String> odd = new ArrayList<>();
        for (long disp : new long[]{0x273eL, 0x2764L}) {
            int step = (disp == 0x273eL) ? 3 : 4;
            List<Address> callers = new ArrayList<>();
            for (Reference r : getReferencesTo(c.getAddress(disp)))
                if (r.getReferenceType().isCall()) callers.add(r.getFromAddress());
            Collections.sort(callers);
            for (Address call : callers) {
                Instruction ci = l.getInstructionAt(call);
                long p = call.getOffset() + ci.getLength();
                while (true) {
                    int thi = currentProgram.getMemory().getByte(c.getAddress(p)) & 0xff;
                    int tlo = currentProgram.getMemory().getByte(c.getAddress(p+1)) & 0xff;
                    long want = (thi<<8)|tlo;
                    Data d = l.getDataAt(c.getAddress(p));
                    String dn = (d==null||!d.isDefined()) ? "<undefined>"
                              : d.getDataType().getName() + "/" + d.getLength() + "b";
                    dtCount.merge(dn, 1, Integer::sum);
                    if (d == null || !d.isDefined())
                        odd.add(String.format("CODE:%04x  target slot NOT defined", p));
                    else if (d.getLength() != 2)
                        odd.add(String.format("CODE:%04x  target slot is %d bytes, expected 2 (%s)",
                                p, d.getLength(), d.getDataType().getName()));
                    // reference from the target slot
                    Reference[] rs = getReferencesFrom(c.getAddress(p));
                    if (want != 0) {
                        boolean hit = false;
                        for (Reference r : rs) if (r.getToAddress().getOffset()==want) hit=true;
                        if (!hit) odd.add(String.format("CODE:%04x  no reference to CODE:%04x", p, want));
                    }
                    // the case selector: ONE item of (step-2) bytes at p+2.
                    // On the terminator, p+2 is the DEFAULT pointer instead.
                    if (want != 0) {
                        Data cd = l.getDataAt(c.getAddress(p+2));
                        String cn = (cd==null||!cd.isDefined()) ? "<undefined>"
                                  : cd.getDataType().getName() + "/" + cd.getLength() + "b";
                        dtCount.merge("case:"+cn, 1, Integer::sum);
                        if (cd==null||!cd.isDefined())
                            odd.add(String.format("CODE:%04x  case selector NOT defined", p+2));
                        else if (cd.getLength() != step-2)
                            odd.add(String.format("CODE:%04x  case selector is %d bytes, expected %d",
                                    p+2, cd.getLength(), step-2));
                    }
                    if (want == 0) {
                        Data dd = l.getDataAt(c.getAddress(p+2));
                        String ddn = (dd==null||!dd.isDefined()) ? "<undefined>"
                                   : dd.getDataType().getName()+"/"+dd.getLength()+"b";
                        dtCount.merge("default:"+ddn, 1, Integer::sum);
                        if (dd==null||!dd.isDefined())
                            odd.add(String.format("CODE:%04x  DEFAULT slot NOT defined", p+2));
                        break;
                    }
                    p += step;
                }
            }
        }
        println("--- data types found across all tables ---");
        for (Map.Entry<String,Integer> e : dtCount.entrySet())
            println(String.format("  %-28s %d", e.getKey(), e.getValue()));
        println("\n--- anomalies (" + odd.size() + ") ---");
        for (String s : odd) println("  " + s);
    }
}

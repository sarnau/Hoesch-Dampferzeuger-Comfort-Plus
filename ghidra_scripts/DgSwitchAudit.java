// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.*;
import java.util.*;
public class DgSwitchAudit extends GhidraScript {
    AddressSpace c; Memory mem; Listing l;
    int rd(long a) throws Exception { return mem.getByte(c.getAddress(a)) & 0xff; }
    String mark(long a) {
        Address ad = c.getAddress(a);
        Instruction i = l.getInstructionContaining(ad);
        if (i != null) return "CODE(" + i.getAddress() + ")";
        Data d = l.getDataContaining(ad);
        if (d != null && d.isDefined())
            return d.getDataType().getName() + "@" + d.getAddress();
        return "undefined";
    }
    @Override public void run() throws Exception {
        c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        mem = currentProgram.getMemory(); l = currentProgram.getListing();
        long lo = 0x0000, hi = 0x2790;
        for (long disp : new long[]{0x273eL, 0x2764L}) {
            int step = (disp == 0x273eL) ? 3 : 4;
            Function df = l.getFunctionAt(c.getAddress(disp));
            println("\n########## " + (df!=null?df.getName():"?") + "  entry=" + step + " bytes ##########");
            List<Address> callers = new ArrayList<>();
            for (Reference r : getReferencesTo(c.getAddress(disp)))
                if (r.getReferenceType().isCall()) callers.add(r.getFromAddress());
            Collections.sort(callers);
            for (Address call : callers) {
                Instruction ci = l.getInstructionAt(call);
                long tbl = call.getOffset() + (ci != null ? ci.getLength() : 3);
                Function host = l.getFunctionContaining(call);
                println(String.format("\n--- call at %s in %s ; table at CODE:%04x",
                        call, host!=null?host.getName():"?", tbl));
                long p = tbl; int n = 0; boolean ok = true;
                while (true) {
                    if (p + step > hi) { println("   !! ran past 0x2790"); ok=false; break; }
                    int thi = rd(p), tlo = rd(p+1);
                    long tgt = (thi<<8)|tlo;
                    if (tgt == 0) {
                        long dhi = rd(p+2), dlo = rd(p+3);
                        long def = (dhi<<8)|dlo;
                        println(String.format("   term  CODE:%04x  0000 -> default CODE:%04x   [%s]",
                                p, def, mark(p)));
                        println("         default marked: " + mark(def)
                                + (l.getInstructionAt(c.getAddress(def))!=null ? "" : "  <-- NOT an instruction start"));
                        p += 4; break;
                    }
                    String cv;
                    if (step == 3) cv = String.format("0x%02x", rd(p+2));
                    else cv = String.format("0x%02x%02x", rd(p+2), rd(p+3));
                    boolean isInsn = l.getInstructionAt(c.getAddress(tgt)) != null;
                    boolean inRange = tgt >= lo && tgt < hi;
                    println(String.format("   case %-6s -> CODE:%04x %s%s   [bytes: %s]",
                            cv, tgt, inRange?"":" OUT OF RANGE",
                            isInsn?"":"  <-- NOT an instruction start", mark(p)));
                    if (!inRange || !isInsn) ok = false;
                    // references from the table entry to the target?
                    Reference[] rs = getReferencesFrom(c.getAddress(p));
                    if (rs.length == 0) println("         (no reference from table entry)");
                    p += step; n++;
                    if (n > 40) { println("   !! more than 40 entries, aborting"); ok=false; break; }
                }
                println(String.format("   => %d cases, table CODE:%04x-%04x (%d bytes), %s",
                        n, tbl, p-1, p-tbl, ok?"consistent":"PROBLEM"));
                println("   byte after table: " + mark(p));
            }
        }
    }
}

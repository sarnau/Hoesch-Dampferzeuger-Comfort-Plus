// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;
public class DgSwitchAudit3 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        println("--- references TO CODE:0000 (the reset vector) ---");
        int n=0;
        for (Reference r : getReferencesTo(c.getAddress(0x0000))) {
            println(String.format("   from %s  type=%s  source=%s",
                r.getFromAddress(), r.getReferenceType(), r.getSource()));
            n++;
        }
        println("   total: " + n);

        println("\n--- reference types emitted from table entries (sample) ---");
        long[] probes = {0x2286L,0x2289L,0x07bcL,0x096fL,0x0b57L,0x22aaL,0x07d0L,0x0983L};
        for (long p : probes) {
            StringBuilder sb = new StringBuilder();
            for (Reference r : getReferencesFrom(c.getAddress(p)))
                sb.append(String.format("%s->%s(%s) ", r.getReferenceType(), r.getToAddress(), r.getSource()));
            Data d = currentProgram.getListing().getDataAt(c.getAddress(p));
            println(String.format("   CODE:%04x  %-16s  %s", p,
                d!=null&&d.isDefined()?d.getDataType().getName():"<undef>",
                sb.length()==0?"(none)":sb.toString()));
        }
    }
}

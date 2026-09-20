// Rename decompiler locals where they correspond to a real value.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.pcode.HighFunction;
import ghidra.program.model.pcode.HighSymbol;
import ghidra.program.model.pcode.HighFunctionDBUtil;
import ghidra.program.model.symbol.SourceType;
import java.util.*;

public class DgLocals extends GhidraScript {
    private DecompInterface d;
    private AddressSpace CO;
    private int n = 0;

    @Override public void run() throws Exception {
        CO = currentProgram.getAddressFactory().getAddressSpace("CODE");
        d = new DecompInterface();
        d.openProgram(currentProgram);

        ren(0x15b8, "bVar1","keysFromSlave21", "bVar2","keysFromSlave20");
        ren(0x186c, "bVar1","sampleNow", "bVar2","sampleBefore");
        ren(0x1887, "bVar1","sampleNow", "bVar2","sampleBefore");
        ren(0x18a0, "bVar1","sampleNow", "bVar2","sampleBefore");
        ren(0x18b9, "cVar1","sampleNow", "cVar2","sampleBefore");
        ren(0x12f6, "bVar3","scaledDigit", "sVar2","tensProduct", "uVar4","tensDigit");
        ren(0x126c, "bVar3","scaledDigit", "bVar4","digitProduct", "cVar2","borrow");
        ren(0x13c3, "bVar3","scaledDigit", "bVar4","digitProduct", "cVar2","borrow");
        ren(0x1449, "bVar3","scaledDigit", "sVar4","digitProduct", "cVar2","borrow");
        ren(0x1358, "bVar2","nibble");
        ren(0x03b1, "bVar2","hoursBcd", "bVar3","hoursTensMin", "bVar4","minutesAcc",
                    "bVar5","minutesTens", "bVar6","minutesUnits", "sVar1","hourProduct");
        ren(0x089b, "bVar1","doseWindow", "cVar2","borrow", "cVar3","borrow2");
        ren(0x1c2d, "bVar2","integralBefore", "cVar1","borrow", "cVar3","borrow2");
        ren(0x0844, "bVar2","clamped", "bVar3","scratch", "cVar1","borrow");
        ren(0x1501, "bVar1","ledBits");
        ren(0x14cc, "uVar1","digit");
        ren(0x156f, "bVar1","ledBits");
        ren(0x0515, "bVar2","holdCount", "cVar1","borrow");
        ren(0x18ee, "bVar2","pinLevel", "cVar1","borrow");
        ren(0x10ce, "bVar2","slotIndex", "cVar3","borrow", "cVar4","borrow2");

        d.dispose();
        println("locals renamed: " + n);
    }

    private void ren(int off, String... pairs) {
        try {
            Function f = getFunctionAt(CO.getAddress(off));
            if (f == null) { println("no function at " + Integer.toHexString(off)); return; }
            DecompileResults r = d.decompileFunction(f, 40, monitor);
            if (!r.decompileCompleted()) { println(f.getName() + ": decompile failed"); return; }
            HighFunction hf = r.getHighFunction();
            Map<String,String> want = new LinkedHashMap<>();
            for (int i = 0; i + 1 < pairs.length; i += 2) want.put(pairs[i], pairs[i+1]);
            Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
            List<HighSymbol> syms = new ArrayList<>();
            while (it.hasNext()) syms.add(it.next());
            for (HighSymbol s : syms) {
                String nw = want.get(s.getName());
                if (nw == null) continue;
                try { HighFunctionDBUtil.updateDBVariable(s, nw, null, SourceType.USER_DEFINED); n++; }
                catch (Exception e) { println("  " + f.getName() + "." + s.getName() + ": " + e.getMessage()); }
            }
        } catch (Exception e) { println("ren " + Integer.toHexString(off) + ": " + e.getMessage()); }
    }
}

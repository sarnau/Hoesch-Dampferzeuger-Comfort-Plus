// Report byte-level coverage of the CODE block and list every gap.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;

public class DgCoverage extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        int END = 0x2791;                       // last non-pad byte is 0x2790
        boolean[] cov = new boolean[0x8000];
        String[] kind = new String[0x8000];
        for (InstructionIterator it = l.getInstructions(true); it.hasNext();) {
            Instruction i = it.next();
            int a = (int) i.getMinAddress().getOffset();
            for (int k = 0; k < i.getLength(); k++) { cov[a+k]=true; kind[a+k]="code"; }
        }
        for (DataIterator di = l.getDefinedData(true); di.hasNext();) {
            Data d = di.next();
            if (!d.getMinAddress().getAddressSpace().equals(c)) continue;
            int a = (int) d.getMinAddress().getOffset();
            for (int k = 0; k < d.getLength(); k++) { cov[a+k]=true; kind[a+k]="data"; }
        }
        int covered=0; for (int a=0;a<END;a++) if (cov[a]) covered++;
        println(String.format("CODE 0x0000-0x%04X : %d/%d bytes covered (%.1f%%)",
                END-1, covered, END, 100.0*covered/END));
        println("gaps:");
        int a=0;
        while (a<END) {
            if (!cov[a]) { int s0=a; while (a<END && !cov[a]) a++;
                println(String.format("   0x%04X-0x%04X  (%d bytes)", s0, a-1, a-s0)); }
            else a++;
        }
        // padding check
        Memory m = currentProgram.getMemory();
        boolean allzero=true; int first=-1;
        for (int p=END; p<0x8000; p++) {
            byte v=m.getByte(c.getAddress(p));
            if (v!=0) { allzero=false; if(first<0) first=p; }
        }
        println(String.format("0x%04X-0x7FFF : %s", END,
                allzero ? "all 0x00 padding" : "NOT all zero, first non-zero at 0x"+Integer.toHexString(first)));
    }
}

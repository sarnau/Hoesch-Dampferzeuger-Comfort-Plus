// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Data;
import ghidra.program.model.symbol.Symbol;
public class DgPtrCheck2 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        println("pointer targets now resolve to:");
        for (int a : new int[]{0x2c,0x33,0x41,0x4b,0x56}) {
            Data d = currentProgram.getListing().getDataAt(im.getAddress(a));
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(im.getAddress(a));
            println(String.format("  INTMEM:%02x %-18s %-12s value=%s", a,
                s.length>0?s[0].getName():"", d.getDataType().getName(), d.getValue()));
        }
        println("\n16-bit counters:");
        for (int a : new int[]{0x09,0x0b,0x0d,0x12,0x14}) {
            Data d = currentProgram.getListing().getDataAt(im.getAddress(a));
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(im.getAddress(a));
            println(String.format("  INTMEM:%02x %-18s %-8s len=%d value=%s", a,
                s.length>0?s[0].getName():"", d.getDataType().getName(), d.getLength(), d.getValue()));
        }
        int hi=0; for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(false))
            if (!s.isDynamic() && (s.getName().endsWith("_Hi")||s.getName().endsWith("_Lo"))) hi++;
        println("\nremaining _Hi/_Lo labels: " + hi);
    }
}

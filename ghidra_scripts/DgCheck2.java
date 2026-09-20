// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.Symbol;
public class DgCheck2 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        println("are the interior labels real or Ghidra-generated?");
        for (int a : new int[]{0x2d,0x34,0x4e,0x52,0x67}) {
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(im.getAddress(a));
            for (Symbol x : s) println(String.format("  INTMEM:%02x  %-20s dynamic=%s source=%s",
                a, x.getName(), x.isDynamic(), x.getSource()));
        }
        println("\nstill byte pairs / unlabelled:");
        for (int a = 0x09; a <= 0x15; a++) {
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(im.getAddress(a));
            var d = currentProgram.getListing().getDataAt(im.getAddress(a));
            println(String.format("  INTMEM:%02x  %-22s %s", a,
                s.length>0 ? s[0].getName() : "(none)",
                d!=null && d.isDefined() ? d.getDataType().getName()+" len="+d.getLength() : "undefined"));
        }
        println("\nPtr_* typed inconsistently:");
        for (int a : new int[]{0x2c,0x33,0x37,0x3b,0x3d,0x3f,0x41,0x43,0x49,0x4b,0x4f,0x54,0x56}) {
            var d = currentProgram.getListing().getDataAt(im.getAddress(a));
            Symbol[] s = currentProgram.getSymbolTable().getSymbols(im.getAddress(a));
            println(String.format("  INTMEM:%02x  %-20s %s", a, s.length>0?s[0].getName():"",
                d!=null&&d.isDefined()?d.getDataType().getName():"undefined"));
        }
    }
}

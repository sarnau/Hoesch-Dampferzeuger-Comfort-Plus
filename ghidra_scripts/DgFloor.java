// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgFloor extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        SymbolTable st = currentProgram.getSymbolTable();
        String[][] v = {{"0018","Prog_TimeFloor_Hi"},{"0019","Prog_TimeFloor_Lo"}};
        for (String[] x : v) {
            var a = e.getAddress(Integer.parseInt(x[0],16));
            Symbol[] s = st.getSymbols(a);
            if (s!=null && s.length>0) s[0].setName(x[1], SourceType.USER_DEFINED);
            else st.createLabel(a, x[1], SourceType.USER_DEFINED);
        }
        setPlateComment(currentProgram.getAddressFactory().getAddressSpace("CODE").getAddress(0x101d),
          getPlateComment(currentProgram.getAddressFactory().getAddressSpace("CODE").getAddress(0x101d))
          + "\n\nXDATA[0x0018:0x0019] = Prog_TimeFloor, the earliest time the value being\n" +
          "edited is allowed to take.  It is what makes overlapping programmes impossible:\n" +
          "   Key_Automatik_EnterProgramming  floor = 0            (0x09C1)\n" +
          "   Prog_EditOnTime, '#'            floor = this ON time (0x0D74)\n" +
          "   Prog_EditOffTime, every pass    OFF time clamped up to floor (0x0F80)\n" +
          "   Prog_EditFragrance, '#'         floor = this OFF time, then next programme\n" +
          "   Prog_EditOnTime, every pass     ON time clamped up to floor (0x0E4E)\n" +
          "Each editor also snaps the value to the floor if it reaches 0x05A0 = 1440\n" +
          "minutes, so times cannot wrap past midnight.");
        println("done");
    }
}

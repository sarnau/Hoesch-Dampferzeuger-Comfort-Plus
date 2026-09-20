// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
public class DgScreenLabels extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Object[][] n = {
            {0x168fL,"Screen00_Dashes"},          {0x1695L,"Screen01_Clock"},
            {0x169bL,"Screen02_ClockBlink"},      {0x16a6L,"Screen03_Temperature"},
            {0x16acL,"Screen04_TemperatureBlink"},{0x16b6L,"Screen05_Fault"},
            {0x16daL,"Screen06_Nibbles_Unused"},  {0x16dfL,"Screen07_NibblesU"},
            {0x16efL,"Screen08_Value"},           {0x1700L,"Screen09_ProgFragranceOn"},
            {0x1712L,"Screen10_ProgFragranceOff"},{0x1724L,"Screen11_ValueBlink"},
        };
        SymbolTable st = currentProgram.getSymbolTable();
        for (Object[] x : n) {
            Address a = c.getAddress((Long)x[0]);
            Symbol s = getSymbolAt(a);
            if (s == null) { st.createLabel(a, (String)x[1], SourceType.USER_DEFINED);
                             println("  created " + a + " " + x[1]); }
            else { String old = s.getName(); s.setName((String)x[1], SourceType.USER_DEFINED);
                   println("  " + a + "  " + old + " -> " + x[1]); }
        }
        println("\n--- Panel_Update decompiled ---");
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        Function f = currentProgram.getListing().getFunctionAt(c.getAddress(0x1658));
        for (String ln : di.decompileFunction(f, 60, monitor).getDecompiledFunction().getC().split("\n"))
            if (ln.contains("ScreenNum")) println("   " + ln.trim());
        di.dispose();
        println("\n--- sample sites ---");
        DecompInterface d2 = new DecompInterface(); d2.openProgram(currentProgram);
        Function g = currentProgram.getListing().getFunctionAt(c.getAddress(0x0a3a));
        if (g != null)
          for (String ln : d2.decompileFunction(g, 60, monitor).getDecompiledFunction().getC().split("\n"))
            if (ln.contains("ScreenNum")) println("   " + g.getName() + ": " + ln.trim());
        d2.dispose();
    }
}

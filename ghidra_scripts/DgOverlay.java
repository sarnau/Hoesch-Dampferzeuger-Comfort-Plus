// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgOverlay extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        SymbolTable st = currentProgram.getSymbolTable();
        for (int a : new int[]{0x77,0x79,0x7a}) {
            var ad = im.getAddress(a);
            Symbol[] s = st.getSymbols(ad);
            String nm = "OverlayGap_" + Integer.toHexString(a).toUpperCase();
            if (s != null && s.length > 0 && !s[0].isDynamic()) s[0].setName(nm, SourceType.USER_DEFINED);
            else st.createLabel(ad, nm, SourceType.USER_DEFINED);
        }
        setPlateComment(im.getAddress(0x72),
          "IRAM 0x72-0x7C is the Keil OVERLAID local-variable area, not declared globals.\n" +
          "BL51 analyses the call tree and gives functions that can never be active at the\n" +
          "same time the same addresses.  The evidence is 0x74:0x75, which is written by\n" +
          "five unrelated functions - Auto_EvaluateSchedule, Clock_PlusMinute,\n" +
          "NVRAM_ValidateAll, Key_ToggleHelper and Service_EditByteParam - and 0x76, shared\n" +
          "by RTC_SetTimeOfDay and Service_EditByteParam.\n" +
          "\n" +
          "None of 0x74-0x7C appears in the C51 initialisation table, which is the other\n" +
          "tell: overlaid locals are not initialised, only declared globals are.\n" +
          "\n" +
          "0x77, 0x79 and 0x7A have no references at all.  They are gaps in the overlay\n" +
          "map - slots the linker never had to assign because the largest group in this\n" +
          "band did not need them.  That makes them different from the dead variables in\n" +
          "the initialised area (0x0F, 0x10, 0x1C-0x1F, 0x30:31, 0x53, 0x59, 0x6A:6B),\n" +
          "which WERE declared in the source and are zeroed by the init table.\n" +
          "\n" +
          "The stack begins above this band: _RESET sets SP = 0x7C, so the first PUSH\n" +
          "writes 0x7D.  Nothing here is ever touched by the stack.");
        println("labelled 0x77/0x79/0x7A and documented the overlay band");
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
public class DgManualXref extends GhidraScript {
    private AddressSpace CO;
    @Override public void run() throws Exception {
        CO = currentProgram.getAddressFactory().getAddressSpace("CODE");
        currentProgram.getSymbolTable().createLabel(CO.getAddress(0x0b73), "Clock_Edit_IdleTimeout", SourceType.USER_DEFINED);
        currentProgram.getSymbolTable().createLabel(CO.getAddress(0x0c9e), "Setpoint_Edit_IdleTimeout", SourceType.USER_DEFINED);
        String t = "Idle timeout, reached on the 'no key' entry of the editor's switch table.\n"
          + "KeyHoldCount (IRAM[0x5B:0x5C]) counts scans in which the key state did not\n"
          + "change, so with nothing pressed it is an idle timer. At 0x0258 = 600 passes\n"
          + "= 15.0 s the UI state is forced back to 1, the normal display.\n"
          + "The edit buffer is NOT written to NVRAM - only the '#' key does that - so the\n"
          + "pending value is discarded. That is the manual's 'wird innerhalb von 15\n"
          + "Sekunden ... die Rauten-Taste nicht betaetigt, springt die Anzeige wieder in\n"
          + "den Normalbetrieb zurueck, die eingegebene Temperatur wird nicht\n"
          + "beruecksichtigt' (sections 13.3.1 and 13.3.2).";
        setPlateComment(CO.getAddress(0x0b73), t);
        setPlateComment(CO.getAddress(0x0c9e), t);
        setPlateComment(CO.getAddress(0x15b8), getPlateComment(CO.getAddress(0x15b8))
          + "\n\nKeyHoldCount is incremented while the debounced key state is UNCHANGED, so it\n"
          + "doubles as an idle timer when nothing is pressed. It saturates at 0xFFFF\n"
          + "(the clamp at 0x1636). The thresholds used against it, all at 25 ms/pass:\n"
          + "    0x0028 =   40 =  1 s   fast-repeat onset      (Key_FastRepeatTick)\n"
          + "    0x0050 =   80 =  2 s   Automatik long-press   (Key_Automatik_ShortPress)\n"
          + "                           and the 0x8C service combination (0x22D2)\n"
          + "    0x00C8 =  200 =  5 s   fragrance auto-save    (Fragrance_AmountEdit)\n"
          + "    0x0258 =  600 = 15 s   clock / setpoint edit timeout\n"
          + "All four match figures stated in the operating manual.");
        setPlateComment(CO.getAddress(0x1c2d), getPlateComment(CO.getAddress(0x1c2d))
          + "\n\nThe manual says the heater comes on about 10 minutes after steam is switched\n"
          + "on. There is NO such timer in the firmware: the heater is gated by\n"
          + "In_P1_0_SafetyChain (P1.0) alone. The 10 minutes is simply how long the\n"
          + "vessel takes to fill, which is further evidence that P1.0 is the water-level\n"
          + "probe rather than anything else.");
        println("done");
    }
}

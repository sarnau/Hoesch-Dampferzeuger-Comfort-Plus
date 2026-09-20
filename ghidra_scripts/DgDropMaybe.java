// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
public class DgDropMaybe extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        String[][] n = {
            {"1964","FactoryTest_RelaySequence"},
            {"1dd2","ControlLoop"},
            {"1fe8","Panel_And_Outputs_Update"},
            {"1bdb","Out_P4_5_Abluft"},
            {"1c20","Out_P4_2_OptionRelay"},
        };
        for (String[] e : n) {
            Function f = getFunctionAt(c.getAddress(Integer.parseInt(e[0],16)));
            if (f != null) { f.setName(e[1], SourceType.USER_DEFINED); println("renamed "+e[1]); }
        }
        setPlateComment(c.getAddress(0x1dd2),
          "ControlLoop - called from main() once per 25 ms pass.\n" +
          "  Toggle_P3_1                     toggle P3.1 for the loopback test\n" +
          "  TestMode_LoopbackDetect         watch P3.0 follow it\n" +
          "  if XDATA[0x25:0x26] == 1 -> FactoryTest_RelaySequence and return\n" +
          "  otherwise:\n" +
          "     Ui_Dispatch                  keys, menus, display state\n" +
          "     Out_P4_6_SteamEnable         P4.6\n" +
          "     Out_P4_5_Abluft              P4.5, K102\n" +
          "     Out_P4_0_FragrancePump       P4.0\n" +
          "     Out_P4_3_Light               P4.3, K104 (panel flag XOR wall switch)\n" +
          "     Out_P4_2_OptionRelay         P4.2, only if the service option is on\n" +
          "     Heater_Regulate              P4.7 time-proportional, and P4.4\n" +
          "     Out_DirectFromFlags          service mode override");
        setPlateComment(c.getAddress(0x1fe8),
          "Panel_And_Outputs_Update - Panel_Update then Outputs_UpdateP4.\n" +
          "Called from main() after ControlLoop, so the panel and the relays are both\n" +
          "refreshed once per 25 ms pass from the state the control loop just set.");
        println("done");
    }
}

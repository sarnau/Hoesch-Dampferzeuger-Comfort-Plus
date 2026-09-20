// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgX111c extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        String pc = getPlateComment(c.getAddress(0x18db));
        int i = pc.indexOf("AS INSTALLED (photo of terminal strip X111");
        if (i > 0) pc = pc.substring(0, i);
        setPlateComment(c.getAddress(0x18db), pc +
          "AS INSTALLED (terminal strip X111 on the machine this ROM came from):\n" +
          "  1-2   Pumpe        WIRED brown + black - the fragrance pump IS fitted, so\n" +
          "                     P4.0 and the Duft / per-programme fragrance path is live\n" +
          "  3-10  Anzeige 1+2  EMPTY - the second I2C bus has no consumer in this\n" +
          "                     machine, yet is clocked out regardless\n" +
          "  11-18 Bedienteil   all 8: weiss braun gruen gelb grau rosa blau rot\n" +
          "  19-20 Licht        OPEN - so In_ExtLightSwitchToggle is always 0 and\n" +
          "                     Out_P4_3_Light reduces to Want_Light_Panel. The XOR\n" +
          "                     branch has never been exercised in this machine.\n" +
          "  21-22 Muenz        bridged by a red SHORTING LINK - see below\n" +
          "  23-24 Wasser       wired - P1.0\n" +
          "  25-26 Temperatur   wired - the NTC\n" +
          "\n" +
          "THE MUENZ LINK IS WHY THIS MACHINE MAKES STEAM. P1.1 is a level enable, not\n" +
          "a toggle: with the contact open Input_Debounce_P1_1 never lifts IRAM[0x46]\n" +
          "off 0, and Auto_EvaluateSchedule opens with\n" +
          "    if (P1_1_DebounceState == 0) SteamDemand = 0;\n" +
          "so an open Muenz pair forces steam demand to zero every pass, in auto and in\n" +
          "manual mode alike. Bridging 21-22 is the standard way of commissioning the\n" +
          "unit without a coin timer. It is also the ideal external steam interface:\n" +
          "replace the link with a relay contact and closed = normal operation,\n" +
          "open = steam inhibited upstream of the scheduler, with the whole\n" +
          "Outputs_UpdateP4 safety scheme left untouched.");
        println("done");
    }
}

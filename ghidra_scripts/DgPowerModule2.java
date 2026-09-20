// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgPowerModule2 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        String pc = getPlateComment(c.getAddress(0x1c2d));
        // drop the earlier, wrong description of the Leistungsmodul
        int i = pc.indexOf("The Leistungsmodul (Artikel-Nr. 136053) carries");
        if (i > 0) pc = pc.substring(0, i);
        setPlateComment(c.getAddress(0x1c2d), pc +
          "The Leistungsmodul (Artikel-Nr. 136053) carries the heater current and is an\n" +
          "ACTIVE stage: three Sharp S21ME4 photo-triac / solid-state relays, V211, V221\n" +
          "and V231, one per phase, each with an S10K625 varistor, an X2 film capacitor\n" +
          "and resistor forming a snubber, and a 10 nF Y2 capacitor. Its terminals are\n" +
          "silkscreened L1_EIN / L1_AUS and so on - EIN in, AUS out - which is what the\n" +
          "wiring diagram renders as 'L1US'.\n" +
          "\n" +
          "It still has NO connection to the microcontroller. The firmware's only\n" +
          "influence on the heating is P4.7, time-proportional over a 10 s period, in\n" +
          "series with an STB 135 C limiter it can neither observe nor override.");
        setPlateComment(c.getAddress(0x12f6), getPlateComment(c.getAddress(0x12f6)) +
          "\n\nConfirmed against a photo of the running panel: it shows '30.0' followed by\n" +
          "the degree sign, i.e. two digits, the decimal point on digit 1, one decimal,\n" +
          "and the literal 0x63 segment pattern in digit 3.");
        println("done");
    }
}

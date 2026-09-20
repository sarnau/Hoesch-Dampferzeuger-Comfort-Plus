// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgCable extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        setPlateComment(c.getAddress(0x0003), getPlateComment(c.getAddress(0x0003)) +
          "\n\nPanel cable, from the 'Anschluss Bedienteil' box of the wiring diagram:\n" +
          "    11 weiss  +  |  supply for the Bedientableau, drawn as its own group\n" +
          "    12 braun  -  |\n" +
          "    13 gruen     |\n" +
          "    14 gelb      |\n" +
          "    15 grau      |  six signal conductors, drawn as a second group\n" +
          "    16 rosa      |\n" +
          "    17 blau      |\n" +
          "    18 rot       |\n" +
          "The firmware needs SCL, SDA and the SDA read-back path on this cable; which of\n" +
          "the six coloured wires carries what is NOT derivable from the code and needs a\n" +
          "continuity check to the C515 pins.\n" +
          "\n" +
          "Note the Normal/Service switch is drawn on the BASE BOARD side of that box,\n" +
          "beside terminals 21-26, matching jumper S101 in the board photo. It is not a\n" +
          "conductor in the panel cable.");
        setPlateComment(c.getAddress(0x1c2d), getPlateComment(c.getAddress(0x1c2d)) +
          "\n\nThe wiring diagram shows the heater chain as X101 Dampf -> STB 135 C ->\n" +
          "Heizschuetz, and the fresh-water Magnetventil driven from the WCS 1.0 level\n" +
          "unit (Artikel-Nr. 122425), NOT from the microcontroller. So no P4 bit is the\n" +
          "water valve, which makes P4.4 = K103 Zuluft the better reading: it is held on\n" +
          "for exactly as long as the regulator runs, which is what a supply-air blower\n" +
          "should do.");
        println("done");
    }
}

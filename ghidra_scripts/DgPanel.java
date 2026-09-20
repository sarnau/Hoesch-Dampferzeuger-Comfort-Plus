// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgPanel extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        setPlateComment(c.getAddress(0x15b8), getPlateComment(c.getAddress(0x15b8)) +
          "\n\nPANEL LAYOUT (Bedientableau, Artikel-Nr. 136054), from the figure in manual\n" +
          "section 13.1.  Every key LED sits at the upper LEFT of its key.\n" +
          "\n" +
          "      [steam icon]                    1   2   3   4\n" +
          "      (Automatik) (Hand)          I   O   O   O   O\n" +
          "                                  0   O   O   O   O\n" +
          "                                  @   O   O   O   O     @ = rose\n" +
          "                 [ 8 8 : 8 8 ]\n" +
          "      (Temperatur) (Uhrzeit) (up) (down)\n" +
          "      (Licht) (Duft)\n" +
          "      (Abluft) (Raute)\n" +
          "\n" +
          "THE KEY BITS ARE IN PHYSICAL READING ORDER, left to right, top to bottom:\n" +
          "    slave 0x20  bit 0  Temperatur      bit 4  Licht\n" +
          "                bit 1  Uhrzeit         bit 5  Duft\n" +
          "                bit 2  UP arrow        bit 6  Abluft\n" +
          "                bit 3  DOWN arrow      bit 7  Raute\n" +
          "    slave 0x21  bit 0  Automatik       bit 1  Hand\n" +
          "Each of those was derived independently from the code; that they come out in\n" +
          "panel order is a strong mutual check.\n" +
          "\n" +
          "Note the printed keys are UP and DOWN arrows.  The manual's wording 'linke\n" +
          "Pfeil-Taste' / 'rechte Pfeil-Taste' refers to their left/right POSITIONS:\n" +
          "the left one is UP = increase, the right one is DOWN = decrease.\n" +
          "The two arrow keys are the only ones with NO LED, which is exactly why there\n" +
          "are eight function-LED flags and not ten.");
        setPlateComment(c.getAddress(0x1501), getPlateComment(c.getAddress(0x1501)) +
          "\n\nFull panel inventory, matching the section 13.1 figure exactly:\n" +
          "    slave 0x22  8 LEDs   programme matrix rows I (bits 0-3) and 0 (bits 4-7)\n" +
          "    slave 0x21  6 LEDs   matrix row rose (bits 4-7), Hand (3), Automatik (2)\n" +
          "                         + 2 KEY inputs on bits 1:0\n" +
          "    slave 0x23  6 LEDs   Temperatur, Uhrzeit, Licht, Duft, Abluft, Raute\n" +
          "                         on bits 0,1,2,3,5,6 - bits 4 and 7 are UNUSED\n" +
          "    slave 0x20  8 KEY inputs\n" +
          "  = 20 LEDs (12 matrix + 8 function) and 10 keys, which is what the panel has.\n" +
          "The matrix row labels printed on the panel are I for the steam ON time, 0 for\n" +
          "the steam OFF time and a rose for fragrance, matching manual 13.4.4 to 13.4.6.\n" +
          "Two spare LED outputs remain on slave 0x23.");
        println("done");
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgX111 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        setPlateComment(c.getAddress(0x18db), getPlateComment(c.getAddress(0x18db)) +
          "\n\nAS INSTALLED (photo of terminal strip X111 on the machine this ROM came\n" +
          "from): only 12 of the 26 terminals carry a wire.\n" +
          "  1-2   Pumpe        EMPTY - no fragrance pump fitted, so P4.0 and the whole\n" +
          "                     Duft key / per-programme fragrance flag path is inert here\n" +
          "  3-6   Anzeige 1    EMPTY\n" +
          "  7-10  Anzeige 2    EMPTY - the second I2C bus has no consumer in this machine\n" +
          "  11-18 Bedienteil   all 8 wires: weiss braun gruen gelb grau rosa blau rot\n" +
          "  19-20 Licht        EMPTY - P1.2, the external changeover switch, never used\n" +
          "  21-22 Muenz        EMPTY - P1.1, the coin / external steam contact, never used\n" +
          "  23-24 Wasser       wired - P1.0\n" +
          "  25-26 Temperatur   wired - the NTC\n" +
          "\n" +
          "Consequence for an add-on interface: 19-20 and 21-22 are free screw terminals\n" +
          "landing directly on the two inputs this function debounces, so external steam\n" +
          "and light need no modification at all. Note P1.2 XORs into the light output -\n" +
          "it is a toggle, not a level.");
        println("done");
    }
}

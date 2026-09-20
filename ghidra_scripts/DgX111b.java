// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgX111b extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        String pc = getPlateComment(c.getAddress(0x18db));
        int i = pc.indexOf("AS INSTALLED (photo of terminal strip X111");
        if (i > 0) pc = pc.substring(0, i);
        setPlateComment(c.getAddress(0x18db), pc +
          "AS INSTALLED (photo of terminal strip X111 on the machine this ROM came\n" +
          "from), counting terminals from the block seams and the strip end cap:\n" +
          "  1-2   Pumpe        WIRED - brown + black; the fragrance pump IS fitted,\n" +
          "                     so P4.0 and the Duft / per-programme fragrance path is live\n" +
          "  3-10  Anzeige 1+2  EMPTY - eight bare screws; the second I2C bus has no\n" +
          "                     consumer in this machine, yet is clocked out regardless\n" +
          "  11-18 Bedienteil   all 8 wires: weiss braun gruen gelb grau rosa blau rot\n" +
          "  19-22 Licht, Muenz NOT RESOLVED from the photo - a red conductor loops\n" +
          "                     through this region and may land on 21, or may be the\n" +
          "                     slack of wire 18 (rot). Needs a direct look.\n" +
          "  23-24 Wasser       wired - P1.0\n" +
          "  25-26 Temperatur   wired - the NTC\n" +
          "\n" +
          "For an add-on interface: P1.1 and P1.2 are the two inputs this function\n" +
          "debounces, and both are CHANGEOVER inputs - P1.2 XORs into the light output\n" +
          "rather than forcing it - so an external dry contact parallels any existing\n" +
          "wall switch instead of replacing it, and is a toggle, not a level.");
        println("done");
    }
}

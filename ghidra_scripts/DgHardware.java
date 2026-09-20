// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgHardware extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        setPlateComment(c.getAddress(0x1e48), getPlateComment(c.getAddress(0x1e48)) +
          "\n\nWhy P4 is active low, confirmed from the board photos:\n" +
          "    P4.x -> 74HCT540 octal INVERTING buffer (U105 / U108)\n" +
          "         -> ULN2003A 7-channel Darlington sink array (U109)\n" +
          "         -> relay coil\n" +
          "A ULN2003 channel conducts when its input is HIGH, and the 540 inverts, so\n" +
          "P4.x = 0 energises the relay. Seven ULN channels for seven driven P4 bits -\n" +
          "P4.1, the one this firmware never sets, is the spare.");
        setPlateComment(c.getAddress(0x0003), getPlateComment(c.getAddress(0x0003)) +
          "\n\nThe inverting drivers are real silicon: the same 74HCT540 octal inverting\n" +
          "buffers that feed the relays also drive P1.4-P1.7, which is why the software\n" +
          "writes the COMPLEMENT of the bit it wants on the wire.\n" +
          "\n" +
          "The panel link is galvanically ISOLATED by SFH6106 optocouplers, and there are\n" +
          "exactly five of them (V100, V103, V104, V105, V106):\n" +
          "    bus A  SCL out, SDA out, SDA in   = 3   -> Bedienteil, has the keys\n" +
          "    bus B  SCL out, SDA out           = 2   -> Anzeige 1 / Anzeige 2\n" +
          "Bus B has no return path, which independently confirms that the second bus is\n" +
          "WRITE-ONLY: the Anzeige ports are display repeaters and cannot report keys.\n" +
          "\n" +
          "Because an optocoupler is unidirectional, SDA out and SDA in are SEPARATE\n" +
          "conductors on the cable. This is not bidirectional I2C on the wire.");
        setPlateComment(c.getAddress(0x18a0), getPlateComment(c.getAddress(0x18a0)) +
          "\n\nThree further optocouplers (V101, V102, V120, a different type from the\n" +
          "SFH6106s) isolate exactly three inputs - which matches the three terminal\n" +
          "pairs Licht, Muenz and Wasser, and therefore P1.2, P1.1 and P1.0.");
        println("done");
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgPowerModule extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        setPlateComment(c.getAddress(0x1c2d), getPlateComment(c.getAddress(0x1c2d)) +
          "\n\nThe complete heater power path, and where this code sits in it:\n" +
          "    P4.7 -> 74HCT540 -> ULN2003A -> K101 'Dampf' -> X101\n" +
          "         -> STB 135 C safety limiter -> Heizschuetz (contactor)\n" +
          "         -> L1/L2/L3 through the Leistungsmodul -> L1US/L2US/L3US\n" +
          "         -> Heizstaebe\n" +
          "The Leistungsmodul (Artikel-Nr. 136053) carries the heater current but has NO\n" +
          "connection to the microcontroller: it is three identical passive per-phase\n" +
          "sections (V201/V211, V202/V221, V203/V231), each an RC snubber plus a varistor,\n" +
          "for contact protection and EMI suppression. The same module is used across all\n" +
          "four models - 4500/6000/9000 with base board 136052, 18000 with 134233 - which\n" +
          "is itself evidence that it contains nothing model-specific or programmable.\n" +
          "So the firmware's entire influence over the heating is this one bit, P4.7,\n" +
          "time-proportional over a 10 s period, in series with a mechanical safety\n" +
          "limiter it cannot observe or override.");
        println("done");
    }
}

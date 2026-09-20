// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
public class DgBoardPhoto extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        String tm =
          "Terminal strip X111 on the Basisplatine Plus (Id-Nr. 136 052), read from the\n" +
          "board photo cache_26755988.jpg:\n" +
          "    1-2    Pumpe        fragrance dosing pump, 24 V~   -> P4.0\n" +
          "    3-6    Anzeige 1    4-wire auxiliary display port\n" +
          "    7-10   Anzeige 2    4-wire auxiliary display port\n" +
          "    11-18  Bedienteil   the 8-wire control panel cable\n" +
          "    19-20  Licht        EXTERNAL light changeover switch  -> P1.2\n" +
          "    21-22  Muenz        coin timer / external steam switch -> P1.1\n" +
          "    23-24  Wasser       water level                        -> P1.0\n" +
          "    25-26  Temperatur   the NTC\n" +
          "Mains outputs on the opposite edge, each with its own fuse and varistor:\n" +
          "    X101 Dampf F101, X102 Abluft F102, X103 Zuluft F103,\n" +
          "    X104 Licht F104, X105 Extern F105, plus an unpopulated F106 'Reserve'.";
        setPlateComment(c.getAddress(0x1e48), getPlateComment(c.getAddress(0x1e48)) + "\n\n" + tm);

        setPlateComment(c.getAddress(0x18a0), getPlateComment(c.getAddress(0x18a0)) == null
          ? "" : getPlateComment(c.getAddress(0x18a0)));
        setPlateComment(c.getAddress(0x18a0),
          "Input_Debounce_P1_0 -> In_P1_0_SafetyChain.\n" +
          "The board photo labels terminals 23-24 'Wasser', and Heater_Regulate is gated\n" +
          "by this flag alone with no start-up timer, which is why the manual's 'heater\n" +
          "comes on after about 10 minutes' is simply fill time.  P1.0 is the WATER LEVEL\n" +
          "input.");
        setPlateComment(c.getAddress(0x186c),
          "Input_Debounce_P1_1 -> IRAM[0x46], which gates Auto_EvaluateSchedule.\n" +
          "Terminals 21-22 on the board are labelled 'Muenz': the coin-timer / external\n" +
          "steam contact of manual section 12.6.");
        setPlateComment(c.getAddress(0x18b9),
          "Input_Edge_P1_2 -> In_ExtLightSwitchToggle, XORed into P4.3 by Out_P4_3_Light.\n" +
          "Terminals 19-20 on the board are labelled 'Licht'.  The system schematic calls\n" +
          "these 'externe Wechsel-Schalter', changeover switches, which is exactly why the\n" +
          "firmware XORs rather than ORs: panel key and wall switch act as a two-way pair.");
        setPlateComment(c.getAddress(0x1887),
          "Input_Debounce_P3_4 -> In_ServiceModeSelected, which switches Ui_Dispatch to\n" +
          "Service_MenuStateMachine and enables Out_DirectFromFlags.\n" +
          "The board carries a jumper S101 silkscreened 'Normal' / 'Service' beside the\n" +
          "terminal strip.  The firmware has exactly one service-mode input and the board\n" +
          "has exactly one such jumper.");

        setPlateComment(c.getAddress(0x0003), getPlateComment(c.getAddress(0x0003)) +
          "\n\nWhy two pins per line: the board has THREE display/panel connectors -\n" +
          "Bedienteil (8 terminals) plus Anzeige 1 and Anzeige 2 (4 terminals each,\n" +
          "enough for +, -, SCL, SDA).  The firmware drives two independent I2C buses\n" +
          "with identical traffic and shares one input line P1.3, so Anzeige 1/2 are\n" +
          "display repeaters that mirror whatever the main panel shows.");

        setPlateComment(e.getAddress(0x0790), getPlateComment(e.getAddress(0x0790)) +
          "\n\nThe NVRAM part is an ST M48T02-120PC1 TIMEKEEPER SRAM with integral lithium\n" +
          "battery, identified from the board photo - the register protocol had already\n" +
          "pointed at exactly this family.");
        println("done");
    }
}

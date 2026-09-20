// Fourth pass: the complete key map, the 4x3 programme LED matrix, fan run-on timers.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class DgKeys extends GhidraScript {
    private AddressSpace code;
    private int nf = 0, nc = 0;

    @Override
    public void run() throws Exception {
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        String[][] names = {
            {"068b","Key_Abluft_AndFanRunOn"},
            {"0728","Key_Licht_AndLightTimeout"},
            {"0790","Key_Duft"},
            {"0946","Key_TopLevelMenu"},
            {"0b4f","Clock_Edit"},
            {"0c7a","Setpoint_Edit"},
            {"0d54","Prog_EditOnTime"},
            {"0e83","Prog_EditOffTime"},
            {"0fb9","Prog_EditFragrance"},
            {"101d","Prog_DriveMatrixAndDispatch"},
            {"2764","Keil_SwitchDispatch16"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        plate(0x15b8,
          "Panel_ReadKeys_PCF8574 - scan the panel keyboard.\n" +
          "    read slave 0x21 -> 2 key bits (A & 0x03) -> IRAM[0x39]\n" +
          "    read slave 0x20 -> 8 key bits            -> IRAM[0x3A]\n" +
          "Both inverted on read, so a pressed key reads as 1.  A value is accepted\n" +
          "only after two identical scans and only if nothing NACKed.  IRAM[0x5B:0x5C]\n" +
          "counts how long the key stays down (auto-repeat / long press).\n" +
          "IRAM[0x39] bit 7 is set on the scan where the key state CHANGED, so the\n" +
          "firmware tests 0x39 == 0x80 for 'just pressed' and 0x00 for 'still held'.\n" +
          "\n" +
          "COMPLETE KEY MAP, all confirmed from the code:\n" +
          "  slave 0x20 bit 0  0x01  Temperatur   -> 0x0996 Setpoint_BeginEdit\n" +
          "  slave 0x20 bit 1  0x02  Uhrzeit      -> clock set; 0x0AD5 reads the RTC\n" +
          "  slave 0x20 bit 2  0x04  LEFT arrow   -> INCREASE (+5) / hours\n" +
          "  slave 0x20 bit 3  0x08  RIGHT arrow  -> DECREASE (-5) / minutes\n" +
          "  slave 0x20 bit 4  0x10  Licht        -> 0x078D  CPL flag 0x0A\n" +
          "  slave 0x20 bit 5  0x20  Duft         -> 0x0790 / 0x1008\n" +
          "  slave 0x20 bit 6  0x40  Abluft       -> 0x06A1  toggles flag 0x02 (P4.5)\n" +
          "  slave 0x20 bit 7  0x80  Raute '#'    -> confirm, and advances IRAM[0x2B]\n" +
          "  slave 0x21 bit 0  0x01  Automatik    -> 0x09B2, enters programming mode\n" +
          "  slave 0x21 bit 1  0x02  Hand         -> 0x067A tests IRAM[0x39] == 0x82\n" +
          "                                          (edge | bit1) and toggles flag 0x05\n" +
          "  combination       0x8C  '#' + both arrows, held ~80 scans = service reset\n" +
          "\n" +
          "Arrow direction is confirmed twice: Setpoint_Edit maps 0x04 to +5 and 0x08\n" +
          "to -5, and Clock_Edit maps 0x04 to hours and 0x08 to minutes - matching the\n" +
          "manual's 'linke Pfeil-Taste eine hoehere ... rechte eine niedrigere'.");

        plate(0x1501,
          "Panel_PackLeds - build the three LED bytes from the indicator flags.\n" +
          "\n" +
          "The programme indicators are a 4 x 3 LED MATRIX: columns 1..4 are the four\n" +
          "steam programmes, and the three rows are\n" +
          "    row 1  steam ON time\n" +
          "    row 2  steam OFF time\n" +
          "    row 3  fragrance for that programme\n" +
          "Rows 1 and 2 live in XDATA[0x20] (slave 0x22), row 3 in the upper nibble of\n" +
          "XDATA[0x21] (slave 0x21):\n" +
          "\n" +
          "                   prog1   prog2   prog3   prog4\n" +
          "    row 1  ON      0x20.0  0x20.1  0x20.2  0x20.3\n" +
          "    row 2  OFF     0x20.4  0x20.5  0x20.6  0x20.7\n" +
          "    row 3  Duft    0x21.4  0x21.5  0x21.6  0x21.7\n" +
          "\n" +
          "Both bytes are produced by indexing LedBitTable (a 1-of-N decoder):\n" +
          "    XDATA[0x20] = LedBitTable[IRAM[0x47]]\n" +
          "                  index 1..4 = row 1 prog 1..4\n" +
          "                  index 5..8 = row 2 prog 1..4   (see the ADD A,#4 at 0x1076)\n" +
          "    XDATA[0x21] = (LedBitTable[IRAM[0x48]] & 0x0F) << 4\n" +
          "                  index 1..4 = row 3 prog 1..4\n" +
          "    index 9 gives 0xFF, used by the service menu to light everything\n" +
          "\n" +
          "The remaining bits are the function LEDs:\n" +
          "    XDATA[0x21] bit 3 = flag 0x01  Hand / manual\n" +
          "    XDATA[0x21] bit 2 = flag 0x09  Automatik\n" +
          "    XDATA[0x21] bits 1:0 FORCED TO ZERO - they are the two key inputs\n" +
          "    XDATA[0x22] bit 0 = flag 0x07     bit 1 = flag 0x0F\n" +
          "    XDATA[0x22] bit 2 = flag 0x26 Licht   bit 3 = flag 0x0D Duft\n" +
          "    XDATA[0x22] bit 5 = flag 0x1F         bit 6 = flag 0x0C\n" +
          "All three bytes are inverted by Panel_WriteLeds_PCF8574; LEDs are active low.");

        plate(0x101d,
          "Prog_DriveMatrixAndDispatch - the programming mode, once per main-loop pass.\n" +
          "  XDATA[0x0010] = the programme being edited, 1..4\n" +
          "  XDATA[0x0011] = which parameter, and it selects the matrix ROW:\n" +
          "     1 -> ON time   : show prog[0:1], IRAM[0x47] = prog          (row 1)\n" +
          "                      Prog_EditOnTime, which then sets step = 0\n" +
          "     0 -> OFF time  : show prog[2:3], IRAM[0x47] = prog + 4      (row 2)\n" +
          "                      Prog_EditOffTime\n" +
          "     2 -> fragrance : show prog[4] as screen 9 ('P I') or 10 ('P 0'),\n" +
          "                      IRAM[0x48] = prog                          (row 3)\n" +
          "                      Prog_EditFragrance, which advances to the next\n" +
          "                      programme and sets step = 1\n" +
          "The '+ 4' at 0x1076 is what moves the OFF-time indicator into the upper\n" +
          "nibble of XDATA[0x20], i.e. into row 2 of the matrix.\n" +
          "At 0x10A6 both indices are cleared on alternate halves of the ~1 Hz flag\n" +
          "0x08, so the selected LED BLINKS - the manual's 'obere LED im Dampfprogramm\n" +
          "1 blinkt', then middle, then bottom.");

        plate(0x068b,
          "Key_Abluft_AndFanRunOn - the exhaust-fan key and its run-on timers.\n" +
          "At 0x06A1: IRAM[0x3A] == 0x40 with IRAM[0x39] == 0x80 (Abluft just pressed)\n" +
          "toggles flag 0x02, which drives P4.5.  P4.5 is therefore K102 Abluft.\n" +
          "The rest are two run-on counters, at the 25 ms main-loop rate:\n" +
          "    IRAM[0x12:0x13] up to 0x1C20 = 7200  -> 180 s  = 3 minutes\n" +
          "    IRAM[0x14:0x15] up to 0x5DC0 = 24000 -> 600 s  = 10 minutes\n" +
          "selected by flag 0x25 (steam enable): the short one runs while steam is on,\n" +
          "the long one after it stops, then the fan is switched off.");

        plate(0x0728,
          "Key_Licht_AndLightTimeout - the cabin-light key and its automatic timeout.\n" +
          "At 0x0783: IRAM[0x3A] == 0x10 with IRAM[0x39] == 0x80 (Licht just pressed)\n" +
          "does CPL flag 0x0A.  Flag 0x0A is XORed with the external light-switch\n" +
          "toggle (flag 0x23, from P1.2) to drive P4.3 = K104 Licht, which is why the\n" +
          "panel key and the wall switch behave as a two-way pair.\n" +
          "XDATA[0x0C:0x0D] and XDATA[0x0E:0x0F] time the light against steam demand\n" +
          "(flag 0x05) so it follows the steam programme.");

        plate(0x0946,
          "Key_TopLevelMenu - dispatch from the normal display, via Keil_SwitchDispatch16.\n" +
          "Table entries are {addr_hi, addr_lo, IRAM[0x39], IRAM[0x3A]}:\n" +
          "    0x3A = 0x01 -> 0x0996  Temperatur, begin setpoint edit\n" +
          "    0x3A = 0x02 -> 0x0987  Uhrzeit, begin clock set\n" +
          "    0x3A = 0x20 -> 0x09CF  Duft\n" +
          "    0x3A = 0x8C -> 0x09CB  service combination\n" +
          "    0x39 = 0x01 -> 0x09B2  Automatik, enter programming mode\n" +
          "    default     -> 0x09D2");

        plate(0x2764,
          "Keil_SwitchDispatch16 - 16-bit switch helper.  The table follows the LCALL\n" +
          "inline; each entry is FOUR bytes {addr_hi, addr_lo, B_value, A_value},\n" +
          "compared against B and A (here IRAM[0x39] and IRAM[0x3A]).  The list ends\n" +
          "with 00 00 followed by the two-byte default address.\n" +
          "Compare Keil_SwitchDispatch (0x273E), the 8-bit version with 3-byte entries.");

        println("functions renamed: " + nf + ", plate comments: " + nc);
    }

    private void renameFn(int off, String name) {
        try {
            Function f = getFunctionAt(code.getAddress(off));
            if (f == null) { println("no function at 0x" + Integer.toHexString(off)); return; }
            f.setName(name, SourceType.USER_DEFINED); nf++;
        } catch (Exception e) { println("rename 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void plate(int off, String text) {
        try { setPlateComment(code.getAddress(off), text); nc++; }
        catch (Exception e) { println("plate 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }
}

// Second annotation pass: panel I2C map, NVRAM/RTC map, regulator, UI, error codes.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class DgAnnotate extends GhidraScript {
    private AddressSpace code;
    private int nf = 0, nc = 0, nl = 0;

    @Override
    public void run() throws Exception {
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        String[][] names = {
            {"03b1","RTC_GetMinutesSinceMidnight"},
            {"043d","RTC_SetTimeOfDay"},
            {"0590","Auto_EvaluateSchedule"},
            {"0996","Setpoint_BeginEdit"},
            {"09d3","Panel_BuildIndicatorFlags"},
            {"10ce","NVRAM_LoadFactoryDefaults"},
            {"14cc","Panel_WriteDisplay_SAA1064"},
            {"156f","Panel_WriteLeds_PCF8574"},
            {"15b8","Panel_ReadKeys_PCF8574"},
            {"1c2d","Heater_Regulate"},
            {"1bab","Out_P4_6_SteamEnable"},
            {"1bdb","Out_P4_5_FromFlag02"},
            {"1be8","Out_P4_3_Light"},
            {"1bfa","Out_P4_0_FragrancePump"},
            {"1c20","Out_P4_2_FromFlag0b"},
            {"1d6a","Out_DirectFromFlags"},
            {"1dcf","Toggle_P3_1"},
            {"2119","Key_ToggleHelper"},
            {"236d","KeyAct_Steam"},
            {"2382","KeyAct_Flag02"},
            {"2393","KeyAct_Flag13"},
            {"23a4","KeyAct_Light"},
            {"23b5","KeyAct_Flag0b"},
            {"23c6","KeyAct_Fragrance"},
            {"23e6","Temp_AcquireAndLinearise"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        plate(0x23e6,
          "Temp_AcquireAndLinearise - NTC channel AN0, called once per pass.\n" +
          "Oversampling: XDATA[0x2F] counts passes; on each of the first 40 it adds\n" +
          "ADDAT to the 16-bit sum XDATA[0x2D:0x2E] (see 0x255D).  On pass 41:\n" +
          "    v = sum / 10                      (= 4x the mean of 40 samples)\n" +
          "Piecewise-linear NTC curve, all in 0.1 C:\n" +
          "    v <=  590 :  t = v*7/10   - 82\n" +
          "    v <=  700 :  t = v*4/5    - 139\n" +
          "    v <=  825 :  t = v*21/20  - 315\n" +
          "    v >=  826 :  t = v*14/10  - 603\n" +
          "then t is quantised to 0.5 C (t = 5*(t/5)) and INVERTED:\n" +
          "    XDATA[0x30:0x31] = 700 - t          (higher ADC = lower temperature)\n" +
          "Every pass: temperature = XDATA[0x30:0x31] + (signed char)XDATA[0x0A],\n" +
          "where XDATA[0x0A] is a calibration trim.\n" +
          "Plausibility window 1..700 (0.1 .. 70.0 C).  Outside it the routine sets\n" +
          "IRAM[0x51:0x52] = 0xFFFF and the error code IRAM[0x45] = 5  -> display F:05\n" +
          "(sensor open, shorted, or the wrong NTC type).  Back in range, error 5 is\n" +
          "cleared.  Finally DAPR = 0x06 starts the next conversion.\n" +
          "Result: IRAM[0x51] = high byte, IRAM[0x52] = low byte, unit 0.1 C.");

        plate(0x1c2d,
          "Heater_Regulate - time-proportional PI control of the heating contactor.\n" +
          "Runs only while flag 0x25 (P4.6 steam enable) AND flag 0x24 (debounced\n" +
          "P1.0 input) are both set; otherwise everything is forced off at 0x1D12.\n" +
          "  setpoint   IRAM[0x4D:0x4E]   0.1 C, loaded from NVRAM 0x07F0\n" +
          "  actual     IRAM[0x51:0x52]   0.1 C, from Temp_AcquireAndLinearise\n" +
          "  cycle ctr  IRAM[0x66:0x67]   counts main-loop passes, period 400\n" +
          "  integral   IRAM[0x6C:0x6D]   +-1 per period, clamped to 0..50\n" +
          "  on-time    IRAM[0x68:0x69]   8 * (setpoint + integral - actual)\n" +
          "P4.7 (the heater contactor, K101) is ON while cycle_ctr < on_time, and is\n" +
          "additionally blocked unless actual < setpoint + 50 (= setpoint + 5.0 C).\n" +
          "P4.4 is held ON for the whole time the loop is regulating.\n" +
          "From 0x1D1F, if XDATA[0x0006] != 0, P4.4 is instead driven by a latching\n" +
          "hysteresis around the setpoint (flags 0x2C / 0x2D).");

        plate(0x0590,
          "Auto_EvaluateSchedule - the four-programme 24 h timer.\n" +
          "  NVRAM 0x0790      1 = automatic mode active\n" +
          "  NVRAM 0x07A0+5n   programme n (n = 0..3), 5 bytes:\n" +
          "                      +0,+1  switch-on  time, minutes since midnight\n" +
          "                      +2,+3  switch-off time, minutes since midnight\n" +
          "                      +4     1 = with fragrance, 0 = without\n" +
          "  NVRAM 0x07F0:F1   setpoint, 0.1 C\n" +
          "Reads the clock via RTC_GetMinutesSinceMidnight and, if now falls inside a\n" +
          "programme, sets flag 0x05 (steam demand), loads the setpoint into\n" +
          "IRAM[0x4D:0x4E] and sets flag 0x1C from the fragrance byte.\n" +
          "If all four programmes are empty it sets IRAM[0x45] = 3 -> display F:03,\n" +
          "clears NVRAM 0x0790 (leaves automatic mode) and sets NVRAM 0x0791 = 1.\n" +
          "In manual mode (0x0790 != 1) it only loads the setpoint (0x0668).");

        plate(0x14cc,
          "Panel_WriteDisplay_SAA1064 - refresh the 4-digit LED display.\n" +
          "I2C write to slave 0x38 (SAA1064):\n" +
          "    0x00   instruction byte, select control register\n" +
          "    0x47   control: dynamic 4-digit mode, both digit pairs on, 12 mA\n" +
          "    XDATA[0x1C] XDATA[0x1D] XDATA[0x1E] XDATA[0x1F]   the 4 digits,\n" +
          "           already in segment form (bit 7 = decimal point / colon)");

        plate(0x156f,
          "Panel_WriteLeds_PCF8574 - refresh the panel indicator LEDs.\n" +
          "Four separate I2C transactions, each address + one byte:\n" +
          "    slave 0x20 <- 0xFF               (all pins released: it is key input)\n" +
          "    slave 0x22 <- NOT XDATA[0x20]    LED group 1  (active low)\n" +
          "    slave 0x21 <- NOT XDATA[0x21]    LED group 2 + 2 key inputs\n" +
          "    slave 0x23 <- NOT XDATA[0x22]    LED group 3");

        plate(0x15b8,
          "Panel_ReadKeys_PCF8574 - scan the panel keyboard.\n" +
          "    read slave 0x21 -> 2 key bits  (A & 0x03) -> IRAM[0x16]\n" +
          "    read slave 0x20 -> 8 key bits            -> IRAM[0x17]\n" +
          "Both are inverted on read, so a pressed key reads as 1.\n" +
          "A value is accepted only after two identical scans and only if no transfer\n" +
          "was NACKed (the ACK bit IRAM[0x5A] is accumulated into flag 0x30).\n" +
          "IRAM[0x5B:0x5C] counts how long the same key stays down - this is the\n" +
          "auto-repeat / long-press timer.\n" +
          "Result: IRAM[0x39] = keys from slave 0x21, plus bit 7 set on the scan where\n" +
          "the key state CHANGED;  IRAM[0x3A] = keys from slave 0x20.\n" +
          "Consumers therefore test  IRAM[0x39] == 0x80 for 'just pressed' and\n" +
          "IRAM[0x39] == 0x00 for 'still held'.  Bit 7 is cleared at the next scan.");

        plate(0x03b1,
          "RTC_GetMinutesSinceMidnight - external TimeKeeper NVRAM, M48T02 class.\n" +
          "Writes 0x40 (READ bit) to the control register at XDATA[0x07F8] to freeze\n" +
          "the clock registers, then reads BCD hours from 0x07FB and BCD minutes from\n" +
          "0x07FA and returns hours*60 + minutes in R4:R5.\n" +
          "NVRAM layout (2 KB at XDATA 0x0000..0x07FF, battery backed):\n" +
          "    0x07F8  control   bit7 WRITE, bit6 READ\n" +
          "    0x07F9  seconds   bit7 = ST (oscillator stop)\n" +
          "    0x07FA  minutes   0x07FB hours   0x07FC day\n" +
          "    0x07FD  date      0x07FE month   0x07FF year\n" +
          "This is the 'Eprom Time Keeper' shown on the wiring diagram, and the\n" +
          "reason programmed times survive a power cut (manual: at least 3 months).");

        plate(0x10ce,
          "NVRAM_LoadFactoryDefaults - rewrite the TimeKeeper contents.\n" +
          "    0x07A0 + 5n (n = 0..3)  programme n zeroed, fragrance byte = 1\n" +
          "    0x07F0:F1 = 0x01E0 = 480  ->  setpoint 48.0 C (the documented default)\n" +
          "    0x07C0:C1 = 0x0032 =  50  ->  fragrance dose 50 (documented default)\n" +
          "Then runs the M48T02 write sequence: control 0x80 (WRITE), clear the ST bit\n" +
          "in the seconds register to start the oscillator, zero the calendar, clear\n" +
          "control.  Spread over 120 passes via the counter IRAM[0x11].\n" +
          "This is what runs after error F:06, 'Programmierdaten verlorengegangen'.");

        plate(0x0996,
          "Setpoint_BeginEdit - copy NVRAM[0x07F0:F1] into the edit buffer\n" +
          "XDATA[0x0012:0x0013] and switch the UI to screen 3 (IRAM[0x58] = 3).");

        plate(0x0cae,
          "Setpoint edit - commit and clamp.  Edit buffer XDATA[0x0012:0x0013], 0.1 C.\n" +
          "  0x0CAE  confirm (# key): buffer -> NVRAM[0x07F0:F1], back to screen 1\n" +
          "  0x0CCE / 0x0CDE   + 5  (one 0.5 C step up, tap and auto-repeat)\n" +
          "  0x0CF3 / 0x0D03   - 5  (one 0.5 C step down)\n" +
          "  0x0D16  UPPER LIMIT: if value >= 0x0226 (550) it is forced to 0x0226,\n" +
          "          i.e. the firmware allows up to 55.0 C even though the manual\n" +
          "          documents 50 C as the maximum.\n" +
          "  0x0D2C  LOWER LIMIT: if value <  0x0064 (100) it is forced to 0x0064,\n" +
          "          i.e. 10.0 C.\n" +
          "To change the maximum, patch the two immediates at 0x0D1B/0x0D21 (the\n" +
          "comparison) and 0x0D25/0x0D29 (the clamped value) to the same new figure.");

        plate(0x1964,
          "Relay step sequence, indexed by XDATA[0x27:0x28].  Runs only while that\n" +
          "counter is below 10, and MAYBE_ControlLoop routes to it INSTEAD of the\n" +
          "normal control path while XDATA[0x25:0x26] is 0 or 1 - so it is a start-up\n" +
          "/ service sequence, not part of normal running.\n" +
          "Each step checks a pattern of P1.2/P1.1/P1.0 and energises one relay:\n" +
          "  1 -> P4.6   2 -> P4.5   3 -> P4.4   4 -> P4.3\n" +
          "  5 -> P4.2   6 -> P4.0   7 -> P4.7   8 -> all on\n" +
          "Confirm against the real board before relying on this reading.");

        plate(0x0003 + 0, "");  // no-op guard, keeps the array shape obvious
        setPlateComment(code.getAddress(0x2360),
          "Key action handlers (reached through the dispatcher's jump table).\n" +
          "Each calls Key_ToggleHelper and then sets an output-request flag and the\n" +
          "matching panel-LED flag:\n" +
          "   0x236D  flag 0x05 steam demand (+0x03), LED flag 0x01\n" +
          "   0x2382  flag 0x02                     , LED flag 0x1F\n" +
          "   0x2393  flag 0x13                     , LED flag 0x0F\n" +
          "   0x23A4  flag 0x0A light               , LED flag 0x26\n" +
          "   0x23B5  flag 0x0B                     , LED flag 0x0C\n" +
          "   0x23C6  flag 0x12 fragrance           , LED flag 0x0D");
        nc++;

        println("functions renamed: " + nf + ", plate comments: " + nc + ", labels: " + nl);
    }

    private void renameFn(int off, String name) {
        try {
            Function f = getFunctionAt(code.getAddress(off));
            if (f == null) { println("no function at 0x" + Integer.toHexString(off)); return; }
            f.setName(name, SourceType.USER_DEFINED);
            nf++;
        } catch (Exception e) { println("rename 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void plate(int off, String text) {
        if (text.isEmpty()) return;
        try { setPlateComment(code.getAddress(off), text); nc++; }
        catch (Exception e) { println("plate 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }
}

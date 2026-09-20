// Third pass: display renderers, LED packing, font tables, timebase.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class DgDisplay extends GhidraScript {
    private AddressSpace code;
    private int nf = 0, nc = 0, nl = 0;

    @Override
    public void run() throws Exception {
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        String[][] names = {
            {"0100","RTC_CheckValid_SetF06"},
            {"014f","Loop_WaitTickAndDivide"},
            {"125d","Disp_ShowDashes"},
            {"126c","Disp_RenderClock_HHMM"},
            {"12f6","Disp_RenderTemperature"},
            {"1358","Disp_RenderNibbles"},
            {"13c3","Disp_Render4Digit"},
            {"1449","Disp_Render4Digit_BlankLeading"},
            {"1501","Panel_PackLeds"},
            {"1658","Panel_Update"},
            {"2248","Service_MenuStateMachine"},
            {"273e","Keil_SwitchDispatch"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        // ---- data tables ----
        label(0x1745, "SevenSegFont");
        label(0x1755, "LedBitTable");
        label(0x175F, "UnknownTable_175F");
        try {
            clearListing(addr(0x1745), addr(0x175E));
            createData(addr(0x1745), new ArrayDataType(ByteDataType.dataType, 16, 1));
            createData(addr(0x1755), new ArrayDataType(ByteDataType.dataType, 10, 1));
        } catch (Exception e) { println("data typing: " + e.getMessage()); }

        setPlateComment(addr(0x1745),
          "SevenSegFont - 16 entries, index 0x0..0xF, bit0=a .. bit6=g, bit7 = decimal\n" +
          "point / colon.  3F 06 5B 4F 66 6D 7D 07 7F 6F = '0'..'9',\n" +
          "77 7C 39 5E 79 71 = 'A' 'b' 'C' 'd' 'E' 'F'.\n" +
          "0x1754 ('F', 0x71) is fetched on its own by the error screen.\n" +
          "Other glyphs built in-line elsewhere:\n" +
          "   0x40 '-'    0x63 degree sign    0x73 'P'    0x06 'I'    0x3E 'U'");
        nc++;

        setPlateComment(addr(0x1755),
          "LedBitTable - 1-of-N decoder, index 0..9 -> 00 01 02 04 08 10 20 40 80 FF.\n" +
          "Index 9 gives 0xFF and is used by the service menu to light everything.");
        nc++;

        setPlateComment(addr(0x175F),
          "Unreferenced data, 0x175F..0x178E.  No 'MOV DPTR,#imm' anywhere in the ROM\n" +
          "points here, so either it is reached through a computed pointer or it is\n" +
          "dead.  Read as ten 4-byte groups the values look like whole-display segment\n" +
          "frames (21 01 00 00 / 31 00 00 00 / 38 00 00 00 / 18 08 00 00 / ...), i.e.\n" +
          "possibly a chase animation across the four digits - NOT confirmed.");
        nc++;

        plate(0x1658,
          "Panel_Update - runs once per main-loop pass, called from 0x1FE8.\n" +
          "Switches on the screen number IRAM[0x5D] (0..11), fills the four SAA1064\n" +
          "digit bytes XDATA[0x1C..0x1F], then writes display, LEDs and key port:\n" +
          "    0  Disp_ShowDashes                 '-- --'\n" +
          "    1  Disp_RenderClock_HHMM           clock, steady colon\n" +
          "    2  Disp_RenderClock_HHMM           clock, colon blinks with flag 0x08\n" +
          "    3  Disp_RenderTemperature          'NN.N' + degree sign\n" +
          "    4  Disp_RenderTemperature          same, blinking (setpoint edit)\n" +
          "    5  Disp_RenderNibbles, then digit0 = '-', digit1 = 'F'  -> the F:xx\n" +
          "       fault display; blanked completely on the other half of the blink\n" +
          "    6  Disp_RenderNibbles\n" +
          "    7  Disp_RenderNibbles, digit0 = 'U', colon on digit1\n" +
          "    8  Disp_Render4Digit, colon on digits 0 and 1\n" +
          "    9  literal  00 73 00 06  = 'P' .. 'I'   fragrance ON for this programme\n" +
          "   10  literal  00 73 00 3F  = 'P' .. '0'   fragrance OFF for this programme\n" +
          "   11  Disp_Render4Digit_BlankLeading, blinking\n" +
          "At 0x172C, if flag 0x2A is set the DP bit is stripped from digits 0 and 1 -\n" +
          "that is how the colon is made to blink.  Flag 0x2A is loaded from the ~1 Hz\n" +
          "flag 0x08 by the screens that blink.\n" +
          "Finally: Panel_WriteDisplay_SAA1064, Panel_PackLeds, Panel_WriteLeds_PCF8574.");

        plate(0x126c,
          "Disp_RenderClock_HHMM - render IRAM[0x35:0x36] (minutes since midnight)\n" +
          "as HH:MM.  Successive division by 600, 60, 10, remainder; each digit is\n" +
          "looked up in SevenSegFont.  Digits 0 and 1 additionally get bit 7 set,\n" +
          "which lights the two colon LEDs.");

        plate(0x12f6,
          "Disp_RenderTemperature - render IRAM[0x35:0x36] (units of 0.1 C) as NN.N\n" +
          "followed by the degree sign.  Division by 100 then 10 then remainder;\n" +
          "digit 1 gets bit 7 set = the decimal point, and digit 3 is the literal\n" +
          "segment pattern 0x63 (a+b+f+g), the degree symbol.\n" +
          "So 48.0 C shows as '48.0' with the degree sign in the fourth position.");

        plate(0x1358,
          "Disp_RenderNibbles - render IRAM[0x35:0x36] as four nibbles through\n" +
          "SevenSegFont (so the value is treated as packed BCD / hex).\n" +
          "The fault screen calls this and then overwrites digits 0 and 1 with '-'\n" +
          "and 'F', leaving the low two nibbles visible - that is how F:03, F:05 and\n" +
          "F:06 reach the display, from the error code in IRAM[0x45].");

        plate(0x1501,
          "Panel_PackLeds - build the three LED bytes from the indicator flags.\n" +
          "  XDATA[0x20]  -> slave 0x22 : LedBitTable[IRAM[0x47]]\n" +
          "                  IRAM[0x47] = index of the running steam programme (1..4),\n" +
          "                  so bits 0..3 are the four programme LEDs\n" +
          "  XDATA[0x21]  -> slave 0x21 : LedBitTable[IRAM[0x48]] << 4\n" +
          "                  IRAM[0x48] = programme index when that programme runs\n" +
          "                  with fragrance, so bits 4..7 are the fragrance LEDs\n" +
          "                  bit 3 = flag 0x01  manual / Hand LED\n" +
          "                  bit 2 = flag 0x09  automatic-mode LED\n" +
          "                  bits 1:0 FORCED TO ZERO - they are the two key inputs\n" +
          "  XDATA[0x22]  -> slave 0x23 :\n" +
          "                  bit 0 = flag 0x07     bit 1 = flag 0x0F\n" +
          "                  bit 2 = flag 0x26 light      bit 3 = flag 0x0D fragrance\n" +
          "                  bit 5 = flag 0x1F            bit 6 = flag 0x0C\n" +
          "All three are inverted by Panel_WriteLeds_PCF8574; the LEDs are active low.");

        plate(0x0138,
          "Timer0_ISR - the only interrupt in the firmware.\n" +
          "Timer 0 runs in mode 2 with reload 0x05, so it overflows every 251 machine\n" +
          "cycles.  The ISR divides by 100 and sets flag 0x1D, giving a tick of\n" +
          "25100 machine cycles = 25.1 ms on a 12 MHz crystal.\n" +
          "(The crystal is inferred: the manual specifies a 5 second alternation\n" +
          "between temperature and clock, and that is exactly 200 ticks.)");

        plate(0x014f,
          "Loop_WaitTickAndDivide - last call in main(), and the system timebase.\n" +
          "It clears the tick flag 0x1D, advances three cascaded dividers, then BLOCKS\n" +
          "at 0x0194 until the Timer 0 ISR sets 0x1D again.  So the whole main loop\n" +
          "runs at a fixed 25 ms per pass.\n" +
          "   IRAM[0x2A] /4   -> flag 0x1B, about 100 ms : key auto-repeat phase\n" +
          "                                               (tap versus press-and-hold)\n" +
          "   IRAM[0x28] /10  -> flag 0x08, about 1 s    : the blink clock, also\n" +
          "                                               mirrored on pin P3.5\n" +
          "   IRAM[0x29] /10  -> flag 0x1A, about 10 s   : 5 s high / 5 s low, the\n" +
          "                                               temperature <-> clock swap\n" +
          "Consequences elsewhere:\n" +
          "   heater PWM period 400 passes            = 10 s\n" +
          "   temperature recomputed every 41 passes  = about 1 s\n" +
          "   watchdog refresh and the P5.4 monoflop toggle every 25 ms");

        plate(0x0100,
          "RTC_CheckValid_SetF06 - tail of the TimeKeeper plausibility check.\n" +
          "On failure: NVRAM[0x0790] = 0 (leave automatic mode), NVRAM[0x0791] = 1,\n" +
          "XDATA[0x0007] = 0xFF, UI state IRAM[0x58] = 7 and the error code\n" +
          "IRAM[0x45] = 6  ->  display F:06, 'Programmierdaten verlorengegangen'.\n" +
          "On success: IRAM[0x58] = 1 and XDATA[0x0007] = 1.");

        plate(0x2248,
          "Service_MenuStateMachine - switch on the service-menu index IRAM[0x2B]\n" +
          "via Keil_SwitchDispatch.  Entries are {addr_hi, addr_lo, case_value} and\n" +
          "the table ends with 00 00 followed by the default address.\n" +
          "  0x00 -> 0x22AE    0x01 -> 0x22F5    0x02 -> 0x2304   0x03 -> 0x2313\n" +
          "  0x04 -> 0x2322    0x09 -> 0x2326\n" +
          "  0x5B -> 0x236D KeyAct_Steam       0x5C -> 0x2382 KeyAct_Flag02\n" +
          "  0x5D -> 0x2393 KeyAct_Flag13      0x5E -> 0x23A4 KeyAct_Light\n" +
          "  0x5F -> 0x23B5 KeyAct_Flag0B      0x60 -> 0x23C6 KeyAct_Fragrance\n" +
          "  default -> 0x23D6 (RET)\n" +
          "States 0x5B..0x60 are six consecutive steps that each drive one relay, and\n" +
          "the '#' key (code 0x80 on slave 0x20) advances IRAM[0x2B] at 0x22C1.  So\n" +
          "this is a step-through relay exerciser.  Index > 0x60 resets it to 0.\n" +
          "The key combination 0x8C (# together with the two keys 0x04 and 0x08) held\n" +
          "for about 80 scans reaches 0x22D1, which clears XDATA[0x05], XDATA[0x06]\n" +
          "and XDATA[0x0A] - note that XDATA[0x0A] is the temperature calibration\n" +
          "trim - and sets XDATA[0x08] = 0x0F.");

        println("functions renamed: " + nf + ", plates: " + nc + ", labels: " + nl);
    }

    private Address addr(int off) { return code.getAddress(off); }

    private void renameFn(int off, String name) {
        try {
            Function f = getFunctionAt(addr(off));
            if (f == null) { println("no function at 0x" + Integer.toHexString(off)); return; }
            f.setName(name, SourceType.USER_DEFINED);
            nf++;
        } catch (Exception e) { println("rename 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void label(int off, String name) {
        try { currentProgram.getSymbolTable().createLabel(addr(off), name, SourceType.USER_DEFINED); nl++; }
        catch (Exception e) { println("label 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void plate(int off, String text) {
        try { setPlateComment(addr(off), text); nc++; }
        catch (Exception e) { println("plate 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }
}

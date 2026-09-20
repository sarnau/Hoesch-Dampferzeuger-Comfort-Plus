// Final pass: name every remaining real function, label handler blocks,
// remove the functions Ghidra invented inside Keil switch tables.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class DgFinish extends GhidraScript {
    private AddressSpace code;
    private int nf = 0, nc = 0, nl = 0, nd = 0, nn = 0;

    @Override
    public void run() throws Exception {
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        // ---- functions Ghidra invented inside Keil switch tables or mid-block ----
        // 0x096F..0x0986 and 0x07BC..0x07D3 are verified 4-byte switch tables;
        // 0x03AF lies in the C51 init table; 0x0874 and 0x0D90 are mid-block.
        int[] bogus = {0x03af, 0x07bf, 0x07c4, 0x0874, 0x0974, 0x0979, 0x0d90};
        for (int a : bogus) {
            Function f = getFunctionAt(code.getAddress(a));
            if (f != null) { removeFunction(f); nd++; }
            else println("no function to remove at 0x" + Integer.toHexString(a));
        }

        // ---- real function the table decode revealed ----
        createFn(0x0987, "Key_Uhrzeit_BeginEdit");

        String[][] names = {
            // Keil C51 runtime
            {"263e","Keil_LoadViaGenericPtr"},
            {"2659","Keil_AddToViaGenericPtr"},
            {"267d","Keil_Mul16"},
            {"2691","Keil_UDiv16"},
            {"26e6","Keil_SDiv16"},
            {"271c","Keil_Add8To16AtDptr"},
            {"2732","Keil_Store32Xdata"},
            // UI
            {"04ee","Key_FastRepeatTick"},
            {"0515","Key_Automatik_ShortPress"},
            {"07b2","Fragrance_AmountEdit"},
            {"07fc","Fragrance_Plus1"},
            {"0821","Fragrance_Minus1"},
            {"0844","Fragrance_ClampAndShow"},
            {"09b2","Key_Automatik_EnterProgramming"},
            {"09cf","Key_Duft_BeginAmountEdit"},
            {"0b87","Clock_Save"},
            {"0b9d","Clock_PlusHour"},
            {"0bc7","Clock_PlusMinute"},
            {"0c4c","Clock_WrapAndShow"},
            {"10b1","Error_DisplayAndAck"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        // ---- handler blocks that are jump-table targets, not functions ----
        String[][] labels = {
            {"07d4","Fragrance_AutoSaveAfter5s"},
            {"080c","Fragrance_Plus5_Repeat"},
            {"0831","Fragrance_Minus5_Repeat"},
            {"0bae","Clock_PlusHour_Repeat"},
            {"0c08","Clock_PlusMinute_Repeat"},
            {"0d91","ProgOnTime_PlusHour"},
            {"0da1","ProgOnTime_PlusHour_Repeat"},
            {"096f","TBL_Key_TopLevelMenu"},
            {"07bc","TBL_Fragrance_AmountEdit"},
            {"0b57","TBL_Clock_Edit"},
            {"0c82","TBL_Setpoint_Edit"},
            {"0d5c","TBL_Prog_EditOnTime"},
            {"0e8b","TBL_Prog_EditOffTime"},
            {"0fc1","TBL_Prog_EditFragrance"},
            {"2127","TBL_Key_ToggleHelper"},
            {"2188","TBL_Service_EditByteParam"},
            {"21fc","TBL_Service_EditTempTrim"},
            {"2286","TBL_Service_MenuStateMachine"},
        };
        for (String[] l : labels) label(Integer.parseInt(l[0], 16), l[1]);

        // ---- plate comments ----
        plate(0x04ee,
          "Key_FastRepeatTick - the 'Schnellvorlauf' gate.\n" +
          "Returns CY = 1 at most once every 10 main-loop passes (250 ms), and only\n" +
          "once the key-hold counter IRAM[0x5B:0x5C] has reached 0x28 = 40 scans = 1 s.\n" +
          "Editors call it on the 'key still held' table entry, so a tap moves one\n" +
          "step and holding runs at 4 steps per second after a 1 s delay.");

        plate(0x0515,
          "Key_Automatik_ShortPress - a TAP of the Automatik key toggles automatic mode.\n" +
          "Counts how long the key is down in IRAM[0x09:0x0A]; on release, if the count\n" +
          "was below 0x50 = 80 passes = 2 s, it flips NVRAM[0x0790]:\n" +
          "    1 -> 0 and NVRAM[0x0791] = 1, also clearing flags 0x05 and 0x02\n" +
          "    0 -> 1 and NVRAM[0x0791] = 0, but only while flag 0x05 is clear\n" +
          "A press longer than 2 s falls through to Key_TopLevelMenu instead, which\n" +
          "enters programming mode - exactly the manual's 'antippen' versus\n" +
          "'dauerdruecken' distinction.");

        plate(0x07b2,
          "Fragrance_AmountEdit - UI state 5, the 'Duftstoffmenge' 1..99 setting.\n" +
          "Edit buffer XDATA[0x1A:0x1B].  Note the stored value is the COMPLEMENT of\n" +
          "the displayed dose: Fragrance_ClampAndShow displays 100 - value, so the\n" +
          "left arrow, which subtracts, raises the number the user sees.  That matches\n" +
          "the manual ('linke Pfeil-Taste eine hoehere Foerdermenge').\n" +
          "    left  0x04 : -1  (tap)   / -5 with Key_FastRepeatTick\n" +
          "    right 0x08 : +1  (tap)   / +5 with Key_FastRepeatTick\n" +
          "    no key     : after 0xC8 = 200 passes = 5 s the buffer is written to\n" +
          "                 NVRAM[0x07C0:C1] and the UI returns to state 1.  There is\n" +
          "                 deliberately no '#' confirmation, as the manual says.\n" +
          "Shown on screen 11 (blinking, leading zero blanked).");

        plate(0x0844,
          "Fragrance_ClampAndShow - clamp and render the fragrance dose.\n" +
          "Adds 10, clamps to 0x0B..0x6D (11..109), subtracts 10 again, so the stored\n" +
          "value is held to 1..99.  Then displays 100 - value on screen 11.");

        plate(0x0987,
          "Key_Uhrzeit_BeginEdit - reads the clock with RTC_GetMinutesSinceMidnight,\n" +
          "copies it into the edit buffer XDATA[0x14:0x15] and switches to UI state 2\n" +
          "(Clock_Edit).  Ghidra had disassembled the preceding 24-byte switch table\n" +
          "as code, which hid this function; the table runs 0x096F..0x0986.");

        plate(0x0c4c,
          "Clock_WrapAndShow - common tail of the clock editor.\n" +
          "Wraps XDATA[0x14:0x15] at 0x05A0 = 1440 minutes (24 h) by subtracting 1440,\n" +
          "then shows it on screen 2 (clock with the colon blinking) and drives LED\n" +
          "flag 0x0F from the ~1 Hz flag 0x08.\n" +
          "The left arrow adds 60 minutes; the right arrow adds 1 minute but compares\n" +
          "the hour before and after and subtracts 60 if it rolled over, so minutes\n" +
          "wrap 59 -> 00 within the same hour.");

        plate(0x10b1,
          "Error_DisplayAndAck - UI state 0xFF, the fault screen.\n" +
          "Puts the error code IRAM[0x45] into the display value and selects screen 5,\n" +
          "which renders it as 'F' plus two digits.  A press of '#' (0x3A == 0x80 with\n" +
          "the 0x39 edge bit) clears IRAM[0x45] and returns to UI state 1.");

        plate(0x263e,
          "Keil C51 runtime helpers, 0x263E..0x273D - compiler library, not app code.\n" +
          "  0x263E  load a byte through a generic pointer R3:R2:R1\n" +
          "          R3 = memory type: 2 = XDATA, 3/4 = IDATA, 5 = CODE, else PDATA\n" +
          "  0x2659  ADD A to the byte at that pointer and store it back - this is\n" +
          "          what makes Service_EditByteParam's 'store 1 / store 0xFF' an\n" +
          "          increment and a decrement\n" +
          "  0x267D  unsigned 16x16 multiply,  R6:R7 = R6:R7 * R4:R5\n" +
          "  0x2691  unsigned 16/16 divide,    R6:R7 = quotient, R4:R5 = remainder\n" +
          "  0x26E6  signed wrapper around 0x2691, using F0 and ACC.7 for the signs\n" +
          "  0x271C  add B to the big-endian 16-bit value at DPTR\n" +
          "  0x2732  store R4,R5,R6,R7 to XDATA at DPTR\n" +
          "  0x273E  8-bit switch dispatch,  3-byte entries {hi, lo, case}\n" +
          "  0x2764  16-bit switch dispatch, 4-byte entries {hi, lo, B, A}");

        // count what is left
        for (Function f : currentProgram.getFunctionManager().getFunctions(true))
            if (f.getName().startsWith("FUN_")) { nn++; println("still unnamed: " + f.getName()); }

        println("renamed " + nf + ", labels " + nl + ", plates " + nc +
                ", removed " + nd + " table artefacts, remaining FUN_* = " + nn);
    }

    private void renameFn(int off, String name) {
        try {
            Function f = getFunctionAt(code.getAddress(off));
            if (f == null) { println("no function at 0x" + Integer.toHexString(off)); return; }
            f.setName(name, SourceType.USER_DEFINED); nf++;
        } catch (Exception e) { println("rename 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void createFn(int off, String name) {
        try {
            Address a = code.getAddress(off);
            if (getFunctionAt(a) == null && createFunction(a, name) == null)
                println("createFunction failed at 0x" + Integer.toHexString(off));
            else nf++;
        } catch (Exception e) { println("createFn 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void label(int off, String name) {
        try { currentProgram.getSymbolTable().createLabel(code.getAddress(off), name, SourceType.USER_DEFINED); nl++; }
        catch (Exception e) { println("label 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void plate(int off, String text) {
        try { setPlateComment(code.getAddress(off), text); nc++; }
        catch (Exception e) { println("plate 0x" + Integer.toHexString(off) + ": " + e.getMessage()); }
    }
}

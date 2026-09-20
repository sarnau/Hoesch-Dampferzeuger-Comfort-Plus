// Fifth pass: the P5 EEPROM bus, the service menu, UI state machine, NVRAM validation,
// the P3.1->P3.0 loopback test mode.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class DgStatic extends GhidraScript {
    private AddressSpace code;
    private int nf = 0, nc = 0;

    @Override
    public void run() throws Exception {
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        String[][] names = {
            {"0027","NVRAM_ValidateAll"},
            {"089b","FragrancePump_DoseTimer"},
            {"092a","Option_HashKeyTogglesP4_2"},
            {"11f0","Ui_Dispatch"},
            {"18ee","TestMode_LoopbackDetect"},
            {"1fef","Eep_SetSCL"},
            {"1ffa","Eep_SetSDA"},
            {"2005","Eep_ReadSDA"},
            {"2011","Eep_ReadByte"},
            {"204a","Eep_WriteBit"},
            {"205c","Eep_WriteByte_GetAck"},
            {"2093","Eep_Start_SendAddr"},
            {"20ac","Eep_Stop"},
            {"20c1","Eep_WriteByteAt"},
            {"20da","Eep_LoadServiceParams"},
            {"217a","Service_EditByteParam"},
            {"21f4","Service_EditTempTrim"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        plate(0x1fef,
          "SECOND I2C BUS - on Port 5, entirely separate from the panel bus on Port 1.\n" +
          "    P5.6 = SCL   (Eep_SetSCL, 0x1FEF)\n" +
          "    P5.5 = SDA   (Eep_SetSDA 0x1FFA writes, Eep_ReadSDA 0x2005 reads back)\n" +
          "Unlike the panel bus these are driven DIRECTLY, not through inverting buffers:\n" +
          "the pin follows bit 0x32 rather than its complement.\n" +
          "The only slave is at address 0x50 - a 24Cxx serial EEPROM.\n" +
          "Note this is separate again from the M48T02 TimeKeeper, which sits on the\n" +
          "external memory bus and is reached with MOVX.");

        plate(0x20da,
          "Eep_LoadServiceParams - called once from main() at start-up.\n" +
          "Sets the EEPROM word address to 1, then reads four bytes:\n" +
          "    EEPROM[1] -> XDATA[0x08]   fragrance pump dose time, 0..30\n" +
          "    EEPROM[2] -> XDATA[0x05]   0/1, enables the '#' key to toggle P4.2\n" +
          "    EEPROM[3] -> XDATA[0x06]   0/1, enables hysteresis mode for P4.4\n" +
          "    EEPROM[4] -> XDATA[0x0A]   temperature calibration trim, signed 0.1 C\n" +
          "These are the four values the service menu edits, and the service-menu index\n" +
          "IRAM[0x2B] doubles as the EEPROM word address when a value is saved.");

        plate(0x21f4,
          "Service_EditTempTrim - service menu item 4, the temperature calibration.\n" +
          "Edits XDATA[0x0A], which Temp_AcquireAndLinearise adds to every reading.\n" +
          "    left arrow  (0x04) : += 5, clamped to +100  = +10.0 C\n" +
          "    right arrow (0x08) : -= 5, clamped to -100  = -10.0 C\n" +
          "    '#'         (0x80) : Eep_WriteByteAt(IRAM[0x2B], XDATA[0x0A]) then\n" +
          "                         IRAM[0x2B] = 9\n" +
          "The live measured temperature IRAM[0x51:0x52] is shown on screen 4 while\n" +
          "editing, so the trim can be set against a reference thermometer.");

        plate(0x217a,
          "Service_EditByteParam - generic +/- editor for service menu items 1..3.\n" +
          "The caller passes a Keil generic pointer in R3:R2:R1 (memtype 2 = XDATA),\n" +
          "an upper limit in IRAM[0x78] and a lower limit in R5:\n" +
          "    item 1  ptr XDATA[0x08], max 0x1E = 30\n" +
          "    item 2  ptr XDATA[0x05], max 1\n" +
          "    item 3  ptr XDATA[0x06], max 1\n" +
          "left arrow adds 1 while below the maximum, right arrow subtracts 1 while\n" +
          "above the minimum, '#' writes the byte to EEPROM at address IRAM[0x2B] and\n" +
          "advances to the next item.  The value is shown as IRAM[0x2B]*100 + value\n" +
          "on screen 8, i.e. 'item number' then 'value'.");

        plate(0x11f0,
          "Ui_Dispatch - the whole user interface, once per main-loop pass.\n" +
          "\n" +
          "FIRST LINE: if flag 0x17 is set - that is, debounced P3.4 is LOW - control\n" +
          "goes to Service_MenuStateMachine instead of the normal UI.  P3.4 is\n" +
          "therefore the Normal / Service selection on the panel cable (wire 13, green,\n" +
          "labelled 'Service' on the wiring diagram).  The same flag gates\n" +
          "Out_DirectFromFlags, which drives each relay straight from its key flag.\n" +
          "\n" +
          "Otherwise it switches on the UI state IRAM[0x58] (valid 1..7, plus 0xFF):\n" +
          "    1    normal display - runs the whole handler chain:\n" +
          "         0x0515, Auto_EvaluateSchedule, Key_Abluft_AndFanRunOn,\n" +
          "         Key_Licht_AndLightTimeout, FragrancePump_DoseTimer,\n" +
          "         Option_HashKeyTogglesP4_2, Key_TopLevelMenu,\n" +
          "         Panel_BuildIndicatorFlags\n" +
          "    2    Clock_Edit            (set by the Uhrzeit key)\n" +
          "    3    Setpoint_Edit         (set by Setpoint_BeginEdit, Temperatur key)\n" +
          "    4    Prog_DriveMatrixAndDispatch  (set by the Automatik key)\n" +
          "    5    0x07B2\n" +
          "    6    Key_Duft              (set by the Duft key)\n" +
          "    7    NVRAM_LoadFactoryDefaults  (set on error F:06, and by the 0x8C combo)\n" +
          "    0xFF 0x10B1               (set on error F:03)");

        plate(0x0027,
          "NVRAM_ValidateAll - start-up plausibility check of the TimeKeeper contents.\n" +
          "Accumulates every test into flag 0x30 and falls straight through into\n" +
          "RTC_CheckValid_SetF06 at 0x0100, which raises F:06 if anything failed.\n" +
          "Tests:\n" +
          "  - NVRAM[0x0790] and NVRAM[0x0791] must be a valid pair (1,0) or (0,1)\n" +
          "  - the setpoint NVRAM[0x07F0:F1] must be 100..700, i.e. 10.0 .. 70.0 C\n" +
          "    NOTE this is WIDER than the editor's clamp of 10.0 .. 55.0 C\n" +
          "  - the four programmes at 0x07A0 must be in non-overlapping ascending\n" +
          "    order: each programme's on-time >= the previous programme's off-time\n" +
          "On failure the UI state becomes 7 -> NVRAM_LoadFactoryDefaults.");

        plate(0x18ee,
          "TestMode_LoopbackDetect - entry to the production relay test.\n" +
          "MAYBE_ControlLoop calls Toggle_P3_1 (0x1DCF, 'CPL P3.1') on every pass and\n" +
          "then this routine samples P3.0.  If P3.0 follows P3.1 - i.e. the two pins\n" +
          "are strapped together on a test connector - the two counters advance in\n" +
          "step:\n" +
          "    XDATA[0x2B:0x2C]  counts passes where both pins read high\n" +
          "    XDATA[0x23:0x24]  counts passes where both pins read low\n" +
          "After 4 of each it sets XDATA[0x25:0x26] = 0x0001, and MAYBE_ControlLoop\n" +
          "then routes to 0x1964 INSTEAD of the normal control chain.  Eight high\n" +
          "samples with no matching low samples resets everything.\n" +
          "So 0x1964 is reached only with a P3.1 -> P3.0 loopback fitted, which\n" +
          "confirms it as a factory test rather than anything that runs in service.");

        plate(0x1964,
          "Relay step test.  Reached only from MAYBE_ControlLoop when\n" +
          "XDATA[0x25:0x26] == 1, which TestMode_LoopbackDetect sets when P3.1 is\n" +
          "strapped to P3.0.  Indexed by XDATA[0x27:0x28], it walks ten steps; each\n" +
          "checks a pattern of P1.2/P1.1/P1.0 and energises one relay:\n" +
          "  1 -> P4.6   2 -> P4.5   3 -> P4.4   4 -> P4.3\n" +
          "  5 -> P4.2   6 -> P4.0   7 -> P4.7   8 -> all on");

        plate(0x089b,
          "FragrancePump_DoseTimer - drives flag 0x12, which is P4.0, the fragrance\n" +
          "dosing pump.  A 16-bit counter IRAM[0x0B:0x0C] runs while the pump should\n" +
          "be on: flag 0x12 is set while counter < XDATA[0x08], the service parameter\n" +
          "loaded from EEPROM byte 1 (0..30).  Separate from the user-facing dose\n" +
          "setting of 1..99 held in NVRAM[0x07C0].");

        plate(0x092a,
          "Option_HashKeyTogglesP4_2 - optional extra output.\n" +
          "If the service parameter XDATA[0x05] (EEPROM byte 2) is 1, then from the\n" +
          "normal display (IRAM[0x58] == 1) a press of '#' toggles flag 0x0B, which is\n" +
          "the only normal-mode driver of P4.2.  If the parameter is 0, flag 0x0B is\n" +
          "held clear and P4.2 never switches.\n" +
          "This is what P4.2 is for: a relay enabled by a service option and operated\n" +
          "with the '#' key.  Whether the physical relay is K103 Zuluft or K105 Extern\n" +
          "still needs one measurement.");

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

// Name the XDATA variables and clean up a stray label.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class DgXdata extends GhidraScript {
    private int n = 0;

    @Override
    public void run() throws Exception {
        SymbolTable st = currentProgram.getSymbolTable();

        // remove the stray probe label wherever it landed
        for (Symbol s : st.getAllSymbols(false))
            if ("zz_test".equals(s.getName())) { println("removing zz_test at " + s.getAddress()); s.delete(); }

        AddressSpace ext = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        if (ext == null) { println("no EXTMEM space"); return; }

        String[][] x = {
            {"0000","Relay_Shadow"},            // 1 = relay off
            {"0005","Opt_HashTogglesP4_2"},     // EEPROM byte 2
            {"0006","Opt_P4_4_Hysteresis"},     // EEPROM byte 3
            {"0007","Nvram_ValidFlag"},
            {"0008","Opt_PumpDoseTime"},        // EEPROM byte 1
            {"0009","Relay_ShadowInv"},
            {"000a","TempCalTrim"},             // EEPROM byte 4, signed 0.1 C
            {"000c","Light_TimerA_Hi"}, {"000d","Light_TimerA_Lo"},
            {"000e","Light_TimerB_Hi"}, {"000f","Light_TimerB_Lo"},
            {"0010","Prog_EditIndex"},          // 1..4
            {"0011","Prog_EditStep"},           // 1 = on-time, 0 = off-time, 2 = fragrance
            {"0012","Setpoint_EditBuf_Hi"}, {"0013","Setpoint_EditBuf_Lo"},
            {"0014","Clock_EditBuf_Hi"},    {"0015","Clock_EditBuf_Lo"},
            {"0016","Fragrance_Amount_Hi"}, {"0017","Fragrance_Amount_Lo"},
            {"0018","Prog_Scratch_Hi"},     {"0019","Prog_Scratch_Lo"},
            {"001a","Fragrance_EditBuf_Hi"},{"001b","Fragrance_EditBuf_Lo"},
            {"001c","Disp_Digit0"}, {"001d","Disp_Digit1"},
            {"001e","Disp_Digit2"}, {"001f","Disp_Digit3"},
            {"0020","LedByte_Slave22"},
            {"0021","LedByte_Slave21"},
            {"0022","LedByte_Slave23"},
            {"0023","Loopback_LowCount_Hi"},  {"0024","Loopback_LowCount_Lo"},
            {"0025","RunMode_Hi"},            {"0026","RunMode_Lo"},   // 1 = factory test
            {"0027","FactoryTest_Step_Hi"},   {"0028","FactoryTest_Step_Lo"},
            {"002b","Loopback_HighCount_Hi"}, {"002c","Loopback_HighCount_Lo"},
            {"002d","Adc_Accum_Hi"},          {"002e","Adc_Accum_Lo"},
            {"002f","Adc_SampleCount"},
            {"0030","Temp_Linearised_Hi"},    {"0031","Temp_Linearised_Lo"},
            {"0034","Temp_PrevAsLong"},
            // the battery-backed TimeKeeper area, reached only through the Ptr_* pairs
            {"0790","Nvram_AutoModeFlag"},
            {"0791","Nvram_AutoModeFlagInv"},
            {"07a0","Nvram_Prog1"}, {"07a5","Nvram_Prog2"},
            {"07aa","Nvram_Prog3"}, {"07af","Nvram_Prog4"},
            {"07c0","Nvram_FragranceAmount"},
            {"07f0","Nvram_Setpoint"},
            {"07f8","Rtc_Control"}, {"07f9","Rtc_Seconds"}, {"07fa","Rtc_Minutes"},
            {"07fb","Rtc_Hours"},   {"07fc","Rtc_Day"},     {"07fd","Rtc_Date"},
            {"07fe","Rtc_Month"},   {"07ff","Rtc_Year"},
        };
        for (String[] e : x) n += put(ext, Integer.parseInt(e[0], 16), e[1]);

        // IRAM bytes the init table revealed that were still unnamed
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        String[][] iv = {
            {"30","Temp_Scratch_Hi"}, {"31","Temp_Scratch_Lo"},
        };
        for (String[] e : iv) n += put(im, Integer.parseInt(e[0], 16), e[1]);

        println("named " + n + " data symbols");
    }

    private int put(AddressSpace sp, int off, String nm) {
        try {
            Address a = sp.getAddress(off);
            SymbolTable st = currentProgram.getSymbolTable();
            Symbol[] s = st.getSymbols(a);
            if (s != null && s.length > 0) s[0].setName(nm, SourceType.USER_DEFINED);
            else st.createLabel(a, nm, SourceType.USER_DEFINED);
            return 1;
        } catch (Exception e) {
            println("FAILED " + sp.getName() + ":" + Integer.toHexString(off) + " -> " + nm + " : " + e.getMessage());
            return 0;
        }
    }
}

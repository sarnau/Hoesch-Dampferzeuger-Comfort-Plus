// Name the global bit flags and IRAM byte variables.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class DgVars extends GhidraScript {
    private AddressSpace bits, intmem;
    private int nb = 0, ni = 0;

    @Override
    public void run() throws Exception {
        bits   = currentProgram.getAddressFactory().getAddressSpace("BITS");
        intmem = currentProgram.getAddressFactory().getAddressSpace("INTMEM");

        // ---------- bit-addressable flags, BITS 0x00..0x37 = IRAM 0x20..0x26 ----------
        // Relay request pairs: the pin is driven ON only when On==1 && Off==0.
        String[][] bf = {
            {"00","Req_P4_2_Option_On"},   {"19","Req_P4_2_Option_Off"},
            {"21","Req_P4_1_Unused_On"},   {"10","Req_P4_1_Unused_Off"},
            {"27","Req_P4_3_Light_On"},    {"18","Req_P4_3_Light_Off"},
            {"04","Req_P4_4_On"},          {"1e","Req_P4_4_Off"},
            {"22","Req_P4_5_Abluft_On"},   {"11","Req_P4_5_Abluft_Off"},
            {"25","Req_P4_6_Steam_On"},    {"14","Req_P4_6_Steam_Off"},
            {"06","Req_P4_7_Heater_On"},   {"20","Req_P4_7_Heater_Off"},
            {"0e","Req_P4_0_Pump_On"},     {"28","Req_P4_0_Pump_Off"},
            // what the UI asks for, before Outputs_UpdateP4 turns it into a pin
            {"05","SteamDemand"},
            {"02","Want_Abluft"},
            {"0a","Want_Light_Panel"},
            {"0b","Want_OptionRelay"},
            {"12","Want_FragrancePump"},
            {"03","Want_Heater_ServiceMode"},
            {"13","Want_P4_4_ServiceMode"},
            {"1c","Prog_FragranceEnabled"},
            // the eight panel LEDs, one per non-arrow key
            {"01","Led_Hand"},
            {"07","Led_Temperatur"},
            {"09","Led_Automatik"},
            {"0c","Led_Raute"},
            {"0d","Led_Duft"},
            {"0f","Led_Uhrzeit"},
            {"1f","Led_Abluft"},
            {"26","Led_Licht"},
            // inputs
            {"15","In_P3_0_Loopback"},
            {"17","In_ServiceModeSelected"},
            {"23","In_ExtLightSwitchToggle"},
            {"24","In_P1_0_SafetyChain"},
            {"2b","In_P1_2_EdgeState"},
            // timebase, from Loop_WaitTickAndDivide and Timer0_ISR
            {"1d","Tick_25ms"},
            {"1b","Tick_100ms_RepeatPhase"},
            {"08","Tick_1Hz_Blink"},
            {"1a","Tick_5s_Alternate"},
            {"2a","Blink_ColonOff"},
            // control and scratch
            {"2c","Heat_HystA"},
            {"2d","Heat_HystB"},
            {"29","DuftScreenActive"},
            {"2f","ToggleHelper_Result"},
            {"30","Scratch_Bool"},
            {"31","I2C_SendNackOrBit"},
            {"32","Eep_BitValue"},
            {"33","Panel_I2C_BitValue"},
        };
        for (String[] e : bf) nb += name(bits, Integer.parseInt(e[0], 16), e[1]);

        // ---------- IRAM bytes ----------
        // Only bank 0 is ever selected (RS0/RS1 are never written), so 0x08..0x1F are
        // ordinary globals, not register banks - the BANKn_Rm labels were misleading.
        String[][] iv = {
            {"08","KeyRepeat_SubCount"},
            {"09","AutoKeyHold_Hi"},   {"0a","AutoKeyHold_Lo"},
            {"0b","PumpDoseCount_Hi"}, {"0c","PumpDoseCount_Lo"},
            {"11","Defaults_StepCount"},
            {"12","AbluftRunOnA_Hi"},  {"13","AbluftRunOnA_Lo"},
            {"14","AbluftRunOnB_Hi"},  {"15","AbluftRunOnB_Lo"},
            {"16","KeysNew_S21"},      {"17","KeysNew_S20"},
            {"18","KeysStable_S21"},   {"19","KeysStable_S20"},
            {"1a","KeysPrev_S21"},     {"1b","KeysPrev_S20"},

            {"27","Tick_SubCount"},
            {"28","Div_1Hz"}, {"29","Div_5s"}, {"2a","Div_FastRepeat"},
            {"2c","Ptr_RtcCtl_Hi"},    {"2d","Ptr_RtcCtl_Lo"},
            {"2e","RauteLedFlashTimer"},
            {"2f","I2C_ShiftScratch"},
            {"32","I2C_RxByte"},
            {"33","Ptr_Setpoint_Hi"},  {"34","Ptr_Setpoint_Lo"},
            {"35","DispValue_Hi"},     {"36","DispValue_Lo"},
            {"37","Ptr_Nvram0791_Hi"}, {"38","Ptr_Nvram0791_Lo"},
            {"39","Keys_S21"},         {"3a","Keys_S20"},
            {"3b","Ptr_RtcMin_Hi"},    {"3c","Ptr_RtcMin_Lo"},
            {"3d","Ptr_RtcHour_Hi"},   {"3e","Ptr_RtcHour_Lo"},
            {"3f","Ptr_RtcMonth_Hi"},  {"40","Ptr_RtcMonth_Lo"},
            {"41","Ptr_Prog_Hi"},      {"42","Ptr_Prog_Lo"},
            {"43","Ptr_RtcYear_Hi"},   {"44","Ptr_RtcYear_Lo"},
            {"45","ErrorCode"},
            {"46","P1_1_DebounceState"},
            {"47","LedMatrixIdx_Row1or2"},
            {"48","LedMatrixIdx_Row3"},
            {"49","Ptr_RtcDay_Hi"},    {"4a","Ptr_RtcDay_Lo"},
            {"4b","Ptr_AutoMode_Hi"},  {"4c","Ptr_AutoMode_Lo"},
            {"4d","Setpoint_Hi"},      {"4e","Setpoint_Lo"},
            {"4f","Ptr_FragAmount_Hi"},{"50","Ptr_FragAmount_Lo"},
            {"51","Temperature_Hi"},   {"52","Temperature_Lo"},
            {"54","Ptr_RtcDate_Hi"},   {"55","Ptr_RtcDate_Lo"},
            {"56","Ptr_RtcSec_Hi"},    {"57","Ptr_RtcSec_Lo"},
            {"58","UiState"},
            {"5a","Panel_I2C_AckBit"},
            {"5b","KeyHoldCount_Hi"},  {"5c","KeyHoldCount_Lo"},
            {"5d","ScreenNum"},
            {"5e","P1_1_Prev"},        {"5f","P1_1_Last"},
            {"60","P3_4_Prev"},        {"61","P3_4_Last"},
            {"62","P1_0_Prev"},        {"63","P1_0_Last"},
            {"64","P1_2_Prev"},        {"65","P1_2_Last"},
            {"66","Heat_CycleCount_Hi"},{"67","Heat_CycleCount_Lo"},
            {"68","Heat_OnTime_Hi"},   {"69","Heat_OnTime_Lo"},
            {"6c","Heat_Integral_Hi"}, {"6d","Heat_Integral_Lo"},
            {"6e","Heat_Error_Hi"},    {"6f","Heat_Error_Lo"},
            {"70","Heat_Target_Hi"},   {"71","Heat_Target_Lo"},
            {"72","ToggleHelper_CountA"},{"73","ToggleHelper_CountB"},
            {"74","Scratch16_Hi"},     {"75","Scratch16_Lo"},   {"76","Scratch76"},
            {"78","Service_MaxValue"},
            {"7b","Eep_SavedR7"},      {"7c","Eep_SavedR5"},
        };
        for (String[] e : iv) ni += name(intmem, Integer.parseInt(e[0], 16), e[1]);

        println("bit flags named: " + nb + ", IRAM bytes named: " + ni);
    }

    private int name(AddressSpace sp, int off, String nm) {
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

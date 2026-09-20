// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
public class DgFinal extends GhidraScript {
    private SymbolTable st;
    @Override public void run() throws Exception {
        st = currentProgram.getSymbolTable();
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        AddressSpace bi = currentProgram.getAddressFactory().getAddressSpace("BITS");
        AddressSpace ex = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        AddressSpace co = currentProgram.getAddressFactory().getAddressSpace("CODE");

        put(im,0x0d,"FragrancePeriod_Hi"); put(im,0x0e,"FragrancePeriod_Lo");
        put(im,0x2b,"ServiceMenuIndex");
        put(im,0x0f,"Dead_Iram0F"); put(im,0x10,"Dead_Iram10");
        put(im,0x1c,"Dead_Iram1C"); put(im,0x1d,"Dead_Iram1D");
        put(im,0x1e,"Dead_Iram1E"); put(im,0x1f,"Dead_Iram1F");
        put(bi,0x2e,"Dead_Bit2E");
        put(ex,0x0001,"Dead_Xdata0001");
        put(ex,0x0035,"WriteOnly_TempPrevAsLong_1");
        put(ex,0x0038,"NVRAM_UnusedArea");

        setPlateComment(co.getAddress(0x089b),
          "FragrancePump_DoseTimer - drives flag 0x12, which is P4.0, the dosing pump.\n" +
          "\n" +
          "  period  IRAM[0x0D:0x0E] = Fragrance_Amount * 40 passes = amount * 1 s\n" +
          "  counter IRAM[0x0B:0x0C] free-runs up to the period, then restarts\n" +
          "  pump is ON while counter < XDATA[0x08] (Opt_PumpDoseTime, 0..30 passes,\n" +
          "  i.e. up to 0.75 s per cycle)\n" +
          "\n" +
          "Two gates before any of that:\n" +
          "  - SteamDemand (flag 0x05) must be set\n" +
          "  - the temperature IRAM[0x51:0x52] must be >= 0x015E = 350 = 35.0 C\n" +
          "    (the compare at 0x08E3), which is the manual's 'Die Duftstoffdosierung\n" +
          "    setzt ab einer Kabinentemperatur von 35 C ein'\n" +
          "\n" +
          "Note the sense of the amount: the stored byte is the COMPLEMENT of the dose\n" +
          "the user sees (Fragrance_ClampAndShow displays 100 - value), so a higher\n" +
          "displayed dose gives a smaller stored value, a shorter period and therefore\n" +
          "more frequent dosing.  Dose 99 -> period 1 s, dose 50 -> 50 s, dose 1 -> 99 s.");

        setPlateComment(ex.getAddress(0x0038),
          "XDATA 0x0038..0x078F - 1880 bytes of the 2 KB TimeKeeper NVRAM that the\n" +
          "firmware never touches.  Working variables occupy 0x0000..0x0037 and the\n" +
          "persisted settings plus the clock sit at 0x0790..0x07FF.");
        println("done");
    }
    private void put(AddressSpace sp,int off,String nm){
        try{ var a=sp.getAddress(off); Symbol[] s=st.getSymbols(a);
            if(s!=null&&s.length>0) s[0].setName(nm,SourceType.USER_DEFINED);
            else st.createLabel(a,nm,SourceType.USER_DEFINED);
        }catch(Exception e){println("fail "+sp.getName()+":"+Integer.toHexString(off)+" "+e.getMessage());}
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
public class DgParam0B extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace e = currentProgram.getAddressFactory().getAddressSpace("EXTMEM");
        for (Symbol s : currentProgram.getSymbolTable().getSymbols(e.getAddress(0x0b)))
            if (!s.isDynamic()) s.setName("Dead_SkippedServiceParam", SourceType.USER_DEFINED);
        setPlateComment(e.getAddress(0x0b),
          "Allocated, zero-initialised, and never read or written at runtime - Ghidra's\n" +
          "reference manager reports 0 references, against 3..34 for every neighbour.\n" +
          "\n" +
          "What it WAS is inference from the initialisation table, not proof. The first\n" +
          "five records of that table are, in order:\n" +
          "    024E  XDATA[0x08] = 0      Opt_PumpDoseTime\n" +
          "    0252  XDATA[0x05] = 0      Opt_HashTogglesP4_2\n" +
          "    0256  XDATA[0x06] = 0      Opt_P4_4_Hysteresis\n" +
          "    025A  XDATA[0x0B] = 0      <- this one, fourth\n" +
          "    025E  XDATA[0x0A] = 0      TempCalTrim\n" +
          "C51 emits one record per initialised variable in declaration order within a\n" +
          "module, and these five are contiguous, so they are one module declared in that\n" +
          "order. Note the addresses do NOT ascend, so record order is the better guide to\n" +
          "declaration order than the addresses are.\n" +
          "\n" +
          "Eep_LoadServiceParams then reads EEPROM bytes 1..4 into 0x08, 0x05, 0x06, 0x0A -\n" +
          "declaration positions 1, 2, 3 and 5. It SKIPS position 4, this variable, and\n" +
          "lets EEPROM byte 4 feed TempCalTrim instead. The service menu likewise offers\n" +
          "only four items and never writes EEPROM address 5.\n" +
          "\n" +
          "That is what a service parameter looks like after it was dropped: the\n" +
          "declaration survived, the EEPROM layout was compacted around it. If another\n" +
          "firmware version turns up, compare how many bytes its loader reads.\n" +
          "A weaker alternative is simply that some unrelated variable of the same module\n" +
          "was declared between the parameters.");
        println("done");
    }
}

// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.symbol.SourceType;
public class DgLabel987 extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        currentProgram.getSymbolTable().createLabel(c.getAddress(0x0987), "Key_Uhrzeit_BeginEdit", SourceType.USER_DEFINED);
        setPlateComment(c.getAddress(0x0987),
          "Key_Uhrzeit_BeginEdit - jump-table target of Key_TopLevelMenu (key 0x02).\n" +
          "Calls RTC_GetMinutesSinceMidnight, copies the result into the clock edit\n" +
          "buffer XDATA[0x14:0x15] and switches to UI state 2 (Clock_Edit).\n" +
          "Ghidra had disassembled the 24-byte switch table at 0x096F..0x0986 as code,\n" +
          "which hid this block; those bogus functions have been removed.");
        println("done");
    }
}

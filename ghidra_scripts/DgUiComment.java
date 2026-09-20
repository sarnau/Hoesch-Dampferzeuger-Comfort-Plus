// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
public class DgUiComment extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        EquateTable et = currentProgram.getEquateTable();
        println("--- registered equates ---");
        for (java.util.Iterator<Equate> i = et.getEquates(); i.hasNext();) {
            Equate e = i.next();
            if (e.getName().startsWith("UiState_"))
                println(String.format("   %-24s = 0x%02x   %d references",
                        e.getName(), e.getValue(), e.getReferenceCount()));
        }
        // the plate comment still repeats the corrected-away 'wire 13, green' claim
        String pc = getPlateComment(c.getAddress(0x11f0));
        String bad = "therefore the Normal / Service selection on the panel cable (wire 13, green,\n"
                   + "labelled 'Service' on the wiring diagram).";
        String good = "therefore the Normal / Service selection. NOTE: that is jumper S101 on the\n"
                   + "base board, NOT a conductor in the panel cable - an earlier revision of\n"
                   + "this comment wrongly called it wire 13, green.";
        if (pc != null && pc.contains(bad)) {
            pc = pc.replace(bad, good);
            pc = pc.replace("Otherwise it switches on the UI state IRAM[0x58] (valid 1..7, plus 0xFF):",
                            "Otherwise it switches on the UI state IRAM[0x58], typed as the enum\n"
                          + "UiState. It never takes the value 0: the only computed write, at\n"
                          + "CODE:11ea, copies Nvram_ValidFlag, which only ever holds 1 or 0xFF.");
            setPlateComment(c.getAddress(0x11f0), pc);
            println("\nplate comment corrected");
        } else println("\nplate comment: pattern not found (already fixed?)");
    }
}

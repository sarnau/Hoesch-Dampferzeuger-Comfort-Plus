// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.util.*;
public class DgUiState extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace c = currentProgram.getAddressFactory().getAddressSpace("CODE");
        Listing l = currentProgram.getListing();
        println("--- every instruction mentioning IRAM 0x58 ---");
        Set<String> vals = new TreeSet<>();
        InstructionIterator it = l.getInstructions(c.getAddress(0), true);
        while (it.hasNext()) {
            Instruction i = it.next();
            String s = i.toString();
            if (!s.matches(".*\\b0x58\\b.*")) continue;
            Function f = l.getFunctionContaining(i.getAddress());
            println(String.format("  %s  %-26s  %s", i.getAddress(), s,
                    f!=null?f.getName():"-"));
            java.util.regex.Matcher m =
                java.util.regex.Pattern.compile("#(0x[0-9a-f]+|\\d+)").matcher(s);
            if (m.find()) vals.add(m.group(1));
        }
        println("\nimmediates seen with 0x58: " + vals);
    }
}

// What does each function currently look like: signature, params, locals?
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.Function;
import ghidra.program.model.pcode.HighFunction;
import ghidra.program.model.pcode.HighSymbol;
import java.util.*;

public class DgVarSurvey extends GhidraScript {
    @Override public void run() throws Exception {
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        int withVars = 0, total = 0;
        StringBuilder sb = new StringBuilder();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            total++;
            DecompileResults r = d.decompileFunction(f, 30, monitor);
            if (!r.decompileCompleted()) { sb.append(f.getName()+" : decompile failed\n"); continue; }
            HighFunction hf = r.getHighFunction();
            List<String> names = new ArrayList<>();
            Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
            while (it.hasNext()) {
                HighSymbol s = it.next();
                String n = s.getName();
                if (n.matches("^(u|b|c|i|s|p)Var\\d+$") || n.startsWith("local_")
                    || n.startsWith("in_") || n.startsWith("unaff_") || n.startsWith("extraout_")
                    || n.startsWith("param_")) names.add(n + ":" + s.getDataType().getName());
            }
            if (!names.isEmpty()) {
                withVars++;
                sb.append(String.format("%-34s %s%n", f.getName()+"@"+f.getEntryPoint(), names));
            }
        }
        d.dispose();
        println("functions: " + total + ", with unnamed vars: " + withVars);
        print(sb.toString());
    }
}

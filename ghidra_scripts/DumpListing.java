// Dump the whole CODE block as address / bytes / instruction with resolved operands.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Symbol;
import java.io.*;

public class DumpListing extends GhidraScript {
    @Override
    public void run() throws Exception {
        String out = "/tmp/dg_listing.txt";
        PrintWriter w = new PrintWriter(new BufferedWriter(new FileWriter(out)));
        Listing l = currentProgram.getListing();
        InstructionIterator it = l.getInstructions(true);
        int n = 0;
        while (it.hasNext()) {
            Instruction i = it.next();
            Address a = i.getMinAddress();
            Function f = l.getFunctionContaining(a);
            StringBuilder b = new StringBuilder();
            for (byte by : i.getBytes()) b.append(String.format("%02x", by));
            Symbol[] syms = currentProgram.getSymbolTable().getSymbols(a);
            String lab = (syms != null && syms.length > 0 && syms[0].isPrimary()) ? syms[0].getName() : "";
            w.printf("%s\t%-10s\t%-24s\t%s\t%s%n",
                a.toString(), b.toString(), i.toString(),
                f == null ? "-" : f.getName(), lab);
            n++;
        }
        // undefined / data bytes in CODE, so nothing is invisible
        w.println("### DATA / UNDEFINED ###");
        DataIterator di = l.getDefinedData(true);
        while (di.hasNext()) {
            Data d = di.next();
            w.printf("%s\tDATA\t%s\t%s%n", d.getMinAddress(), d.getDataType().getName(), d.getDefaultValueRepresentation());
        }
        w.close();
        println("wrote " + n + " instructions to " + out);
    }
}

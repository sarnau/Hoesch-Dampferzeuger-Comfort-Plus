// @category Dampfsauna
import ghidra.app.script.GhidraScript;
public class DgVerifySave extends GhidraScript {
    @Override public void run() throws Exception {
        var df = currentProgram.getDomainFile();
        println("program      : " + currentProgram.getName());
        println("domain file  : " + df.getPathname());
        println("unsaved edits: " + currentProgram.isChanged());
        println("read-only    : " + df.isReadOnly());
        println("version      : " + df.getVersion());
        println("last modified: " + new java.util.Date(df.getLastModifiedTime()));
        println("functions    : " + currentProgram.getFunctionManager().getFunctionCount());
        int syms=0; for (var s : currentProgram.getSymbolTable().getAllSymbols(false)) syms++;
        println("symbols      : " + syms);
    }
}

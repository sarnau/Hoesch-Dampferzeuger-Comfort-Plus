// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.mem.MemoryBlock;
public class DgBlockInfo extends GhidraScript {
    @Override public void run() throws Exception {
        println(String.format("%-12s %-22s %-6s %-5s %-5s %-5s %-8s","block","range","init","read","write","exec","volatile"));
        for (MemoryBlock b : currentProgram.getMemory().getBlocks())
            println(String.format("%-12s %-22s %-6s %-5s %-5s %-5s %-8s",
                b.getName(), b.getStart()+"-"+b.getEnd(),
                b.isInitialized(), b.isRead(), b.isWrite(), b.isExecute(), b.isVolatile()));
    }
}

// Export every function's decompilation, plus a Keil-style symbol header.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.DataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Symbol;
import java.io.*;
import java.util.*;

public class DgExportC extends GhidraScript {
    @Override public void run() throws Exception {
        String dir = "/Users/sarnau/GitHub/Dampfsauna/decompiled";
        new File(dir).mkdirs();

        // ---------- header ----------
        PrintWriter h = new PrintWriter(new BufferedWriter(new FileWriter(dir + "/dgplus.h")));
        h.println("/* dgplus.h - symbol map for DG-Plus V3.00 - NTC, #7F61, 12.03.01");
        h.println(" *");
        h.println(" * Hoesch Dampferzeuger COMFORT Plus, Basisplatine Plus 136 052,");
        h.println(" * Infineon SAB-C515-LN.  Keil C51 declaration style; addresses are the");
        h.println(" * real ones, so this doubles as the memory map.");
        h.println(" * Generated from the Ghidra database - not compiled or tested.");
        h.println(" */");
        h.println();
        // enums defined in the database, so the header carries the symbolic values
        h.println("/* --------------------------------------------------------------------");
        h.println(" * Enumerated values");
        h.println(" *");
        h.println(" * Declared as plain constants rather than a C enum object, because the");
        h.println(" * width of an enum is implementation-defined and these variables are");
        h.println(" * exactly one byte at a fixed address.");
        h.println(" */");
        java.util.Iterator<ghidra.program.model.data.DataType> dts =
            currentProgram.getDataTypeManager().getAllDataTypes();
        while (dts.hasNext()) {
            ghidra.program.model.data.DataType d = dts.next();
            if (!(d instanceof ghidra.program.model.data.Enum)) continue;
            ghidra.program.model.data.Enum en = (ghidra.program.model.data.Enum) d;
            h.println("enum " + en.getName() + "Value {   /* " + en.getLength() + " byte */");
            String[] ns = en.getNames();
            for (int k = 0; k < ns.length; k++)
                h.println(String.format("    %-26s = 0x%02X%s", ns[k], en.getValue(ns[k]),
                          k < ns.length-1 ? "," : ""));
            h.println("};");
            h.println();
        }
        emit(h, "SFR",    "sfr",  "0x%02X", "Special function registers (C515)");
        emit(h, "BITS",   "sbit", "0x%02X", "Bit-addressable flags, IRAM 0x20-0x26");
        emit(h, "INTMEM", "data", "0x%02X", "Internal RAM");
        emit(h, "EXTMEM", "xdata","0x%04X", "External RAM: the M48T02 TimeKeeper, 2 KiB");
        h.close();

        // ---------- functions ----------
        PrintWriter w = new PrintWriter(new BufferedWriter(new FileWriter(dir + "/dgplus.c")));
        w.println("/* dgplus.c - decompiled firmware, DG-Plus V3.00 - NTC, #7F61, 12.03.01");
        w.println(" *");
        w.println(" * Ghidra decompiler output for all 103 functions, in address order, each");
        w.println(" * preceded by its analysis comment.  This is for READING: it uses Ghidra");
        w.println(" * idioms (undefined1, CONCAT11, sub-byte field access) and will not");
        w.println(" * compile.  The 8051 does all 16-bit arithmetic a byte at a time, so the");
        w.println(" * carry and borrow handling is explicit and noisy - see FIRMWARE-ANALYSIS.md");
        w.println(" * section 20 on which locals are real and which are artefacts.");
        w.println(" */");
        w.println();
        w.println("#include \"dgplus.h\"");
        w.println();

        DecompInterface d = new DecompInterface();
        DecompileOptions o = new DecompileOptions();
        o.setMaxWidth(100);
        d.setOptions(o);
        d.openProgram(currentProgram);

        int ok = 0, fail = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            monitor.checkCancelled();
            w.println("/* " + repeat('=', 72));
            w.printf(" * %s   @ %s%n", f.getName(), f.getEntryPoint());
            w.println(" */");   // the plate comment is reproduced by the decompiler itself
            DecompileResults r = d.decompileFunction(f, 60, monitor);
            if (r.decompileCompleted() && r.getDecompiledFunction() != null) {
                w.println(r.getDecompiledFunction().getC()); ok++;
            } else { w.println("/* decompilation failed: " + r.getErrorMessage() + " */"); fail++; }
            w.println();
        }
        d.dispose(); w.close();
        println("wrote " + dir + "/dgplus.c  (" + ok + " functions, " + fail + " failed)");
        println("wrote " + dir + "/dgplus.h");
    }

    private String repeat(char c, int n) { StringBuilder s = new StringBuilder(); for (int i=0;i<n;i++) s.append(c); return s.toString(); }

    private void emit(PrintWriter h, String space, String kw, String fmt, String title) {
        AddressSpace sp = currentProgram.getAddressFactory().getAddressSpace(space);
        if (sp == null) return;
        h.println("/* " + repeat('-', 68));
        h.println(" * " + title);
        h.println(" */");
        TreeMap<Long,String[]> rows = new TreeMap<>();
        for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(false)) {
            if (!s.getAddress().getAddressSpace().equals(sp) || s.isDynamic()) continue;
            String n = s.getName();
            if (n.startsWith("DAT_") || n.startsWith("BANK") || n.matches("^[0-9a-f]{2}\\.[0-7]$")) continue;
            Data dt = currentProgram.getListing().getDataAt(s.getAddress());
            String ty = "unsigned char";
            if (dt != null && dt.isDefined()) {
                DataType t = dt.getDataType();
                int len = dt.getLength();
                String tn = t.getName();
                if (t instanceof ghidra.program.model.data.Enum)
                    ty = "unsigned char /*" + tn + "Value*/";
                else if (tn.startsWith("undefined")) ty = "unsigned char";
                else if (len == 2) ty = tn.equals("short") ? "int" : (tn.contains("ptr") ? "void * /*xdata*/" : "unsigned int");
                else if (len > 2) ty = tn + " /*" + len + " bytes*/";
                else ty = "unsigned char";
            }
            if (kw.equals("sfr") || kw.equals("sbit")) ty = "";
            rows.put(s.getAddress().getOffset(), new String[]{n, ty});
        }
        for (Map.Entry<Long,String[]> e : rows.entrySet()) {
            String addr = String.format(fmt, e.getKey());
            if (kw.equals("sfr") || kw.equals("sbit"))
                h.printf("%-5s %-26s = %s;%n", kw, e.getValue()[0], addr);
            else
                h.printf("%-6s %-20s %-26s _at_ %s;%n", kw, e.getValue()[1], e.getValue()[0], addr);
        }
        h.println();
    }
}

// Give every function a correct prototype: register-storage parameters where the
// function really takes arguments, void(void) everywhere else.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import java.util.*;

public class DgProtos extends GhidraScript {
    private AddressSpace CO;
    private Set<Long> handled = new HashSet<>();
    private int nProto = 0, nVoid = 0;

    private Register r(String n) { return currentProgram.getRegister(n); }
    private DataType B = ByteDataType.dataType, U8 = UnsignedCharDataType.dataType;
    private DataType S16 = ShortDataType.dataType, U16 = UnsignedShortDataType.dataType;
    private DataType U32 = UnsignedIntegerDataType.dataType, V = VoidDataType.dataType;

    @Override public void run() throws Exception {
        CO = currentProgram.getAddressFactory().getAddressSpace("CODE");

        // --- Keil C51 runtime -------------------------------------------------
        proto(0x267d, S16, "R6R7", p(S16,"a","R6R7"), p(S16,"b","R4R5"));
        proto(0x2691, U16, "R6R7", p(U16,"dividend","R6R7"), p(U16,"divisor","R4R5"));
        proto(0x26e6, S16, "R6R7", p(S16,"dividend","R6R7"), p(S16,"divisor","R4R5"));
        proto(0x271c, V, null, p(new PointerDataType(U16,2),"dst","DPTR"),
                               p(B,"addend_hi","ACC"), p(B,"addend_lo","B"));
        proto(0x2732, V, null, p(new PointerDataType(U32,2),"dst","DPTR"),
                               p(U32,"value","R4R5R6R7"));
        proto(0x263e, B, "ACC", p(B,"memtype","R3"), p(U16,"addr","R2R1"));
        proto(0x2659, V, null,  p(B,"delta","ACC"), p(B,"memtype","R3"), p(U16,"addr","R2R1"));
        proto(0x273e, V, null,  p(B,"caseValue","ACC"));
        proto(0x2764, V, null,  p(B,"keysLow","ACC"), p(B,"keysHigh","B"));

        // --- panel I2C --------------------------------------------------------
        proto(0x17f4, V, null,  p(B,"value","R7"));
        proto(0x183e, V, null,  p(B,"slaveAddr","R7"), p(B,"readFlag","R5"));

        // --- EEPROM I2C -------------------------------------------------------
        proto(0x2011, B, "R7");
        proto(0x205c, V, null,  p(B,"value","R7"));
        proto(0x2093, V, null,  p(B,"slaveAddr","R7"), p(B,"readFlag","R5"));
        proto(0x20c1, V, null,  p(B,"wordAddr","R7"), p(B,"value","R5"));

        // --- service menu -----------------------------------------------------
        proto(0x217a, V, null,  p(B,"memtype","R3"), p(U16,"addr","R2R1"), p(B,"minValue","R5"));
        proto(0x2119, V, null,  p(B,"arg7","R7"), p(B,"arg5","R5"), p(B,"arg3","R3"));

        // --- everything else takes nothing -----------------------------------
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            if (handled.contains(f.getEntryPoint().getOffset())) continue;
            if (f.getParameterCount() == 0 && VoidDataType.dataType.isEquivalent(f.getReturnType())) continue;
            try {
                f.updateFunction(null, new ReturnParameterImpl(V, currentProgram),
                    Function.FunctionUpdateType.DYNAMIC_STORAGE_FORMAL_PARAMS, true,
                    SourceType.USER_DEFINED);
                nVoid++;
            } catch (Exception e) { println("void " + f.getName() + ": " + e.getMessage()); }
        }

        // the flag-based results that a prototype cannot express
        cmt(0x04ee, "Returns its result in CY: set when a fast-repeat step is due.");
        cmt(0x2691, "Quotient is returned in R6R7; the REMAINDER is left in R4R5.");
        cmt(0x26e6, "Quotient is returned in R6R7; the remainder is left in R4R5.");
        cmt(0x17f4, "The slave's ACK is left in IRAM[0x5A] (Panel_I2C_AckBit), 0 = ACK.");
        cmt(0x205c, "Returns the slave's ACK in CY.");
        cmt(0x2005, "Returns the SDA level in CY.");
        cmt(0x263e, "memtype: 2 = XDATA, 0/1 = IDATA, 3 = PDATA, 5 = CODE. Only 2 is ever passed.");
        cmt(0x2659, "Adds delta to the byte at the generic pointer and stores it back, so the\n"
                  + "callers' 'store 1' / 'store 0xFF' are really increment and decrement.");
        cmt(0x20c1, "One EEPROM byte write: START, 0x50+W, wordAddr, value, STOP.");

        println("prototypes set: " + nProto + ", forced void(void): " + nVoid);
    }

    private ParameterImpl p(DataType t, String n, String reg) throws Exception {
        return new ParameterImpl(n, t, r(reg), currentProgram);
    }

    private void proto(int off, DataType ret, String retReg, ParameterImpl... ps) {
        handled.add((long) off);
        try {
            Function f = getFunctionAt(CO.getAddress(off));
            if (f == null) { println("no function at " + Integer.toHexString(off)); return; }
            ReturnParameterImpl rp = (retReg == null)
                ? new ReturnParameterImpl(ret, currentProgram)
                : new ReturnParameterImpl(ret, r(retReg), currentProgram);
            f.updateFunction(null, rp, Function.FunctionUpdateType.CUSTOM_STORAGE, true,
                             SourceType.USER_DEFINED, ps);
            nProto++;
        } catch (Exception e) { println("proto " + Integer.toHexString(off) + ": " + e.getMessage()); }
    }

    private void cmt(int off, String text) {
        try {
            String old = getPlateComment(CO.getAddress(off));
            setPlateComment(CO.getAddress(off), (old == null ? "" : old + "\n\n") + text);
        } catch (Exception e) { }
    }
}

// Correct the SFR/bit symbol map for the Siemens C515 and name identified routines.
// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class FixC515 extends GhidraScript {

    private AddressSpace sfr, bits, code;
    private int renamed = 0, created = 0, commented = 0, funcs = 0;

    @Override
    public void run() throws Exception {
        sfr  = currentProgram.getAddressFactory().getAddressSpace("SFR");
        bits = currentProgram.getAddressFactory().getAddressSpace("BITS");
        code = currentProgram.getAddressFactory().getAddressSpace("CODE");

        // ---- SFR byte registers (C515 User's Manual, Table 3-2) ----
        String[][] sfrMap = {
            {"81","SP"},{"82","DPL"},{"83","DPH"},{"87","PCON"},
            {"88","TCON"},{"89","TMOD"},{"8a","TL0"},{"8b","TL1"},{"8c","TH0"},{"8d","TH1"},
            {"90","P1"},{"98","SCON"},{"99","SBUF"},{"a0","P2"},
            {"a8","IEN0"},{"a9","IP0"},{"b0","P3"},{"b1","SYSCON"},{"b8","IEN1"},{"b9","IP1"},
            {"c0","IRCON"},{"c1","CCEN"},{"c2","CCL1"},{"c3","CCH1"},{"c4","CCL2"},
            {"c5","CCH2"},{"c6","CCL3"},{"c7","CCH3"},{"c8","T2CON"},
            {"ca","CRCL"},{"cb","CRCH"},{"cc","TL2"},{"cd","TH2"},{"d0","PSW"},
            {"d8","ADCON"},{"d9","ADDAT"},{"da","DAPR"},{"db","P6"},
            {"e0","ACC"},{"e8","P4"},{"f0","B"},{"f8","P5"},
            // not present on the C515 - mark clearly so they can't mislead again
            {"84","rsv_84"},{"8f","rsv_8f"},{"93","rsv_93"},{"97","rsv_97"},
            {"a1","rsv_a1"},{"a2","rsv_a2"},{"a3","rsv_a3"},{"a6","rsv_a6"},{"a7","rsv_a7"},
            {"ae","rsv_ae"},{"b2","rsv_b2"},{"b3","rsv_b3"},{"b7","rsv_b7"},{"be","rsv_be"},
            {"c9","rsv_c9"},{"cf","rsv_cf"},{"d1","rsv_d1"},{"d2","rsv_d2"},{"d4","rsv_d4"},
            {"d5","rsv_d5"},{"d7","rsv_d7"},{"dc","rsv_dc"},{"dd","rsv_dd"},{"de","rsv_de"},
            {"df","rsv_df"},{"e1","rsv_e1"},{"e2","rsv_e2"},{"e3","rsv_e3"},{"e4","rsv_e4"},
            {"e5","rsv_e5"},{"e6","rsv_e6"},{"e7","rsv_e7"},{"f1","rsv_f1"},{"f2","rsv_f2"},
            {"f3","rsv_f3"},{"f4","rsv_f4"},{"f5","rsv_f5"},{"f6","rsv_f6"},{"f7","rsv_f7"},
            {"f9","rsv_f9"},{"fa","rsv_fa"},{"fb","rsv_fb"},{"fc","rsv_fc"},{"fd","rsv_fd"},
            {"fe","rsv_fe"},
        };
        for (String[] e : sfrMap) label(sfr, Integer.parseInt(e[0], 16), e[1]);

        // ---- bit-addressable SFR bits ----
        String[] p4 = {"P4.0","P4.1","P4.2","P4.3","P4.4","P4.5","P4.6","P4.7"};
        String[] p5 = {"P5.0","P5.1","P5.2","P5.3","P5.4","P5.5","P5.6","P5.7"};
        String[] adcon = {"MX0","MX1","MX2","ADM","BSY","ADCON_5","CLK","BD"};
        String[] ien0  = {"EX0","ET0","EX1","ET1","ES","ET2","WDT","EAL"};
        String[] ien1  = {"EADC","EX2","EX3","EX4","EX5","EX6","SWDT","EXEN2"};
        String[] ircon = {"IADC","IEX2","IEX3","IEX4","IEX5","IEX6","TF2","EXF2"};
        String[] t2con = {"T2I0","T2I1","T2CM","T2R0","T2R1","I2FR","I3FR","T2PS"};
        String[] psw   = {"P","F1","OV","RS0","RS1","F0","AC","CY"};
        for (int i = 0; i < 8; i++) {
            label(bits, 0xE8 + i, p4[i]);
            label(bits, 0xF8 + i, p5[i]);
            label(bits, 0xD8 + i, adcon[i]);
            label(bits, 0xA8 + i, ien0[i]);
            label(bits, 0xB8 + i, ien1[i]);
            label(bits, 0xC0 + i, ircon[i]);
            label(bits, 0xC8 + i, t2con[i]);
            label(bits, 0xD0 + i, psw[i]);
        }

        // ---- Timer 0 interrupt vector: the LJMP at 0x000B had no function at its target ----
        createFn(0x0138, "Timer0_ISR");
        label(code, 0x000B, "VECTOR_Timer0");

        // ---- identified routines ----
        String[][] names = {
            {"0003","I2C_SetSCL"},          {"000e","Timer0_Init"},
            {"019a","Watchdog_ServiceAndCheck"}, {"0223","main"},
            {"178f","I2C_BitDelay"},        {"1799","I2C_SetSDA"},
            {"17a1","I2C_ReadByte"},        {"17e2","I2C_WriteBit"},
            {"17f4","I2C_WriteByte_GetAck"},{"183e","I2C_Start_SendAddr"},
            {"1857","I2C_Stop"},
            {"186c","Input_Debounce_P1_1"}, {"1887","Input_Debounce_P3_4"},
            {"18a0","Input_Debounce_P1_0"}, {"18b9","Input_Edge_P1_2"},
            {"18db","Inputs_SampleAll"},
            {"1e01","Outputs_AllOff"},      {"1e48","Outputs_UpdateP4"},
            {"23d7","ADC_Init"},
            {"1964","MAYBE_RelaySelfTestSeq"},
            {"1dd2","MAYBE_ControlLoop"},
            {"1fe8","MAYBE_PanelAndOutputUpdate"},
            {"1658","MAYBE_PanelUpdate"},
            {"11f0","MAYBE_UiStateMachine"},
        };
        for (String[] n : names) renameFn(Integer.parseInt(n[0], 16), n[1]);

        // ---- plate comments ----
        plate(0x0003,
            "I2C_SetSCL - drive the bit-banged I2C clock.\n" +
            "CY = NOT bit 0x33 (26.3, the software bit value); written to P1.6 AND P1.4.\n" +
            "Two pins carry the same level => two SCL lines (inverting open-collector\n" +
            "drivers), so the level on the bus equals bit 0x33.\n" +
            "Sits at the INT0 vector address but ends in RET, not RETI: external\n" +
            "interrupt 0 is never enabled, the address is reused as ordinary code.");
        plate(0x1799,
            "I2C_SetSDA - drive the bit-banged I2C data line.\n" +
            "CY = NOT bit 0x33; written to P1.7 AND P1.5 (two SDA lines, inverted).\n" +
            "SDA is read back on P1.3.");
        plate(0x000e,
            "Timer0_Init - Timer 0, mode 2 (8-bit auto-reload).\n" +
            "TL0 = TH0 = 0x05 => reload after 251 machine cycles.\n" +
            "TMOD: GATE0=0, C/T0=0, M1=1, M0=0.  Then TR0, EAL, ET0 set.\n" +
            "ISR is reached by the LJMP 0x0138 at the Timer 0 vector (0x000B).");
        plate(0x019a,
            "Watchdog_ServiceAndCheck - called once per main-loop pass.\n" +
            "Safety-RAM verification before the watchdog is refreshed:\n" +
            "  1. the 8 relay flag PAIRS must still be complementary\n" +
            "     (0x0E/0x28, 0x21/0x10, 0x00/0x19, 0x27/0x18,\n" +
            "      0x04/0x1E, 0x22/0x11, 0x25/0x14, 0x06/0x20)\n" +
            "  2. XDATA[0x0000] must equal NOT XDATA[0x0009]  (shadow + inverse)\n" +
            "  3. XDATA[0x0000] must equal the value read back from port P4\n" +
            "     (the relay pins actually are where the software thinks they are)\n" +
            "On any mismatch it spins at 0x0210 writing P4 = 0xFF (all relays off)\n" +
            "and never refreshes the watchdog, so the C515 resets.\n" +
            "On success: toggles P5.4 (external monoflop / safety relay enable),\n" +
            "then the C515 watchdog refresh sequence WDT (IEN0.6) + SWDT (IEN1.6).\n" +
            "Also sets P1.0-3, P3.2-4 and P5.0-3/P5.7 high (quasi-bidirectional inputs).");
        plate(0x0223,
            "main - Keil C51, entered from _RESET via the init-table interpreter.\n" +
            "  Outputs_AllOff(); Timer0_Init(); ADC_Init(); FUN_20da(); FUN_0027();\n" +
            "  for(;;) {\n" +
            "      if (XDATA[0x25]==0 && XDATA[0x26]==0) Inputs_SampleAll();\n" +
            "      MAYBE_ControlLoop();\n" +
            "      MAYBE_PanelAndOutputUpdate();\n" +
            "      Watchdog_ServiceAndCheck();\n" +
            "      FUN_014f();\n" +
            "  }");
        plate(0x1e48,
            "Outputs_UpdateP4 - the only place the relay port is written.\n" +
            "Each of the 8 outputs is held as a flag PAIR in bit-addressable IRAM;\n" +
            "the pin is driven LOW (relay ON, drivers are inverting) only when\n" +
            "on-flag == 1 AND off-flag == 0.  Any other combination, i.e. any single\n" +
            "corrupted RAM bit, drives the pin HIGH => relay OFF.  Fail-safe by design.\n" +
            "   P4.0  on 0x0E  off 0x28        P4.4  on 0x04  off 0x1E\n" +
            "   P4.1  on 0x21  off 0x10        P4.5  on 0x22  off 0x11\n" +
            "   P4.2  on 0x00  off 0x19        P4.6  on 0x25  off 0x14\n" +
            "   P4.3  on 0x27  off 0x18        P4.7  on 0x06  off 0x20\n" +
            "It then maintains the shadow image XDATA[0x0000] (1 = off) and its\n" +
            "complement XDATA[0x0009], which Watchdog_ServiceAndCheck verifies.");
        plate(0x1e01,
            "Outputs_AllOff - clear every on-flag, set every off-flag,\n" +
            "XDATA[0x0000] = 0xFF, XDATA[0x0009] = 0x00.  Leaves the safety pair\n" +
            "invariants intact.  Called from main() at start-up.");
        plate(0x23d7,
            "ADC_Init - C515 on-chip 8-bit A/D converter.\n" +
            "ADCON: MX2..MX0 = 0 (channel AN0), ADM = 0 (single conversion).\n" +
            "DAPR = 0x06: lower reference = VAGND + 6/16*(VAREF-VAGND), upper = VAREF,\n" +
            "so the 8-bit range is compressed onto the upper ~62% of the input span -\n" +
            "the window the NTC divider uses over the 20..60 C range.\n" +
            "Writing DAPR also starts a conversion; the result is read from ADDAT\n" +
            "(see 0x255d) and a new conversion is kicked off at 0x25ae.");
        plate(0x17f4,
            "I2C_WriteByte_GetAck - shift out IRAM[0x07] MSB first via I2C_WriteBit,\n" +
            "then release SDA, pulse SCL and latch the slave's ACK from P1.3\n" +
            "into IRAM[0x5A] (0 = ACK).");
        plate(0x17a1,
            "I2C_ReadByte - clock in 8 bits, sampling SDA on P1.3 into IRAM[0x32]\n" +
            "(IRAM[0x2F] is shifted in parallel but never sampled).\n" +
            "Bit 0x31 selects the ACK (0) / NACK (1) driven back to the slave.");
        plate(0x183e,
            "I2C_Start_SendAddr - SDA high, SCL high, SDA low = START condition,\n" +
            "then sends R7*2 + R5 as the address byte (7-bit address + R/W in R5).");
        plate(0x1857,
            "I2C_Stop - SCL low, SDA low, SCL high, SDA high = STOP condition.");
        plate(0x18db,
            "Inputs_SampleAll - throttled by main() to run only when the\n" +
            "XDATA[0x25]/[0x26] counter is zero.  Samples and debounces:\n" +
            "  P1.1 (0x186C)  P1.0 (0x18A0)  P1.2 (0x18B9)  P3.4 (0x1887)\n" +
            "plus MAYBE_PanelUpdate-side reads (0x15B8) and 0x23E6.");
        plate(0x1964,
            "NOT YET CONFIRMED.  A 10-step sequence indexed by the 16-bit counter\n" +
            "XDATA[0x27:0x28] (runs only while the high byte is 0 and the low byte\n" +
            "is < 10, i.e. exactly once after reset).  Each step tests a pattern of\n" +
            "P1.2/P1.1/P1.0 and, if it matches, energises one relay:\n" +
            "  step 1 -> P4.6, 2 -> P4.5, 3 -> P4.4, 4 -> P4.3,\n" +
            "  step 5 -> P4.2, 6 -> P4.0, 7 -> P4.7, 8 -> all on.\n" +
            "Reads like a factory/service relay test driven by a 3-bit input code;\n" +
            "verify against the real board before relying on this.");

        println("SFR/bit labels set: " + renamed + " renamed, " + created + " created");
        println("Functions renamed: " + funcs + ", plate comments: " + commented);
    }

    private void label(AddressSpace sp, int off, String name) {
        try {
            Address a = sp.getAddress(off);
            SymbolTable st = currentProgram.getSymbolTable();
            Symbol[] syms = st.getSymbols(a);
            if (syms != null && syms.length > 0) {
                if (!name.equals(syms[0].getName())) {
                    syms[0].setName(name, SourceType.USER_DEFINED);
                    renamed++;
                }
            } else {
                st.createLabel(a, name, SourceType.USER_DEFINED);
                created++;
            }
        } catch (Exception e) {
            println("label " + sp.getName() + ":" + Integer.toHexString(off) + " -> " + name + " FAILED: " + e.getMessage());
        }
    }

    private void renameFn(int off, String name) {
        try {
            Function f = getFunctionAt(code.getAddress(off));
            if (f == null) { println("no function at " + Integer.toHexString(off)); return; }
            f.setName(name, SourceType.USER_DEFINED);
            funcs++;
        } catch (Exception e) {
            println("rename " + Integer.toHexString(off) + " FAILED: " + e.getMessage());
        }
    }

    private void createFn(int off, String name) {
        try {
            Address a = code.getAddress(off);
            if (getFunctionAt(a) == null) {
                Function f = createFunction(a, name);
                if (f == null) println("createFunction failed at " + Integer.toHexString(off));
            }
        } catch (Exception e) {
            println("createFn " + Integer.toHexString(off) + " FAILED: " + e.getMessage());
        }
    }

    private void plate(int off, String text) {
        try {
            setPlateComment(code.getAddress(off), text);
            commented++;
        } catch (Exception e) {
            println("plate " + Integer.toHexString(off) + " FAILED: " + e.getMessage());
        }
    }
}

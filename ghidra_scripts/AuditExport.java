// Audit export: one evidence card per function -- header, every constant /
// pointer / string the function references with its value resolved, then the
// decompiled C. Also writes a RAM-global cross-reference.
// Usage (headless): -postScript AuditExport.java <output-dir>
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class AuditExport extends GhidraScript {
    String sym(long v) {
        try {
            Address a = toAddr(v);
            Symbol s = currentProgram.getSymbolTable().getPrimarySymbol(a);
            if (s != null) return s.getName();
            Function f = getFunctionContaining(a);
            if (f != null) return f.getName() + "+0x" + Long.toHexString(v - f.getEntryPoint().getOffset());
        } catch (Exception e) {}
        return "";
    }
    String names(Set<Function> fs) {
        List<String> l = new ArrayList<>();
        for (Function f : fs) l.add(f.getName());
        Collections.sort(l); return String.join(",", l);
    }
    public void run() throws Exception {
        String out = getScriptArgs().length > 0 ? getScriptArgs()[0] : "/tmp";
        DecompInterface di = new DecompInterface();
        di.setOptions(new DecompileOptions());
        di.openProgram(currentProgram);
        Memory mem = currentProgram.getMemory();
        Listing lst = currentProgram.getListing();
        Map<Long, TreeSet<String>> gx = new TreeMap<>();
        int n = 0;
        try (PrintWriter w = new PrintWriter(new FileWriter(out + "/audit-cards.txt"))) {
            FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
            while (it.hasNext()) {
                Function f = it.next(); n++;
                long ea = f.getEntryPoint().getOffset();
                w.printf("#### CARD %s @0x%05x size=%d%n", f.getName(), ea, f.getBody().getNumAddresses());
                w.printf("callers: %s%ncallees: %s%n", names(f.getCallingFunctions(monitor)), names(f.getCalledFunctions(monitor)));
                TreeMap<Long, String> consts = new TreeMap<>();
                InstructionIterator ii = lst.getInstructions(f.getBody(), true);
                while (ii.hasNext()) {
                    Instruction ins = ii.next();
                    for (Reference r : ins.getReferencesFrom()) {
                        Address to = r.getToAddress();
                        if (!to.isMemoryAddress()) continue;
                        long off = to.getOffset();
                        if (r.getReferenceType().isFlow()) continue;
                        if (off < 0x10000) {
                            Data d = lst.getDataAt(to);
                            if (d != null && d.hasStringValue()) {
                                consts.put(off, "str " + d.getDefaultValueRepresentation());
                                continue;
                            }
                            long v;
                            try { v = mem.getInt(to) & 0xffffffffL; } catch (Exception e) { continue; }
                            String s = sym(v);
                            consts.put(off, String.format("0x%08x %s", v, s));
                            if (v >= 0x20000000L && v < 0x20002000L)
                                gx.computeIfAbsent(v, k -> new TreeSet<>()).add(f.getName());
                        } else if (off >= 0x20000000L && off < 0x20002000L) {
                            gx.computeIfAbsent(off, k -> new TreeSet<>()).add(f.getName());
                        }
                    }
                }
                for (Map.Entry<Long, String> e : consts.entrySet())
                    w.printf("  const [0x%05x] %s%n", e.getKey(), e.getValue());
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                if (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null)
                    w.println(r.getDecompiledFunction().getC().replaceAll("(?m)^\\s*$\\n", ""));
                else w.println("// decompile FAILED");
                w.println();
            }
        }
        try (PrintWriter g = new PrintWriter(new FileWriter(out + "/globals-xref.tsv"))) {
            g.println("address\tname\tfunctions");
            for (Map.Entry<Long, TreeSet<String>> e : gx.entrySet())
                g.printf("0x%08x\t%s\t%s%n", e.getKey(), sym(e.getKey()), String.join(",", e.getValue()));
        }
        di.dispose();
        println("AuditExport: " + n + " cards, " + gx.size() + " RAM globals");
    }
}

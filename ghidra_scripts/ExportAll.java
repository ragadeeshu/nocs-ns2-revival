// Post-analysis export: decompiled C for every function, a function/call-graph
// table, and every string with the functions that reference it.
// Usage (headless): -postScript ExportAll.java <output-dir>
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Reference;
import java.io.*;
import java.util.*;

public class ExportAll extends GhidraScript {
    String names(Set<Function> fs) {
        List<String> l = new ArrayList<>();
        for (Function f : fs) l.add(f.getName());
        Collections.sort(l);
        return String.join(",", l);
    }

    public void run() throws Exception {
        String[] args = getScriptArgs();
        String out = args.length > 0 ? args[0] : "/tmp/ghidra-export";
        new File(out).mkdirs();

        DecompInterface di = new DecompInterface();
        di.setOptions(new DecompileOptions());
        di.openProgram(currentProgram);

        List<Function> fs = new ArrayList<>();
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        while (it.hasNext()) fs.add(it.next());
        println("exporting " + fs.size() + " functions");

        try (PrintWriter c = new PrintWriter(new FileWriter(out + "/decompiled.c"));
             PrintWriter tsv = new PrintWriter(new FileWriter(out + "/functions.tsv"))) {
            tsv.println("address\tsize\tname\tcallers\tcallees");
            int failed = 0;
            for (Function f : fs) {
                Set<Function> callers = f.getCallingFunctions(monitor);
                Set<Function> callees = f.getCalledFunctions(monitor);
                long addr = f.getEntryPoint().getOffset();
                long size = f.getBody().getNumAddresses();
                tsv.printf("0x%05x\t%d\t%s\t%s\t%s%n", addr, size, f.getName(), names(callers), names(callees));
                c.printf("// ===== %s @ 0x%05x  size=%d  callers=[%s]%n", f.getName(), addr, size, names(callers));
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                if (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null)
                    c.println(r.getDecompiledFunction().getC());
                else { c.println("// decompile FAILED: " + (r == null ? "null" : r.getErrorMessage())); failed++; }
                c.println();
            }
            println("decompile failures: " + failed);
        }

        try (PrintWriter s = new PrintWriter(new FileWriter(out + "/strings-xrefs.tsv"))) {
            s.println("address\tstring\treferenced_from");
            DataIterator dit = currentProgram.getListing().getDefinedData(true);
            while (dit.hasNext()) {
                Data d = dit.next();
                if (!d.hasStringValue()) continue;
                StringBuilder sb = new StringBuilder();
                for (Reference ref : getReferencesTo(d.getAddress())) {
                    Function f = getFunctionContaining(ref.getFromAddress());
                    sb.append(String.format("0x%05x(%s) ", ref.getFromAddress().getOffset(), f == null ? "?" : f.getName()));
                }
                String v = d.getDefaultValueRepresentation().replace("\t", "\\t").replace("\n", "\\n");
                s.printf("0x%05x\t%s\t%s%n", d.getAddress().getOffset(), v, sb.toString().trim());
            }
        }
        di.dispose();
        println("ExportAll done -> " + out);
    }
}

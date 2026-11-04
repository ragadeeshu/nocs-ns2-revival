// Coverage audit: classify every flash byte, report orphan instructions (code not
// inside any function), undefined non-0xFF gaps, and every string with how it is
// referenced (start, start+1 for the leading-pad strings, or not at all).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.*;
import java.io.*;

public class CoverageExport extends GhidraScript {
    public void run() throws Exception {
        String out = getScriptArgs().length > 0 ? getScriptArgs()[0] : "/tmp";
        Listing lst = currentProgram.getListing();
        Memory mem = currentProgram.getMemory();
        ReferenceManager rm = currentProgram.getReferenceManager();
        try (PrintWriter w = new PrintWriter(new FileWriter(out + "/coverage.tsv"))) {
            w.println("kind\tstart\tend\tlen\tnote");
            String kind = null; long start = 0;
            for (long a = 0; a <= 0x10000; a++) {
                String k;
                if (a == 0x10000) k = "END";
                else {
                    Address ad = toAddr(a);
                    Instruction ins = lst.getInstructionContaining(ad);
                    Data d = lst.getDefinedDataContaining(ad);
                    int b = mem.getByte(ad) & 0xff;
                    if (ins != null) k = (getFunctionContaining(ad) != null) ? "code" : "ORPHAN_CODE";
                    else if (d != null) k = "data";
                    else if (b == 0xff) k = "erased";
                    else k = "UNDEFINED";
                }
                if (!k.equals(kind)) {
                    if (kind != null) w.printf("%s\t0x%05x\t0x%05x\t%d\t%n", kind, start, a - 1, a - start);
                    kind = k; start = a;
                }
            }
        }
        try (PrintWriter s = new PrintWriter(new FileWriter(out + "/strings-refs.tsv"))) {
            s.println("address\trefs_start\trefs_plus1\tstring");
            DataIterator it = lst.getDefinedData(true);
            while (it.hasNext()) {
                Data d = it.next();
                if (!d.hasStringValue()) continue;
                Address a = d.getAddress();
                int r0 = rm.getReferenceCountTo(a);
                int r1 = rm.getReferenceCountTo(a.add(1));
                s.printf("0x%05x\t%d\t%d\t%s%n", a.getOffset(), r0, r1,
                    d.getDefaultValueRepresentation().replace("\t", " "));
            }
        }
        println("CoverageExport done");
    }
}

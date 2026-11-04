// Post-analysis, pre-export: turn literal-pool words that hold addresses into
// pointer data, so the decompiler folds them and shows the named global
// (g_sys_ready) instead of the pool slot (DAT_000095c0).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.PointerDataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.Reference;

public class FixPools extends GhidraScript {
    public void run() throws Exception {
        Memory mem = currentProgram.getMemory();
        Listing lst = currentProgram.getListing();
        int made = 0, seen = 0;
        InstructionIterator it = lst.getInstructions(true);
        while (it.hasNext()) {
            Instruction ins = it.next();
            if (!ins.getMnemonicString().toLowerCase().startsWith("ldr")) continue;
            for (Reference r : ins.getReferencesFrom()) {
                if (!r.getReferenceType().isData()) continue;
                Address pool = r.getToAddress();
                if (pool.getOffset() >= 0x10000) continue;      // pools live in flash
                long v;
                try { v = mem.getInt(pool) & 0xffffffffL; } catch (Exception e) { continue; }
                boolean isPtr = (v >= 0x20000000L && v < 0x20002000L)
                             || (v >= 0x40000000L && v < 0x40100000L)
                             || (v >= 0xE000E000L && v < 0xE000F000L)
                             || (v >= 0x1400L && v < 0x10000L);
                if (!isPtr) continue;
                seen++;
                Data d = lst.getDataAt(pool);
                if (d != null && d.isPointer()) continue;
                try {
                    lst.clearCodeUnits(pool, pool.add(3), false);
                    createData(pool, PointerDataType.dataType);
                    made++;
                } catch (Exception e) {}
            }
        }
        println("FixPools: " + seen + " pool words hold addresses, " + made + " converted to pointers");
    }
}

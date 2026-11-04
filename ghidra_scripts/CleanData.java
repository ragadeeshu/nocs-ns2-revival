// Clear instructions Ghidra's analysis decoded inside pure-data regions
// (factory DSP image, flash tables, RW init data, settings page), so they cannot
// contribute bogus references. Regions established in ARCHITECTURE.md.
import ghidra.app.script.GhidraScript;
public class CleanData extends GhidraScript {
    public void run() throws Exception {
        long[][] regions = {{0x9730, 0xd3f3}, {0xfc00, 0xffff}};
        for (long[] r : regions) clearListing(toAddr(r[0]), toAddr(r[1]));
        println("CleanData: cleared DSP image/tables/rw-init and settings page");
    }
}

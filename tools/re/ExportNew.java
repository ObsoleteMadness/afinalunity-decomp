// Post-script: create functions at the given entry points (functions Ghidra's analysis missed, found by tools/src/func_extents.py)
// and decompile only those.  Run on the RetroKit project with -readOnly so the analysed project is not changed:
//   analyzeHeadless build/retrokit/sttng/ghidra_project Game -process -noanalysis -readOnly -scriptPath tools/re
//       -postScript ExportNew.java build/dos/extra_seeds.txt build/dos/extra_funcs.c
// args: seeds.txt (one hex VA per line) out.c.   Output blocks: "//==== <name> @ <addr> size <bytes>" then the C.
// @category Analysis
import java.io.*;
import java.nio.file.*;
import java.util.*;
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;

public class ExportNew extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        List<String> seeds = Files.readAllLines(Paths.get(a[0]));
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        List<Function> made = new ArrayList<>();
        for (String s : seeds) {
            s = s.trim(); if (s.isEmpty()) continue;
            Address ad = sp.getAddress(Long.parseLong(s, 16));
            Function f = getFunctionAt(ad);
            if (f == null) {
                Function c = getFunctionContaining(ad);
                disassemble(ad);
                f = createFunction(ad, null);
                if (f == null && c != null) {
                    // func_extents.py keeps a seed inside a listed function only when that "function" is an address table
                    // (FUN_00042d20 is one; the code starts at 0x42d34): drop it and retry (-readOnly: not saved)
                    println("inside " + c.getName() + ": " + s + " (removing it)");
                    currentProgram.getFunctionManager().removeFunction(c.getEntryPoint());
                    clearListing(ad, ad.add(15));
                    disassemble(ad);
                    f = createFunction(ad, null);
                }
            }
            if (f != null) made.add(f);
        }
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        int n = 0;
        try (PrintWriter w = new PrintWriter(new OutputStreamWriter(new FileOutputStream(a[1]), "UTF-8"))) {
            for (Function f : made) {
                DecompileResults res = di.decompileFunction(f, 60, monitor);
                w.println("//==== " + f.getName() + " @ " + f.getEntryPoint() + " size " + f.getBody().getNumAddresses());
                if (res != null && res.decompileCompleted()) w.println(res.getDecompiledFunction().getC());
                else w.println("// decompile failed");
                n++;
            }
            w.println("/* exported " + n + " functions */");
        }
        println("exported " + n);
    }
}

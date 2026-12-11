// Post-script: seed functions from a list, apply names, analyze, then decompile functions in ranges.
// args: funcs.txt names.txt out.c lo1-hi1,lo2-hi2,...
// @category Analysis
import java.io.*;
import java.nio.file.*;
import java.util.*;
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class SeedExport extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        List<String> seeds = Files.readAllLines(Paths.get(a[0]));
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        for (String s : seeds) {
            s = s.trim(); if (s.isEmpty()) continue;
            Address ad = sp.getAddress(Long.parseLong(s, 16));
            disassemble(ad);
            if (getFunctionAt(ad) == null) createFunction(ad, null);
        }
        if (Files.exists(Paths.get(a[1]))) {
            for (String l : Files.readAllLines(Paths.get(a[1]))) {
                String[] p = l.trim().split("\\s+");
                if (p.length < 2 || p[0].startsWith("#")) continue;
                Address ad = sp.getAddress(Long.parseLong(p[0], 16));
                Function f = getFunctionAt(ad);
                if (f != null) f.setName(p[1], SourceType.USER_DEFINED);
                else createLabel(ad, p[1], true);
            }
        }
        analyzeAll(currentProgram);
        List<long[]> ranges = new ArrayList<>();
        for (String r : a[3].split(",")) {
            String[] x = r.split("-");
            ranges.add(new long[]{Long.parseLong(x[0], 16), Long.parseLong(x[1], 16)});
        }
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        int n = 0;
        try (PrintWriter w = new PrintWriter(new OutputStreamWriter(new FileOutputStream(a[2]), "UTF-8"))) {
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                long off = f.getEntryPoint().getOffset();
                boolean in = false;
                for (long[] r : ranges) if (off >= r[0] && off < r[1]) in = true;
                if (!in) continue;
                DecompileResults res = di.decompileFunction(f, 60, monitor);
                w.println("//==== " + f.getName() + " @ " + f.getEntryPoint());
                if (res != null && res.decompileCompleted()) w.println(res.getDecompiledFunction().getC());
                else w.println("// decompile failed");
                n++;
            }
            w.println("/* exported " + n + " functions */");
        }
        println("exported " + n);
    }
}

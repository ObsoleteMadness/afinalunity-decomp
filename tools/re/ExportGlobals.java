// Export the data type of every defined data item (global) with a pointer or composite type: <hex address> <label> <type name> <length>.
// Usage (headless, -process -noanalysis): ExportGlobals.java <out.tsv>
// The decompile reads such globals as `DAT_0018ee94->field106_0xb0`; src/include/globals.h only has `undefined4`, so the recompile cannot
// compile those accesses.  tools/src/draft_trek.py retypes the globals from this file.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;

public class ExportGlobals extends GhidraScript {
    public void run() throws Exception {
        String out = getScriptArgs()[0];
        int n = 0;
        try (PrintWriter w = new PrintWriter(out, "UTF-8")) {
            DataIterator it = currentProgram.getListing().getDefinedData(true);
            while (it.hasNext() && !monitor.isCancelled()) {
                Data d = it.next();
                DataType t = d.getDataType();
                if (!(t instanceof Pointer || t instanceof Composite || t instanceof Array || t instanceof TypeDef)) continue;
                Symbol s = currentProgram.getSymbolTable().getPrimarySymbol(d.getAddress());
                String name = s == null ? "" : s.getName();
                w.println(d.getAddress().toString() + "\t" + name + "\t" + t.getDisplayName() + "\t" + d.getLength());
                n++;
            }
        }
        println("ExportGlobals: " + n);
    }
}

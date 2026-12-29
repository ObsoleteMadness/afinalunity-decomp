// Gives the functions and variables of STTNG.OVL their names, descriptions and simple types, from tools/re/symbols.tsv.
//
// In Ghidra: import build/re/flat.bin (made by tools/re/le_loader.py) as Raw Binary, x86:LE:32:default, base address 10000; add tools/re to
// the script directories (Window > Script Manager > Manage Script Directories) and run this script before or after the analysis.
// Without a window: tools/re/ghidra.py, see tools/re/README.md.  It can be run again after symbols.tsv has changed.
// Names you gave yourself at other addresses stay; at an address in the list the list wins.
// args (optional): symbols.tsv
// @category STTNG
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ImportSymbols extends GhidraScript {
    int functions, names, data, failed;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File file = args.length > 0 ? new File(args[0]) : new File(getSourceFile().getParentFile().getFile(false), "symbols.tsv");
        if (!file.exists()) file = askFile("The list of names: tools/re/symbols.tsv", "Use it");
        List<String[]> rows = new ArrayList<>();
        for (String line : Files.readAllLines(file.toPath(), StandardCharsets.UTF_8)) {
            if (line.isEmpty() || line.startsWith("#") || line.startsWith("va\t")) continue;
            rows.add(line.split("\t", -1));
        }
        if (!isOurProgram()) return;
        for (String[] r : rows) {
            if (monitor.isCancelled()) return;
            if (r[1].equals("function")) disassemble(toAddr(Long.parseLong(r[0], 16)));
        }
        for (String[] r : rows) {
            if (monitor.isCancelled()) return;
            Address at = toAddr(Long.parseLong(r[0], 16));
            try {
                if (r[1].equals("function")) function(at, r); else variable(at, r);
            } catch (Exception e) {
                failed++; println(r[0] + " " + r[2] + ": " + e.getMessage());
            }
        }
        println(functions + " functions, " + data + " variables and labels, " + names + " names set, " + failed + " failed");
    }

    /** The edition matters: addresses of the June and the German program are different. */
    boolean isOurProgram() throws Exception {
        String text = "Couldn't load object";
        Address found = find(toAddr(0xf0000L), text.getBytes(StandardCharsets.US_ASCII));
        long expected = OBJECT_TEXT;
        if (found != null && found.getOffset() == expected) return true;
        String problem = "This does not look like STTNG.OVL 1.01a loaded at 0x10000 (a text is at " + found + " instead of " + Long.toHexString(expected)
            + "). Compare the file with tools/re/checksums.tsv.";
        println(problem);
        return !isRunningHeadless() && askYesNo("Another program?", problem + "\nUse the names all the same?");
    }
    static final long OBJECT_TEXT = 0xfe1cfL;

    void function(Address at, String[] r) throws Exception {
        Function f = getFunctionAt(at);
        if (f == null) f = createFunction(at, null);
        if (f == null) {
            // the analysis made this place part of the function before it
            Function before = getFunctionContaining(at);
            if (before != null && !before.getEntryPoint().equals(at)) {
                before.setBody(before.getBody().subtract(new AddressSet(at, before.getBody().getMaxAddress())));
                f = createFunction(at, null);
            }
        }
        if (f == null) { variable(at, r); return; }     // a second entrance into a function: only a label
        functions++;
        if (!r[2].isEmpty()) { rename(f.getSymbol(), r[2]); names++; }
        String comment = String.join("\n", nonEmpty(r[4], r[5], r[3].isEmpty() ? "" : "Source: " + r[3]));
        if (!comment.isEmpty()) f.setComment(comment);
    }

    void variable(Address at, String[] r) throws Exception {
        SymbolTable table = currentProgram.getSymbolTable();
        Symbol symbol = table.getPrimarySymbol(at);
        if (symbol == null || symbol.getSource() == SourceType.DEFAULT) symbol = createLabel(at, plain(r[2]), true, SourceType.IMPORTED);
        else rename(symbol, r[2]);
        data++; names++;
        DataType type = r[1].equals("data") ? simple(r[4]) : null;
        Data there = getDataAt(at);
        if (type != null && (there == null || !there.isDefined())) {
            try { createData(at, type); } catch (Exception e) { }     // part of something else: the name is what counts
        }
        String comment = String.join("; ", nonEmpty(r[4], r[5]));
        if (!comment.isEmpty()) setEOLComment(at, comment);
    }

    /** `Class::name` goes into the class's namespace. */
    void rename(Symbol symbol, String name) throws Exception {
        int split = name.startsWith("W?") ? -1 : name.lastIndexOf("::");
        Namespace space = currentProgram.getGlobalNamespace();
        if (split > 0) {
            String owner = name.substring(0, split);
            SymbolTable table = currentProgram.getSymbolTable();
            Namespace old = table.getNamespace(owner, space);
            space = old != null ? old : table.createClass(space, owner, SourceType.IMPORTED);
            name = name.substring(split + 2);
        }
        symbol.setNameAndNamespace(plain(name), space, SourceType.IMPORTED);
    }

    static String plain(String name) { return name.replace(' ', '_'); }

    static List<String> nonEmpty(String... parts) {
        List<String> l = new ArrayList<>();
        for (String p : parts) if (!p.isEmpty()) l.add(p);
        return l;
    }

    /** Ghidra's type for a plain number or a pointer; null for the others (their names are in the comment, their layouts in src/include). */
    static DataType simple(String type) {
        String t = type.replace("const ", "").replace("volatile ", "").trim();
        if (t.contains("[") || t.contains("(")) return null;
        if (t.endsWith("*")) return PointerDataType.dataType;
        switch (t) {
            case "int": case "long": return IntegerDataType.dataType;
            case "unsigned": case "unsigned int": case "uint": case "ulong": case "unsigned long": return UnsignedIntegerDataType.dataType;
            case "short": return ShortDataType.dataType;
            case "ushort": case "unsigned short": return UnsignedShortDataType.dataType;
            case "uchar": case "unsigned char": return UnsignedCharDataType.dataType;
            case "char": case "signed char": return CharDataType.dataType;
            case "float": return FloatDataType.dataType;
            case "double": return DoubleDataType.dataType;
            default: return null;
        }
    }
}

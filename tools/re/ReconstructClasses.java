// Recover the game's C++ classes in a binary that has no RTTI and no virtual methods (STTNG.OVL).
// Evidence used: every allocation passes a type tag and a size to the game's allocator (sprite_276ec(size, "tag", file, line)).
// 1. one class per tag with a constant size; known layouts and names come from tools/re/classes.txt
// 2. the allocation result types globals, returns and call arguments; repeated rounds carry the pointer type into callees
// 3. field accesses found by Ghidra's FillOutStructureHelper are added to the class
// 4. functions whose first argument is a class pointer become members of that class (parameter "this")
// args: classes.txt outdir [alloc codeLo codeEnd exportEnd dataLo]   (hex; defaults are STTNG.OVL)
//                                     -> outdir/classes.h, outdir/all.cpp, outdir/funcs.tsv
// The Mac PPC build uses the same allocator and tags:  ... classes.txt build/mac 189c80 100000 1d53f8 1d53f8 10000000
// @category Analysis
import java.io.*;
import java.nio.file.*;
import java.util.*;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.component.DecompilerUtils;
import ghidra.app.decompiler.util.FillOutStructureHelper;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;

public class ReconstructClasses extends GhidraScript {
    long ALLOC = 0x276ecL;          // sprite_276ec(size, tag, __FILE__, __LINE__) [dec]
    long CODE_LO = 0;               // start of the game code
    long CODE_END = 0xb0a00L;       // DOS: Watcom C runtime from here on
    long EXPORT_END = 0xf0000L;     // functions below this are exported
    long DATA_LO = 0xf0000L;        // globals live at or above this
    static final int ROUNDS = 4;

    static class Cls { String name; int size; Structure dt; GhidraClass ns; Set<String> tags = new TreeSet<>(); Set<String> globals = new TreeSet<>(); }
    final Map<String, Cls> classes = new TreeMap<>();
    final Map<String, String> tagName = new HashMap<>();
    DecompInterface di;
    CategoryPath cat = new CategoryPath("/classes");

    DecompileResults decompile(Function f) { return di.decompileFunction(f, 60, monitor); }

    String cstr(long a) throws Exception {
        StringBuilder s = new StringBuilder();
        Address ad = toAddr(a);
        for (int i = 0; i < 40; i++) { byte c = getByte(ad.add(i)); if (c == 0) return s.toString(); if (c < 32 || c > 126) return null; s.append((char) c); }
        return null;
    }

    static String camel(String tag) {
        StringBuilder s = new StringBuilder(); boolean up = true;
        for (char c : tag.toCharArray()) {
            if (!Character.isLetterOrDigit(c)) { up = true; continue; }
            s.append(up ? Character.toUpperCase(c) : c); up = false;
        }
        if (s.length() == 0 || Character.isDigit(s.charAt(0))) s.insert(0, 'T');
        return s.toString();
    }

    Cls cls(String name, int size) throws Exception {
        Cls c = classes.get(name);
        if (c != null) return c;
        c = new Cls(); c.name = name; c.size = size;
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        c.dt = (Structure) dtm.addDataType(new StructureDataType(cat, name, size), DataTypeConflictHandler.REPLACE_HANDLER);
        SymbolTable st = currentProgram.getSymbolTable();
        Namespace ns = st.getNamespace(name, currentProgram.getGlobalNamespace());
        c.ns = ns instanceof GhidraClass ? (GhidraClass) ns : ns == null ? st.createClass(currentProgram.getGlobalNamespace(), name, SourceType.ANALYSIS) : st.convertNamespaceToClass(ns);
        classes.put(name, c);
        return c;
    }

    DataType type(String t) {
        switch (t) {
            case "u8": return ByteDataType.dataType; case "s8": return SignedByteDataType.dataType; case "char": return CharDataType.dataType;
            case "u16": return WordDataType.dataType; case "s16": return ShortDataType.dataType;
            case "u32": return DWordDataType.dataType; case "s32": return IntegerDataType.dataType;
            case "ptr": return new PointerDataType(VoidDataType.dataType); case "str": return new PointerDataType(CharDataType.dataType);
        }
        if (t.startsWith("char[")) return new ArrayDataType(CharDataType.dataType, Integer.parseInt(t.substring(5, t.length() - 1)), 1);
        if (t.endsWith("*") && classes.containsKey(t.substring(0, t.length() - 1))) return new PointerDataType(classes.get(t.substring(0, t.length() - 1)).dt);
        return Undefined4DataType.dataType;
    }

    /** classes.txt:  class NAME SIZE [tag=TAG] / field OFFSET TYPE NAME / global HEXADDR NAME / this HEXFUNC */
    void loadKnown(String path) throws Exception {
        List<String[]> fields = new ArrayList<>(), globals = new ArrayList<>(), members = new ArrayList<>();
        Cls cur = null;
        for (String line : Files.readAllLines(Paths.get(path))) {
            String[] p = line.split("#")[0].trim().split("\\s+");
            if (p.length < 2) continue;
            if (p[0].equals("alias")) {              // tag -> class name only; size comes from the binary
                for (int i = 2; i < p.length; i++) if (p[i].startsWith("tag=")) tagName.put(p[i].substring(4).replace('_', ' '), p[1]);
            } else if (p[0].equals("class")) {
                cur = cls(p[1], Integer.decode(p[2]));
                for (int i = 3; i < p.length; i++) if (p[i].startsWith("tag=")) tagName.put(p[i].substring(4).replace('_', ' '), cur.name);
            } else if (p[0].equals("field")) fields.add(new String[]{cur.name, p[1], p[2], p[3]});
            else if (p[0].equals("global")) globals.add(new String[]{cur.name, p[1], p[2]});
            else if (p[0].equals("this")) members.add(new String[]{cur.name, p[1]});
        }
        for (String[] f : fields) {
            Cls c = classes.get(f[0]); DataType t = type(f[2]);
            c.dt.replaceAtOffset(Integer.decode(f[1]), t, t.getLength(), f[3], null);
        }
        for (String[] g : globals) typeGlobal(toAddr(Long.parseLong(g[1], 16)), classes.get(g[0]), g[2]);
        for (String[] m : members) { Function f = getFunctionAt(toAddr(Long.parseLong(m[1], 16))); if (f != null) typeParam(f, 0, classes.get(m[0])); }
    }

    void typeGlobal(Address a, Cls c, String name) {
        if (a.getOffset() < DATA_LO || c.globals.contains(a.toString())) return;
        try {
            clearListing(a, a.add(3));
            createData(a, new PointerDataType(c.dt));
            createLabel(a, name != null ? name : "g_" + c.name + "_" + Long.toHexString(a.getOffset()), true, SourceType.USER_DEFINED);
            c.globals.add(a.toString());
        } catch (Exception e) { println("global " + a + ": " + e.getMessage()); }
    }

    boolean isClassPtr(DataType t) { return classOf(t) != null; }
    Cls classOf(DataType t) {
        while (t instanceof TypeDef) t = ((TypeDef) t).getBaseDataType();
        if (!(t instanceof Pointer)) return null;
        DataType b = ((Pointer) t).getDataType();
        if (b == null || !b.getCategoryPath().equals(cat)) return null;
        return classes.get(b.getName());
    }

    boolean typeParam(Function f, int i, Cls c) {
        try {
            if (f.getParameterCount() <= i) {
                DecompileResults r = decompile(f);
                if (r == null || r.getHighFunction() == null) return false;
                HighFunctionDBUtil.commitParamsToDatabase(r.getHighFunction(), true, HighFunctionDBUtil.ReturnCommitOption.NO_COMMIT, SourceType.ANALYSIS);
            }
            if (f.getParameterCount() <= i) return false;
            Parameter p = f.getParameter(i);
            if (isClassPtr(p.getDataType()) || p.getLength() != 4) return false;
            p.setDataType(new PointerDataType(c.dt), SourceType.USER_DEFINED);
            return true;
        } catch (Exception e) { println("param " + f.getName() + ": " + e.getMessage()); return false; }
    }

    /** Where does the value `v` (an allocation result) go? Types the global it is stored to and reports whether it is returned. */
    boolean follow(Varnode v, Cls c, int depth) {
        boolean returned = false;
        if (v == null || depth > 4) return false;
        if (v.getAddress().isMemoryAddress() && v.isAddrTied()) typeGlobal(v.getAddress(), c, null);
        Iterator<PcodeOp> it = v.getDescendants();
        while (it.hasNext()) {
            PcodeOp op = it.next();
            if (op.getOpcode() == PcodeOp.RETURN) returned = true;
            else if (op.getOpcode() == PcodeOp.COPY || op.getOpcode() == PcodeOp.CAST || op.getOpcode() == PcodeOp.MULTIEQUAL || op.getOpcode() == PcodeOp.INDIRECT)
                returned |= follow(op.getOutput(), c, depth + 1);
        }
        return returned;
    }

    List<Function> gameFunctions() {
        List<Function> l = new ArrayList<>();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            long off = f.getEntryPoint().getOffset();
            if (off >= CODE_LO && off < CODE_END) l.add(f);
        }
        return l;
    }

    void allocations() throws Exception {
        Function alloc = getFunctionAt(toAddr(ALLOC));
        Set<Function> callers = new LinkedHashSet<>();
        for (Reference r : getReferencesTo(toAddr(ALLOC))) { Function f = getFunctionContaining(r.getFromAddress()); if (f != null) callers.add(f); }
        println("allocator " + alloc.getName() + ": " + callers.size() + " calling functions");
        for (Function f : callers) {
            DecompileResults r = decompile(f);
            if (r == null || r.getHighFunction() == null) continue;
            Iterator<PcodeOpAST> ops = r.getHighFunction().getPcodeOps();
            while (ops.hasNext()) {
                PcodeOpAST op = ops.next();
                if (op.getOpcode() != PcodeOp.CALL || op.getInput(0).getOffset() != ALLOC || op.getNumInputs() < 3) continue;
                Varnode sz = op.getInput(1), tg = op.getInput(2);
                while (tg.getDef() != null && (tg.getDef().getOpcode() == PcodeOp.COPY || tg.getDef().getOpcode() == PcodeOp.CAST)) tg = tg.getDef().getInput(0);
                if (tg.getDef() != null && tg.getDef().getOpcode() == PcodeOp.PTRSUB) tg = tg.getDef().getInput(1);
                long ta = tg.isConstant() ? tg.getOffset() : tg.getAddress().getOffset();
                // PPC passes the tag through a TOC slot: a global that holds the string's address
                if (!tg.isConstant() && tg.getAddress().isMemoryAddress()) ta = getInt(tg.getAddress()) & 0xffffffffL;
                if (ta < DATA_LO || !currentProgram.getMemory().contains(toAddr(ta)) || !sz.isConstant()) continue;
                String tag = cstr(ta);
                if (tag == null || tag.length() < 2) continue;
                int size = (int) sz.getOffset();
                if (size < 4 || size > 0x400) continue;              // larger blocks are buffers, not objects
                String name = tagName.getOrDefault(tag, camel(tag));
                Cls c = classes.get(name);
                if (c != null && c.size != size) continue;           // same tag, different size: a buffer
                c = cls(name, size); c.tags.add(tag);
                if (op.getOutput() != null && follow(op.getOutput(), c, 0)) f.setReturnType(new PointerDataType(c.dt), SourceType.USER_DEFINED);
            }
        }
    }

    /** One round: every call argument or return value that already has a class type types the other side. */
    int propagate() throws Exception {
        Map<String, Map<Cls, Integer>> votes = new HashMap<>();
        Map<String, Function> fn = new HashMap<>();
        Map<String, Integer> idx = new HashMap<>();
        int changed = 0;
        for (Function f : gameFunctions()) {
            monitor.checkCancelled();
            DecompileResults r = decompile(f);
            if (r == null || r.getHighFunction() == null) continue;
            HighFunction h = r.getHighFunction();
            Iterator<PcodeOpAST> ops = h.getPcodeOps();
            while (ops.hasNext()) {
                PcodeOpAST op = ops.next();
                if (op.getOpcode() == PcodeOp.RETURN && op.getNumInputs() > 1) {
                    HighVariable v = op.getInput(1).getHigh();
                    Cls c = v == null ? null : classOf(v.getDataType());
                    if (c != null && !isClassPtr(f.getReturnType())) { f.setReturnType(new PointerDataType(c.dt), SourceType.USER_DEFINED); changed++; }
                }
                if (op.getOpcode() != PcodeOp.CALL) continue;
                Function g = getFunctionAt(op.getInput(0).getAddress());
                if (g == null || g.getEntryPoint().getOffset() >= CODE_END || g.getEntryPoint().getOffset() == ALLOC) continue;
                for (int i = 1; i < op.getNumInputs(); i++) {
                    HighVariable v = op.getInput(i).getHigh();
                    Cls c = v == null ? null : classOf(v.getDataType());
                    if (c == null) continue;
                    String key = g.getEntryPoint() + "#" + (i - 1);
                    fn.put(key, g); idx.put(key, i - 1);
                    votes.computeIfAbsent(key, k -> new HashMap<>()).merge(c, 1, Integer::sum);
                }
            }
        }
        for (Map.Entry<String, Map<Cls, Integer>> e : votes.entrySet()) {
            if (e.getValue().size() != 1) continue;          // callers disagree: a generic helper (list, memory)
            if (typeParam(fn.get(e.getKey()), idx.get(e.getKey()), e.getValue().keySet().iterator().next())) changed++;
        }
        return changed;
    }

    /** Add the fields each typed pointer parameter actually touches. */
    void fillFields() throws Exception {
        for (Function f : gameFunctions()) {
            List<Integer> typed = new ArrayList<>();
            for (int i = 0; i < f.getParameterCount(); i++) if (f.getParameter(i) != null && isClassPtr(f.getParameter(i).getDataType())) typed.add(i);
            if (typed.isEmpty()) continue;
            monitor.checkCancelled();
            DecompileResults r = decompile(f);
            if (r == null || r.getHighFunction() == null) continue;
            LocalSymbolMap lsm = r.getHighFunction().getLocalSymbolMap();
            for (int i : typed) {
                if (i >= lsm.getNumParams()) continue;
                HighVariable v = lsm.getParam(i);
                Cls c = classOf(f.getParameter(i).getDataType());
                if (v == null || c == null) continue;
                try {
                    FillOutStructureHelper h = new FillOutStructureHelper(currentProgram, monitor);
                    Structure s = h.processStructure(v, f, false, false, di);
                    if (s == null) continue;
                    for (DataTypeComponent d : s.getDefinedComponents()) {
                        int off = d.getOffset(), len = d.getLength();
                        if (off < 0 || off + len > c.size) continue;
                        boolean free = true;
                        for (int k = off; k < off + len && free; k++) {
                            DataTypeComponent old = c.dt.getComponentContaining(k);
                            free = old == null || old.getDataType() == DataType.DEFAULT;
                        }
                        if (free) c.dt.replaceAtOffset(off, d.getDataType(), len, String.format("f_%02x", off), null);
                    }
                } catch (Exception e) { println("fields " + f.getName() + ": " + e.getMessage()); }
            }
        }
    }

    Map<Function, Cls> members() {
        Map<Function, Cls> m = new LinkedHashMap<>();
        for (Function f : gameFunctions()) {
            if (f.getParameterCount() == 0 || f.getParameter(0) == null) continue;
            Cls c = classOf(f.getParameter(0).getDataType());
            if (c == null) continue;
            try { f.setParentNamespace(c.ns); f.getParameter(0).setName("this", SourceType.USER_DEFINED); }
            catch (Exception e) { println("member " + f.getName() + ": " + e.getMessage()); }
            m.put(f, c);
        }
        return m;
    }

    void export(String dir, Map<Function, Cls> members) throws Exception {
        try (PrintWriter h = new PrintWriter(new FileWriter(dir + "/classes.h"))) {
            h.println("/** @file classes.h\n *  @brief C++ classes of " + currentProgram.getName() + " recovered by tools/re/ReconstructClasses.java (names = allocator tags or tools/re/classes.txt). */");
            h.println("#pragma once");
            for (Cls c : classes.values()) h.println("class " + c.name + ";");
            for (Cls c : classes.values()) {
                h.printf("%n/** @brief Allocator tag%s: %s. sizeof = 0x%x. Globals: %s */%n", c.tags.size() == 1 ? "" : "s", c.tags.isEmpty() ? "(named in classes.txt)" : String.join(", ", c.tags), c.size, c.globals);
                h.println("class " + c.name + " {\npublic:");
                int pad = 0, start = 0;
                for (int off = 0; off < c.size; ) {
                    DataTypeComponent d = c.dt.getComponentContaining(off);
                    if (d == null || d.getDataType() == DataType.DEFAULT) { if (pad == 0) start = off; pad++; off++; continue; }
                    if (pad > 0) { h.printf("    uint8_t _pad_%02x[0x%x];%n", start, pad); pad = 0; }
                    DataType t = d.getDataType(); String nm = d.getFieldName() != null ? d.getFieldName() : String.format("f_%02x", d.getOffset());
                    if (t instanceof Array) h.printf("    %s %s[%d];  // +0x%02x%n", ((Array) t).getDataType().getDisplayName(), nm, ((Array) t).getNumElements(), d.getOffset());
                    else h.printf("    %s %s;  // +0x%02x%n", t.getDisplayName().replace(" *", "*"), nm, d.getOffset());
                    off += d.getLength();
                }
                if (pad > 0) h.printf("    uint8_t _pad_%02x[0x%x];%n", start, pad);
                List<String> ms = new ArrayList<>();
                for (Map.Entry<Function, Cls> e : members.entrySet()) if (e.getValue() == c) ms.add(String.format("    void %s();  // 0x%05x", e.getKey().getName(), e.getKey().getEntryPoint().getOffset()));
                if (!ms.isEmpty()) { h.println(); for (String s : ms) h.println(s); }
                h.println("};");
            }
        }
        try (PrintWriter t = new PrintWriter(new FileWriter(dir + "/funcs.tsv"));
             PrintWriter w = new PrintWriter(new OutputStreamWriter(new FileOutputStream(dir + "/all.cpp"), "UTF-8"))) {
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                long off = f.getEntryPoint().getOffset();
                if (off < CODE_LO || off >= EXPORT_END) continue;
                t.println(Long.toHexString(off) + "\t" + f.getBody().getNumAddresses() + "\t" + f.getName());
                Cls c = members.get(f);
                w.println("//==== " + Long.toHexString(off) + " " + (c == null ? "" : c.name + "::") + f.getName());
                DecompileResults r = decompile(f);
                if (r != null && r.decompileCompleted()) w.println(r.getDecompiledFunction().getC());
                else w.println("// decompile failed");
            }
        }
    }

    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        if (a.length > 2) {
            ALLOC = Long.parseLong(a[2], 16); CODE_LO = Long.parseLong(a[3], 16); CODE_END = Long.parseLong(a[4], 16);
            EXPORT_END = Long.parseLong(a[5], 16); DATA_LO = Long.parseLong(a[6], 16);
        }
        di = new DecompInterface();
        DecompileOptions o = new DecompileOptions();
        di.setOptions(o);
        di.openProgram(currentProgram);
        loadKnown(a[0]);
        allocations();
        println("classes: " + classes.size());
        for (int round = 1; round <= ROUNDS; round++) {
            di.flushCache();
            int n = propagate();
            println("round " + round + ": " + n + " types set");
            if (n == 0) break;
        }
        di.flushCache();
        fillFields();
        di.flushCache();
        Map<Function, Cls> m = members();
        println("member functions: " + m.size());
        di.flushCache();
        export(a[1], m);
        println("exported");
    }
}

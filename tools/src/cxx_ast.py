"""cxx_ast.py: a small parser for the C++ subset used in trek/, with types, for source rewriting (used by structify.py).

Parses function bodies into expression trees that remember their source span, knows the layout of every struct in the headers and
the file, and evaluates expression types.  Anything it does not understand has type None and is left alone."""
import collections, pathlib, re

BASE = {"void": 0, "char": 1, "signed char": 1, "unsigned char": 1, "short": 2, "unsigned short": 2, "int": 4, "unsigned int": 4,
        "long": 4, "unsigned long": 4, "float": 4, "double": 8, "long double": 8}
ALIAS = {"undefined": "unsigned char", "undefined1": "unsigned char", "byte": "unsigned char", "uint8_t": "unsigned char", "bool": "unsigned char",
         "sbyte": "signed char", "undefined2": "unsigned short", "ushort": "unsigned short", "word": "unsigned short", "uint": "unsigned int",
         "undefined4": "unsigned long", "ulong": "unsigned long", "dword": "unsigned long", "uint32_t": "unsigned long", "uint16_t": "unsigned short",
         "size_t": "unsigned int", "unsigned": "unsigned int", "code": "code"}
WORDS = {"unsigned", "signed", "int", "char", "short", "long", "float", "double", "void", "const", "volatile", "struct", "class", "enum"}

def blank(t):
    """Comments, strings and character constants replaced by blanks of the same length (strings keep their quotes)."""
    def f(m):
        s = m[0]
        if s[0] == '"': return '"' + re.sub(r"[^\n]", "_", s[1:-1]) + '"'
        if s[0] == "'": return "'" + "_" * (len(s) - 2) + "'"
        return re.sub(r"[^\n]", " ", s)
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', f, t, flags=re.S)

def nopp(b):
    return re.sub(r"^[ \t]*#(?:[^\n]*\\\r?\n)*[^\n]*", lambda m: re.sub(r"[^\n]", " ", m[0]), b, flags=re.M)

class Types:
    """Struct layouts, typedefs and enums (pack(1), 32-bit flat model)."""
    def __init__(self):
        self.structs = {}; self.typedefs = dict(ALIAS); self.enums = set(); self.kind = {}; self.names = set(); self.alias = {}; self.esize = {}
    def copy(self):
        n = Types(); n.structs = dict(self.structs); n.typedefs = dict(self.typedefs); n.enums = set(self.enums); n.kind = dict(self.kind); n.names = set(self.names); n.alias = dict(self.alias); n.esize = dict(self.esize)
        return n
    def is_type(self, w):
        return w in WORDS or w in self.typedefs or w in self.structs or w in self.enums or w in self.names
    def norm(self, t):
        """Canonical spelling: 'T', 'T *', 'T[3]'; typedefs of scalar types resolved."""
        if t is None: return None
        m = re.match(r"^(.*?)\s*((?:\*|\[|\]|\w+(?=\])|\s)*)$", t.strip()) if "[" in t else None
        arr = ""
        if "[" in t: i = t.index("["); arr = t[i:].replace(" ", ""); t = t[:i]
        stars = t.count("*"); amp = "&" in t
        ws = [w for w in re.findall(r"\w+", t.replace("*", " ").replace("&", " ")) if w not in ("const", "volatile", "struct", "class", "enum", "static", "extern", "register", "__far", "__near", "near", "far", "inline", "__cdecl", "__pascal")]
        if not ws: return None
        s = " ".join(ws)
        if s in self.alias: return self._mk(self.alias[s], stars, arr)
        if len(ws) == 1 and s in self.typedefs and s not in self.structs and s not in ("unsigned", "signed"):
            r = self.typedefs[s]
            if r.split()[-1] != s:
                r = self.norm(r)
                if r is None: return None
                if "[" in r and not stars: return r + arr
                return self._mk(r, stars, arr)
        if set(ws) <= {"unsigned", "signed", "int", "char", "short", "long", "double", "float", "void"}:
            u = "unsigned" in ws; sg = "signed" in ws
            for k in ("char", "short", "long", "float", "double", "void"):
                if k in ws: break
            else: k = "int"
            if k == "long" and "double" in ws: k = "double"; u = False
            s = ("unsigned " if u else "signed " if sg and k == "char" else "") + k
        return self._mk(s, stars, arr)
    def _mk(self, s, stars, arr):
        k = s.count("*"); s = s.replace("*", "").strip()
        return s + (" " + "*" * (k + stars) if k + stars else "") + arr
    def ptr(self, t):
        t = self.norm(t)
        if t is None: return None
        if "[" in t: return self.deref(t, True)
        return self._mk(t, 1, "")
    def deref(self, t, keep=False):
        if t is None: return None
        if "[" in t:
            b, rest = t.split("[", 1); rest = rest.split("]", 1)[1]
            r = b.strip() + rest
            return (self.ptr(r) if "[" not in r else r + "*") if keep else r
        if t.endswith("*"): return t[:-1].strip()
        return None
    def isptr(self, t): return bool(t) and (t.endswith("*") or "[" in t)
    def isint(self, t): return t in ("char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int", "long", "unsigned long") or t in self.enums
    def isfloat(self, t): return t in ("float", "double")
    def size(self, t):
        t = self.norm(t)
        if t is None: return None
        if "[" in t:
            b, rest = t.split("[", 1); n, rest = rest.split("]", 1); s = self.size(b + rest)
            try: return s * int(n, 0)
            except (ValueError, TypeError): return None
        if t.endswith("*"): return 4
        if t in BASE: return BASE[t]
        if t in self.enums: return self.esize.get(t, 4)
        s = self.structs.get(t)
        return s["size"] if s else None
    # ---- parsing declarations
    def load(self, text):
        b = nopp(blank(text))
        for m in re.finditer(r"\b(struct|class|union)\s+(\w+)\s*;", b): self.names.add(m[2]); self.kind.setdefault(m[2], m[1])
        for m in re.finditer(r"\benum\s+(\w+)\s*\{", b):
            self.enums.add(m[1]); v = -1; V = [0]; env = {}
            for x in b[m.end():match(b, m.end() - 1)].split(","):       # Watcom C++ gives an enum the smallest type that holds its values
                q = re.match(r"\s*(\w+)\s*(?:=\s*(.*?)\s*)?$", x, re.S)
                if not q: continue
                try: v = eval(q[2], {"__builtins__": {}}, env) if q[2] else v + 1
                except Exception: v = 0x10000
                env[q[1]] = v; V.append(v)
            lo, hi = min(V), max(V); self.esize[m[1]] = 1 if hi < 256 and lo >= 0 or hi < 128 and lo >= -128 else 2 if hi < 65536 and lo >= 0 or hi < 32768 and lo >= -32768 else 4
        for m in re.finditer(r"\btypedef\s+([\w ]+?[\s\*]+)(\w+)\s*((?:\[\w+\])*)\s*;", b): self.typedefs[m[2]] = m[1].strip() + m[3]
        for m in re.finditer(r"\btypedef\s+[^;{}()]*\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)\s*\([^;]*\)\s*;", b): self.typedefs[m[1]] = "code *"
        i = 0
        rx = re.compile(r"\b(struct|class|union)\s+(\w+)\s*(?::\s*(?:public\s+)?(\w+)\s*)?\{")
        while True:
            m = rx.search(b, i)
            if not m: break
            e = match(b, m.end() - 1)
            self.kind[m[2]] = m[1]; self.names.add(m[2])
            self.structs[m[2]] = self.layout(b[m.end():e], m[1] == "union", m[3])
            t = re.match(r"\s*(\w+)\s*;", b[e + 1:])
            if t and b[max(0, m.start() - 9):m.start()].strip().endswith("typedef"): self.typedefs[t[1]] = m[2]
            i = m.end()
    def layout(self, body, union=False, basecls=None):
        fields = []; off = 0; big = 0
        if basecls and basecls in self.structs: fields = list(self.structs[basecls]["fields"]); off = self.structs[basecls]["size"] or 0
        i = 0; bits = None; ok = True
        while i < len(body):
            m = re.match(r"\s+|(?:public|private|protected)\s*:", body[i:])
            if m and m.end(): i += m.end(); continue
            m = re.match(r"(struct|union|class)\s*(\w*)\s*\{", body[i:])
            if m:
                e = match(body, i + m.end() - 1); sub = self.layout(body[i + m.end():e], m[1] == "union")
                q = re.match(r"\s*(\w*)\s*((?:\[\w+\])*)\s*;", body[e + 1:])
                if not q: ok = False; break
                nm = m[2] or "$anon%d" % (len(self.structs) + 1)
                self.structs[nm] = sub; self.names.add(nm)
                if q[1]: fields.append((0 if union else off, q[1], self.norm(nm + q[2])))
                else: fields += [((0 if union else off) + o, n, t) for o, n, t in sub["fields"]]
                s = (sub["size"] or 0)
                for d in re.findall(r"\[(\w+)\]", q[2]): s *= int(d, 0)
                big = max(big, s); off = off if union else off + s; i = e + 1 + q.end(); bits = None; continue
            j = scan(body, i, ";{")
            if j < 0: break
            d = body[i:j]
            if body[j] == "{":                                  # a member function with a body
                i = match(body, j) + 1; continue
            i = j + 1
            if "(" in d:
                q = re.match(r"[^()]*\(\s*\*\s*(\w+)\s*\)\s*\(", d)
                if q and not d.strip().startswith("static"): fields.append((0 if union else off, q[1], "code *")); off += 0 if union else 4; big = max(big, 4)
                continue
            if not d.strip() or re.match(r"\s*(static|typedef|enum|friend)\b", d): continue
            m = re.match(r"\s*((?:(?:const|unsigned|signed|struct|class|volatile|enum)\s+)*\w+(?:\s+(?:int|char|short|long)\b)*)(.*)$", d, re.S)
            if not m: ok = False; continue
            base, rest = m[1], m[2]
            q = re.match(r"^((?:\w+\s+)*(?:unsigned|signed|const unsigned))\s+(\w+)$", base)
            if q and q[2] not in WORDS and re.match(r"\s*(,|\[|:|$)", rest): base = q[1]; rest = q[2] + rest      # `unsigned count`
            for dc in rest.split(","):
                q = re.match(r"\s*((?:\*|\s|const)*)(\w*)\s*((?:\[[^\]]*\])*)\s*(?::\s*(\d+))?\s*$", dc)
                if not q: ok = False; continue
                if q[4]:
                    w = int(q[4]); us = self.size(self.norm(base)) or 4
                    if bits is None or bits + w > us * 8: bits = 0; bo = off; off += us; big = max(big, us)
                    fields.append((bo, q[2], "$bits")); bits += w; continue
                bits = None
                arr = ""
                for x in re.findall(r"\[([^\]]*)\]", q[3]):
                    try: arr += "[%d]" % eval(x, {"__builtins__": {}}, {})
                    except Exception: arr += "[%s]" % x.strip().replace(" ", "")
                t = self.norm(base + " " + q[1].replace("const", "") + arr); s = self.size(t)
                if s is None: ok = False; s = 0
                fields.append((0 if union else off, q[2], t)); big = max(big, s); off += 0 if union else s
        return {"fields": fields, "size": (big if union else off) if ok else None}
    def member(self, s, name):
        for o, n, t in (self.structs.get(s) or {"fields": []})["fields"]:
            if n == name: return o, t
        return None
    def at(self, s, off, want=None, depth=0):
        """Path and type of the member of struct s at byte offset off with size want: ('position.x', 'float')."""
        st = self.structs.get(s)
        if not st: return None
        best = None
        for o, n, t in st["fields"]:
            if t == "$bits" or t is None: continue
            z = self.size(t)
            if z is None or not o <= off < o + z: continue
            if re.match(r"(reserved|pad)(_|\d|$)", n): continue
            r = self.inner(n, t, off - o, want, depth)
            if r and (best is None): best = r
        return best
    def inner(self, n, t, d, want, depth):
        if d == 0 and (want is None or self.size(t) == want) and not ("[" in t and want is not None):
            r = self.at(t, 0, want, depth + 1) if want is not None and t in self.structs and depth < 6 else None      # a scalar is meant: a record of the same size gives its member
            return (n + "." + r[0], r[1]) if r else (n, t)
        if "[" in t:
            e = self.deref(t); z = self.size(e)
            if not z: return None
            return self.inner("%s[%d]" % (n, d // z), e, d % z, want, depth + 1)
        if t in self.structs and depth < 6:
            r = self.at(t, d, want, depth + 1)
            return (n + "." + r[0], r[1]) if r else None
        return None

def match(b, i):
    """Index of the bracket that closes the one at i."""
    o = b[i]; c = {"(": ")", "{": "}", "[": "]"}[o]; d = 0
    for j in range(i, len(b)):
        if b[j] == o: d += 1
        elif b[j] == c:
            d -= 1
            if d == 0: return j
    return len(b) - 1

def scan(b, i, stop):
    d = 0
    for j in range(i, len(b)):
        c = b[j]
        if c in "([": d += 1
        elif c in ")]": d -= 1
        elif c in stop and d == 0: return j
    return -1

class N:
    """An expression node: kind k, children c, source span s..e, extra x."""
    __slots__ = ("k", "c", "s", "e", "x", "new", "t")
    def __init__(self, k, c, s, e, x=None): self.k = k; self.c = c; self.s = s; self.e = e; self.x = x; self.new = None; self.t = None
    def __repr__(self): return f"{self.k}({self.x!r},{self.c})"

TOK = re.compile(r"\s+|(0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[fFuUlL]*)|([A-Za-z_]\w*)|(\"_*\")|('_*')|(<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|::|[-+*/%&|^~!<>=?:;,.(){}\[\]])")
PREC = {"*": 13, "/": 13, "%": 13, "+": 12, "-": 12, "<<": 11, ">>": 11, "<": 10, ">": 10, "<=": 10, ">=": 10, "==": 9, "!=": 9, "&": 8, "^": 7, "|": 6, "&&": 5, "||": 4}
ASG = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
class Fail(Exception): pass

class Parser:
    """Parses one function body.  self.stmts: list of (kind, nodes...) flat; self.exprs: top-level expressions; self.decls: locals."""
    def __init__(self, b, s, e, types):
        self.T = types; self.k = []; self.b = b
        i = s
        while i < e:
            m = TOK.match(b, i)
            if not m: raise Fail("token %r at %d" % (b[i:i + 20], i))
            if m.lastindex: self.k.append(("nwsco"[m.lastindex - 1], m[0], i, m.end()))
            i = m.end()
        self.p = 0; self.exprs = []; self.decls = []; self.rets = []; self.cases = []; self.bad = []
    def pk(self, o=0): return self.k[self.p + o][1] if self.p + o < len(self.k) else None
    def kd(self, o=0): return self.k[self.p + o][0] if self.p + o < len(self.k) else None
    def nx(self):
        if self.p >= len(self.k): raise Fail("end")
        t = self.k[self.p]; self.p += 1; return t
    def ex(self, s):
        t = self.nx()
        if t[1] != s: raise Fail("expected %s got %s at %d" % (s, t[1], t[2]))
        return t
    # ---- types
    def type_at(self, p):
        """If tokens from p spell a type (with stars), return (text, next index)."""
        q = p; ws = []; n = len(self.k); seen = False
        while q < n and self.k[q][0] == "w":
            w = self.k[q][1]
            if w in ("const", "volatile", "static", "extern", "register", "struct", "class", "enum", "unsigned", "signed"):
                ws.append(w); seen = seen or w in ("unsigned", "signed"); q += 1; continue
            if w in ("int", "char", "short", "long", "double", "float", "void") : ws.append(w); seen = True; q += 1; continue
            if not seen and (self.T.is_type(w) or ws and ws[-1] in ("struct", "class", "enum")): ws.append(w); seen = True; q += 1; continue
            break
        if not seen: return None
        while q < n and self.k[q][1] in ("*", "&", "const", "__far", "__near"): ws.append(self.k[q][1]); q += 1
        return " ".join(ws), q
    # ---- expressions
    def comma(self):
        a = self.assign()
        while self.pk() == ",":
            self.nx(); c = self.assign(); a = N("comma", [a, c], a.s, c.e)
        return a
    def assign(self):
        a = self.cond()
        if self.pk() in ASG:
            o = self.nx()[1]; c = self.assign(); return N("asg", [a, c], a.s, c.e, o)
        return a
    def cond(self):
        a = self.binary(4)
        if self.pk() == "?":
            self.nx(); x = self.comma(); self.ex(":"); y = self.assign(); return N("cond", [a, x, y], a.s, y.e)
        return a
    def binary(self, lo):
        a = self.unary()
        while self.pk() in PREC and PREC[self.pk()] >= lo:
            o = self.nx()[1]; c = self.binary(PREC[o] + 1); a = N("bin", [a, c], a.s, c.e, o)
        return a
    def unary(self):
        k, v, s, e = self.k[self.p] if self.p < len(self.k) else (None, None, 0, 0)
        if v in ("*", "&", "-", "+", "!", "~", "++", "--"):
            self.nx(); a = self.unary(); return N("un", [a], s, a.e, v)
        if v == "sizeof":
            self.nx()
            if self.pk() == "(":
                t = self.type_at(self.p + 1)
                if t and t[1] < len(self.k) and self.k[t[1]][1] in (")", "["):
                    self.p = t[1]
                    while self.pk() != ")": self.nx()
                    z = self.nx(); return N("sizeof", [], s, z[3], t[0])
            a = self.unary(); return N("sizeof", [a], s, a.e)
        if v == "new":
            self.nx(); args = []
            if self.pk() == "(":
                self.nx(); args = self.args(")")
            t = self.type_at(self.p)
            if not t: raise Fail("new")
            self.p = t[1]; end = self.k[t[1] - 1][3]; ca = []
            if self.pk() == "(": self.nx(); ca = self.args(")"); end = self.k[self.p - 1][3]
            elif self.pk() == "[": self.nx(); ca = [self.comma()]; end = self.ex("]")[3]
            return N("new", args + ca, s, end, t[0])
        if v == "delete":
            self.nx()
            if self.pk() == "[": self.nx(); self.ex("]")
            a = self.unary(); return N("delete", [a], s, a.e)
        if v == "(":
            t = self.type_at(self.p + 1)
            if t and t[1] < len(self.k):
                nx = self.k[t[1]][1]
                if nx == ")":
                    f = self.k[t[1] + 1] if t[1] + 1 < len(self.k) else None
                    if f and (f[0] in "nwsc" or f[1] in ("(", "*", "&", "-", "+", "!", "~", "++", "--")):
                        self.p = t[1] + 1; a = self.unary(); return N("cast", [a], s, a.e, t[0])
                elif nx == "(" and self.k[t[1] + 1][1] == "*":           # function pointer cast
                    q = t[1]; d = 0
                    while True:
                        if self.k[q][1] == "(": d += 1
                        elif self.k[q][1] == ")":
                            d -= 1
                            if d < 0: break
                        q += 1
                    self.p = q + 1; a = self.unary(); return N("cast", [a], s, a.e, "code *" + ("*" if self.k[t[1] + 2][1] == "*" else ""))
                elif nx == "[":
                    q = t[1]
                    while self.k[q][1] != ")": q += 1
                    self.p = q + 1; a = self.unary(); return N("cast", [a], s, a.e, None)
        return self.postfix()
    def args(self, end):
        r = []
        while self.pk() != end:
            r.append(self.assign())
            if self.pk() == ",": self.nx()
            elif self.pk() != end: raise Fail("args %s at %d" % (self.pk(), self.k[self.p][2] if self.p < len(self.k) else -1))
        self.nx(); return r
    def postfix(self):
        k, v, s, e = self.nx()
        if v == "(":
            a = self.comma(); z = self.ex(")"); a = N("paren", [a], s, z[3])
        elif k == "n": a = N("num", [], s, e, v)
        elif k == "s":
            while self.kd() == "s": e = self.nx()[3]
            a = N("str", [], s, e)
        elif k == "c": a = N("chr", [], s, e)
        elif v == "::": q = self.nx(); a = N("id", [], s, q[3], q[1])
        elif k == "w" and v not in ("if", "else", "for", "while", "do", "return", "case", "switch", "break", "goto"):
            a = N("id", [], s, e, v)
            if self.pk() == "::": self.nx(); q = self.nx(); a = N("id", [], s, q[3], v + "::" + q[1])
        elif v == "{":
            r = self.args("}"); return N("init", r, s, self.k[self.p - 1][3])
        else: raise Fail("unexpected %s at %d" % (v, s))
        while True:
            v = self.pk()
            if v == "(": self.nx(); r = self.args(")"); a = N("call", [a] + r, a.s, self.k[self.p - 1][3])
            elif v == "[": self.nx(); i = self.comma(); z = self.ex("]"); a = N("idx", [a, i], a.s, z[3])
            elif v in (".", "->"): self.nx(); q = self.nx(); a = N("mem", [a], a.s, q[3], (v, q[1]))
            elif v in ("++", "--"): z = self.nx(); a = N("post", [a], a.s, z[3], v)
            else: return a
    # ---- statements
    def body(self):
        while self.p < len(self.k): self.stmt()
        return self
    def stmt(self):
        v = self.pk(); st = self.p
        if v == "{":
            self.nx()
            while self.pk() != "}": self.stmt()
            self.nx(); return
        if v == ";": self.nx(); return
        if v == "if":
            self.nx(); self.ex("("); self.exprs.append(self.comma()); self.ex(")"); self.stmt()
            if self.pk() == "else": self.nx(); self.stmt()
            return
        if v in ("while", "switch"):
            self.nx(); self.ex("("); c = self.comma(); self.exprs.append(c); self.ex(")")
            if v == "switch": self.cases.append((c, []))
            self.stmt(); return
        if v == "do":
            self.nx(); self.stmt(); self.ex("while"); self.ex("("); self.exprs.append(self.comma()); self.ex(")"); self.ex(";"); return
        if v == "for":
            self.nx(); self.ex("(")
            if self.pk() != ";":
                if not self.decl(): self.exprs.append(self.comma()); self.ex(";")
            else: self.nx()
            if self.pk() != ";": self.exprs.append(self.comma())
            self.ex(";")
            if self.pk() != ")": self.exprs.append(self.comma())
            self.ex(")"); self.stmt(); return
        if v == "return":
            self.nx()
            if self.pk() != ";": a = self.comma(); self.rets.append(a); self.exprs.append(a)
            self.ex(";"); return
        if v == "case":
            self.nx(); a = self.cond(); self.ex(":")
            if self.cases: self.cases[-1][1].append(a)
            return
        if v == "default": self.nx(); self.ex(":"); return
        if v in ("break", "continue"): self.nx(); self.ex(";"); return
        if v == "goto": self.nx(); self.nx(); self.ex(";"); return
        if v == "else": self.nx(); return
        if v in ("struct", "union", "enum", "typedef", "class") and (self.pk(1) == "{" or self.pk(2) == "{" or v == "typedef" or self.pk(2) == ":"):
            d = 0
            while True:
                t = self.nx()[1]
                if t == "{": d += 1
                if t == "}": d -= 1
                if t == ";" and d == 0: return
        if self.kd() == "w" and self.pk(1) == ":" and self.pk(2) != ":": self.nx(); self.nx(); return
        if self.decl(): return
        self.p = st; self.exprs.append(self.comma())
        if self.pk() == ";": self.nx()
        elif self.k[self.p - 1][1] == ")" : pass                          # a statement macro without semicolon
        else: raise Fail("expected ; got %s at %d" % (self.pk(), self.k[min(self.p, len(self.k) - 1)][2]))
    def decl(self):
        """A local declaration: records (name, type text, span of type words, span of stars, init node)."""
        st = self.p; t = self.type_at(st)
        if not t or t[1] >= len(self.k): return False
        q = t[1]
        if self.k[q][0] != "w":
            if self.k[q][1] == "(" and self.k[q + 1][1] == "*" and self.k[q + 2][0] == "w":        # T (*name)(args) / T (*name)[n]
                nm = self.k[q + 2][1]; self.p = q
                while self.pk() not in (";", "="): self.nx()
                self.decls.append({"name": nm, "type": "code *", "one": False, "s": None})
                if self.pk() == "=": self.nx(); self.exprs.append(self.assign())
                self.ex(";"); return True
            return False
        if self.k[q + 1][1] not in (";", "=", ",", "[", "(") : return False
        if self.k[q + 1][1] == "(":                                       # a function prototype inside the body
            u = q + 2; y = self.type_at(u)
            if self.k[u][1] in (")", "...") or y and (self.k[y[1]][1] in (",", ")") or self.k[y[1]][0] == "w" and self.k[y[1] + 1][1] in (",", ")", "[")):
                while self.pk() != ";": self.nx()
                self.nx(); return True
        # split words and stars
        q0 = st
        while self.k[q0][1] not in ("*", "&") and q0 < q: q0 += 1
        base = " ".join(self.k[i][1] for i in range(st, q0)); stars = " ".join(self.k[i][1] for i in range(q0, q))
        first = True; self.p = q0; D = []
        while True:
            s0 = self.p; sm = ""
            while self.pk() in ("*", "&", "const"): sm += self.nx()[1]
            nm = self.nx(); arr = ""; init = None
            while self.pk() == "[":
                self.nx(); a = self.p
                while self.pk() != "]": self.nx()
                arr += "[" + "".join(self.k[i][1] for i in range(a, self.p)) + "]"; self.nx()
            if self.pk() == "(":
                self.nx(); init = N("ctor", self.args(")"), nm[2], self.k[self.p - 1][3]); self.exprs += init.c
            if self.pk() == "=":
                self.nx(); init = self.assign(); self.exprs.append(init)
            D.append({"name": nm[1], "type": base + " " + sm + arr, "s": self.k[st][2], "e": nm[2], "ns": nm[2], "init": init, "base": base, "arr": arr,
                      "de": self.k[self.p - 1][3], "stars": sm, "bs": self.k[st][2], "be": self.k[q0 - 1][3]})
            if self.pk() == ",": self.nx(); continue
            self.ex(";"); break
        for d in D: d["one"] = len(D) == 1; d["group"] = D; d["end"] = self.k[self.p - 1][3]
        self.decls += D
        return True

def walk(n):
    yield n
    for c in n.c: yield from walk(c)

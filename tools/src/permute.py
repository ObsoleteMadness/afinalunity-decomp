"""permute.py FILE FUNC... [--seconds N] [--loose] [--dry] [--below S] [--min S] | FILE --all: search for the source form that compiles to the original's code.

Only meaning-preserving rewrites are tried: operand order, `a && b` or nested ifs, inverted if/else, early return or nesting, for or while,
swapping independent neighbouring assignments, a temporary introduced or folded away, `x == 0` or `!x`, compound assignment, declaration
order and block scope.  --loose adds changes of a local's integer type; those are kept only when the result is EXACT."""
import argparse, contextlib, multiprocessing, os, pathlib, random, re, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots
from slots import R, DECL
from put_funcs import span

TOK = re.compile(r"\s+|//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'|\d[\w.]*|[A-Za-z_]\w*|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|::|.", re.S)
KW = {"int", "uint", "short", "ushort", "char", "byte", "void", "long", "unsigned", "signed", "float", "double", "dword", "bool", "undefined4", "undefined2", "undefined1", "undefined", "struct", "const", "code", "word", "size_t", "ulong", "volatile"}
PREC = {"*": 10, "/": 10, "%": 10, "+": 9, "-": 9, "<<": 8, ">>": 8, "<": 7, ">": 7, "<=": 7, ">=": 7, "==": 6, "!=": 6, "&": 5, "^": 4, "|": 3, "&&": 2, "||": 1}
FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!="}
NEG = {"<": ">=", ">": "<=", "<=": ">", ">=": "<", "==": "!=", "!=": "=="}
class Bad(Exception): pass
INTS = True            # off for functions with x87 code: `x < 5` is not `x <= 4` for a float

# ---- expressions: spans over the token list ----
class Ex:
    """Binary-operator tree of one expression; `bins` holds (op, l0, l1, r0, r1) token spans."""
    def __init__(s, text):
        s.t = [x for x in TOK.findall(text) if not x.isspace()]; s.bins = []; s.i = 0
        s.expr(0)
    def pk(s): return s.t[s.i] if s.i < len(s.t) else ""
    def is_cast(s):
        j = s.i + 1; d = 0
        if s.t[j] not in KW and not re.match(r"[A-Z]\w*$", s.t[j]): return 0
        star = False
        while j < len(s.t) and s.t[j] != ")":
            if s.t[j] == "*": star = True
            elif not re.match(r"[A-Za-z_]\w*$", s.t[j]): return 0
            j += 1
        if s.t[s.i + 1] not in KW and not star: return 0
        return j + 1
    def unary(s):
        c = s.pk()
        if c == "": raise Bad()
        if c in ("-", "+", "!", "~", "*", "&", "++", "--"): s.i += 1; return s.unary()
        if c == "(":
            j = s.is_cast()
            if j: s.i = j; return s.unary()
            s.i += 1; s.full()
            if s.pk() != ")": raise Bad()
            s.i += 1
        elif c in ("new", "delete", "sizeof"): raise Bad()
        elif re.match(r"[\w\"']", c): s.i += 1
        else: raise Bad()
        while True:
            c = s.pk()
            if c in ("[", "("):
                s.i += 1
                if s.pk() != ")" : s.full()
                if s.pk() not in ("]", ")"): raise Bad()
                s.i += 1
            elif c in (".", "->", "::"): s.i += 2
            elif c in ("++", "--"): s.i += 1
            else: return
    def expr(s, p):
        a = s.i; s.unary()
        while s.pk() in PREC and PREC[s.pk()] > p:
            op = s.pk(); e = s.i; s.i += 1; b = s.i; s.expr(PREC[op]); s.bins.append((op, a, e, b, s.i, p))
    def full(s):
        s.expr(0)
        if s.pk() == "?": s.i += 1; s.full(); s.i += 1; s.full()
        elif s.pk() in ("=", "+=", "-=", "*=", "/=", "|=", "&=", "^=", "<<=", ">>=", "%="): s.i += 1; s.full()
        if s.pk() == ",": s.i += 1; s.full()
def toks(t): return [x for x in TOK.findall(t) if not x.isspace()]
def join(ts):
    o = ""
    for i, x in enumerate(ts):
        if o and re.match(r"\w", x) and re.search(r"\w$", o): o += " "
        elif x in PREC and i and (re.match(r"[\w)\]\"']", ts[i - 1]) or ts[i-1] in ("++", "--")) or x in ("=", "?", ":", "+=", "-=", "*=", "/=", "|=", "&=", "^=", "<<=", ">>="): o += " " + x + " "; continue
        elif i and o.endswith(("*", "&", "-", "+")) and x[0] == o[-1]: o += " "
        o += x
    return re.sub(r"  +", " ", o) if '"' not in o else o
def parse(text):
    e = Ex(text)
    while e.i < len(e.t):
        if e.pk() == "?": e.i += 1; e.full(); e.i += 1; e.full()
        elif e.pk() in ("=", ",", "+=", "-=", "*=", "/=", "|=", "&=", "^=", "<<=", ">>=", "%="): e.i += 1; e.full()
        else: raise Bad()
    return e
CALL = re.compile(r"[\w)]\s*\(")
def calls(t): return any(m not in ("sizeof", "if", "while") for m in re.findall(r"\b([a-z_]\w*)\s*\(", re.sub(r"\((?:[\w ]+)\**\)", "", t)) if m not in KW) or "(*" in t
def paren(ts): return ts if len(ts) == 1 or ts[0] == "(" and match(ts, 0) == len(ts) - 1 else ["("] + ts + [")"]
def match(ts, i):
    d = 0
    for j in range(i, len(ts)):
        if ts[j] in "([": d += 1
        elif ts[j] in ")]":
            d -= 1
            if not d: return j
    return -1
def negate(c):
    c = c.strip()
    try: e = parse(c)
    except Bad: return f"!({c})"
    top = max(e.bins, key=lambda b: b[4] - b[1], default=None)
    if top and top[1] == 0 and top[4] == len(e.t):
        op, a, x, b, y, _ = top; l, r = e.t[a:x], e.t[b:y]
        if op in NEG: return join(l + [NEG[op]] + r)
        if op in ("&&", "||"):
            o2 = "||" if op == "&&" else "&&"; w = lambda t: (lambda n: f"({n})" if "||" in n or "&&" in n else n)(negate(join(t)))
            return f"{w(l)} {o2} {w(r)}"
        return f"!({c})"
    if e.t and e.t[0] == "!" and not top: return join(e.t[1:][1:-1] if e.t[1] == "(" and match(e.t, 1) == len(e.t) - 1 else e.t[1:])
    return f"!{c}" if re.fullmatch(r"[\w.\->\[\]]+(\(.*\))?", c, re.S) else f"!({c})"
def expr_muts(text):
    """All one-step rewrites of an expression (or assignment) text."""
    try: e = parse(text)
    except (Bad, IndexError): return []
    out = []; t = e.t
    for op, a, x, b, y, _ in e.bins:
        l, r = t[a:x], t[b:y]; L, Rr = join(l), join(r); put = lambda m: out.append(join(t[:a] + m + t[y:]))
        both = calls(L) and calls(Rr)
        wl = lambda u, o: paren(u) if any(z[1] == 0 for z in ()) or needs(u, PREC[o]) else u
        if op in ("+", "*", "&", "|", "^") and not both and '"' not in L + Rr: put(wl(r, op) + [op] + wl(l, op))
        if op in FLIP and not both: put(wl(r, op) + [FLIP[op]] + wl(l, op))
        if op in ("==", "!=") and r == ["0"] and re.match(r"[\w(*]", L): put((["!"] if op == "==" else []) + (paren(l) if op == "==" and len(l) > 1 else l)) if a == 0 and y == len(t) else None
        if INTS and op in ("<", ">=", "<=", ">") and re.fullmatch(r"\d+|0x[0-9a-f]+", Rr):
            n = int(Rr, 0)
            if op in ("<=", ">"): put(l + [{"<=": "<", ">": ">="}[op], str(n + 1)])
            elif n: put(l + [{"<": "<=", ">=": ">"}[op], str(n - 1)])
        if op == "+" and (t[a - 1:a] or ["("])[0] in ("(", "[", "=", ",") and L.count("+") == 1 and "(" not in L:   # (a + b) + c -> a + (b + c)
            k = l.index("+"); put(l[:k] + ["+", "("] + l[k + 1:] + ["+"] + r + [")"])
    if t and t[0] == "!" and not e.bins and len(t) > 1: out.append(join(t[1:]) + " == 0")
    elif not e.bins and t and re.match(r"[a-zA-Z_*(]", t[0]) and "=" not in t: out.append(join(t) + " != 0")
    return [o for o in out if o != text]
def needs(ts, p):
    try: e = parse(join(ts))
    except (Bad, IndexError): return True
    return any(PREC[b[0]] <= p for b in e.bins if not nested(e.t, b))
def nested(t, b):
    d = 0
    for i in range(b[2]):
        d += (t[i] in "([") - (t[i] in ")]")
    return d > 0

# ---- statements ----
class N:
    def __init__(s, k, **kw): s.k = k; s.lead = kw.pop("lead", ""); s.__dict__.update(kw)
    def copy(s):
        n = N(s.k, lead=s.lead)
        for a, v in s.__dict__.items():
            if a not in ("k", "lead"): n.__dict__[a] = v.copy() if isinstance(v, N) else [x.copy() for x in v] if isinstance(v, list) else v
        return n
class P:
    def __init__(s, text): s.s = text; s.i = 0
    def lead(s):
        a = s.i
        while True:
            m = re.compile(r"\s+|//[^\n]*\n|/\*.*?\*/", re.S).match(s.s, s.i)
            if not m: break
            s.i = m.end()
        return "\n".join(x.strip() for x in s.s[a:s.i].split("\n") if x.strip())
    def grp(s):
        s.lead(); assert s.s[s.i] == "("; a = s.i; d = 0
        for m in TOK.finditer(s.s, s.i):
            d += (m.group() == "(") - (m.group() == ")")
            if not d: s.i = m.end(); return s.s[a + 1:s.i - 1]
    def word(s): m = re.compile(r"\w+").match(s.s, s.i); return m.group() if m else ""
    def block(s):
        s.i += 1; out = []
        while True:
            l = s.lead()
            if s.s[s.i] == "}": s.i += 1; return N("block", body=out, tail=l)
            n = s.stmt(); n.lead = l; out.append(n)
            m = re.compile(r"[ \t]*(//[^\n]*|/\*[^\n]*?\*/)(?=[ \t]*\n)").match(s.s, s.i)      # a comment on the statement's own line stays there
            if m and n.k in ("s", "label"): n.tc = "  " + m.group(1); s.i = m.end()
    def stmt(s):
        w = s.word()
        if s.s[s.i] == "#": raise Bad()
        if s.s[s.i] == "{": return s.block()
        if w == "if":
            s.i += 2; c = s.grp(); s.lead(); a = s.wrap(); j = s.i; l = s.lead()
            if s.word() == "else": s.i += 4; s.lead(); return N("if", c=c, a=a, b=s.wrap())
            s.i = j; return N("if", c=c, a=a, b=None)
        if w in ("while", "for", "switch"): s.i += len(w); c = s.grp(); s.lead(); return N(w, c=c, a=s.wrap())
        if w == "do":
            s.i += 2; s.lead(); a = s.wrap(); s.lead(); s.i += 5; c = s.grp(); s.lead(); s.i += 1; return N("do", c=c, a=a)
        if w in ("case", "default") or re.compile(r"[A-Za-z_]\w*\s*:(?!:)").match(s.s, s.i):
            a = s.i
            for m in TOK.finditer(s.s, s.i):
                if m.group() == ":": s.i = m.end(); return N("label", t=s.s[a:s.i])
        a = s.i; d = 0
        for m in TOK.finditer(s.s, s.i):
            g = m.group(); d += (g in "({") - (g in ")}") if len(g) == 1 else 0
            if g == ";" and not d: s.i = m.end(); return N("s", t=s.s[a:m.start()])
        raise Bad()
    def wrap(s):
        n = s.stmt(); return n if n.k == "block" else N("block", body=[n], tail="")
def show(n, d=1):
    p = "  " * d; o = "".join(p + l + "\n" for l in n.lead.split("\n") if l)
    if n.k == "s": return o + p + n.t + ";" + getattr(n, "tc", "") + "\n"
    if n.k == "label": return o + "  " * (d - 1) + n.t + getattr(n, "tc", "") + "\n"
    if n.k == "block": return o + p + "{\n" + body(n, d + 1) + p + "}\n"
    if n.k == "if":
        r = o + f"{p}if ({n.c}) {{\n" + body(n.a, d + 1) + p + "}\n"
        if n.b:
            if len(n.b.body) == 1 and n.b.body[0].k == "if" and not n.b.body[0].lead: r += p + "else " + show(n.b.body[0], d).lstrip()
            else: r += p + "else {\n" + body(n.b, d + 1) + p + "}\n"
        return r
    if n.k == "do": return o + p + "do {\n" + body(n.a, d + 1) + p + f"}} while ({n.c});\n"
    return o + f"{p}{n.k} ({n.c}) {{\n" + body(n.a, d + (2 if n.k == "switch" else 1)) + p + "}\n"
def body(b, d): return "".join(show(x, d) + ("\n" if isdecl(x) and i + 1 < len(b.body) and not isdecl(b.body[i + 1]) else "") for i, x in enumerate(b.body)) + "".join("  " * d + l + "\n" for l in b.tail.split("\n") if l)
def walk(b):
    yield b
    for x in b.body:
        for y in (x, getattr(x, "a", None), getattr(x, "b", None)):
            if isinstance(y, N) and y.k == "block": yield from walk(y)
ends = lambda b: bool(b.body) and b.body[-1].k == "s" and re.match(r"(return|break|goto|continue)\b", b.body[-1].t) is not None
ASG = re.compile(r"^([^=!<>]+?)\s*(?:[-+*/|&^]|<<|>>)?=(?!=)\s*(.*)$", re.S)
isdecl = lambda n: n.k == "s" and DECL.match("  " + n.t.split("\n")[0] + ";") is not None
def simple(n):
    if n.k != "s" or isdecl(n) or calls(n.t) or "++" in n.t or "--" in n.t or '"' in n.t: return None
    m = ASG.match(n.t)
    return (m.group(1).strip(), m.group(2)) if m else None
def indep(x, y):
    """Two assignments whose order cannot matter: distinct locals, globals or fields, neither read by the other.  Two stores through pointers must use the same base and different fields."""
    a, b = simple(x), simple(y)
    if not a or not b: return False
    k = lambda l: re.sub(r"\s", "", l)
    la, lb = k(a[0]), k(b[0])
    if la == lb: return False
    mem = lambda l: not re.fullmatch(r"\w+", l)
    for (l, _), (l2, r2) in ((a, b), (b, a)):
        f = re.search(r"(\w+)$", k(l)); 
        if not f or l.endswith("]"): return False
        if re.search(r"\b%s\b" % re.escape(f.group(1)), l2.rsplit("->", 1)[0] if mem(k(l2)) else "") or re.search(r"\b%s\b" % re.escape(f.group(1)), r2): return False
        if "*" in l or "*" in re.sub(r"\w\s*\*", "", r2) and mem(k(l)): return False
    if mem(la) and mem(lb): return la.rsplit("->", 1)[0] == lb.rsplit("->", 1)[0] or la.split(".")[0] != lb.split(".")[0] and "->" not in la + lb
    return True

def mutants(root, types, loose):
    """Yields (kind, new root)."""
    out = []
    def at(path_block, f):
        """copy the tree, call f on the copy of block number path_block"""
        c = root.copy(); bs = list(walk(c))
        r = f(bs[path_block], c)
        if r is not False: out.append(c)
    void = types.get("", "") == "void"
    for bi, b in enumerate(list(walk(root))):
        for i, n in enumerate(b.body):
            nx = b.body[i + 1] if i + 1 < len(b.body) else None
            if n.k == "s" and not isdecl(n):
                for m in expr_muts(re.sub(r"^return\s+", "", n.t)) if not n.t.startswith(("delete", "goto", "break", "continue")) else []:
                    pre = "return " if re.match(r"return\b", n.t) else ""
                    # only conditions may gain or lose a test against zero: `x -= n` once became `x -= n != 0`
                    if len(re.findall(r"!=|==|!(?!=)", m)) != len(re.findall(r"!=|==|!(?!=)", n.t)): continue
                    at(bi, lambda q, c, m=pre + m: setattr(q.body[i], "t", m))
                m = re.match(r"^([\w.\->\[\]]+) = \1 ([-+*/|&^]) ([^-+*/|&^<>?]+)$", n.t)
                if m: at(bi, lambda q, c: setattr(q.body[i], "t", f"{m.group(1)} {m.group(2)}= {m.group(3)}"))
                m2 = re.match(r"^([\w.\->\[\]]+) ([-+*/|&^])= (.+)$", n.t, re.S)
                if m2: at(bi, lambda q, c: setattr(q.body[i], "t", f"{m2.group(1)} = {m2.group(1)} {m2.group(2)} ({m2.group(3)})"))
                m3 = re.match(r"^(?:([\w.\->\[\]]+)(\+\+|--)|(\+\+|--)([\w.\->\[\]]+))$", n.t)
                if m3: v = m3.group(1) or m3.group(4); o = (m3.group(2) or m3.group(3))[0]; at(bi, lambda q, c: setattr(q.body[i], "t", f"{v} = {v} {o} 1"))
                m4 = re.match(r"^([\w.\->\[\]]+) (?:([-+])= 1|= \1 ([-+]) 1)$", n.t)
                if m4: at(bi, lambda q, c: setattr(q.body[i], "t", m4.group(1) + (m4.group(2) or m4.group(3)) * 2))
                if nx is not None and indep(n, nx): at(bi, lambda q, c: q.body.__setitem__(slice(i, i + 2), [q.body[i + 1], q.body[i]]))
                a = re.match(r"^([A-Za-z_]\w*) = (.*)$", n.t, re.S)      # fold a temporary used once, in the next statement, into it
                if a and a.group(1) in types and nx is not None and nx.k in ("s", "if"):
                    v = a.group(1); rest = nx.t if nx.k == "s" else nx.c; whole = show(root); use = re.findall(r"\b%s\b" % v, whole)
                    if len(re.findall(r"\b%s\b" % v, rest)) == 1 and len(use) == 3 and not re.search(r"\b%s =(?!=)" % v, rest) and not (calls(a.group(2)) and calls(rest)):
                        e = a.group(2); e = e if re.fullmatch(r"[\w.\->\[\]]+(\([^()]*\))?", e) else f"({e})"
                        def fold(q, c):
                            y = q.body[i + 1]; new = re.sub(r"\b%s\b" % v, lambda _: e, y.t if y.k == "s" else y.c)
                            if y.k == "s": y.t = new
                            else: y.c = new
                            del q.body[i]
                            for z in walk(c): z.body = [w for w in z.body if not (isdecl(w) and re.search(r"\b%s$" % v, w.t))]
                        at(bi, fold)
                if a and a.group(1) in types and "" and nx is None: pass
                if a and a.group(1) in types and b is not None:   # declare at first use, or in the block that alone uses it
                    v = a.group(1); whole = show(root); inner = body(b, 1); cnt = lambda t: len(re.findall(r"\b%s\b" % v, t))
                    if cnt(whole) - 1 == cnt("".join(show(x) for x in b.body[i:])) and any(isdecl(z) and re.search(r"\b%s$" % v, z.t) for z in root.body) and not any(z.k == "label" for z in b.body):
                        def scope(q, c):
                            q.body[i].t = f"{types[v]} {q.body[i].t}"
                            for z in walk(c): z.body = [w for w in z.body if not (isdecl(w) and re.search(r"\b%s$" % v, w.t))]
                        at(bi, scope)
                        if bi:
                            def scope2(q, c):
                                for z in walk(c): z.body = [w for w in z.body if not (isdecl(w) and re.search(r"\b%s$" % v, w.t))]
                                q.body.insert(0, N("s", t=f"{types[v]} {v}"))
                            at(bi, scope2)
                if re.match(r"(return|break)$", n.t) and void and b is root and n is b.body[-1]: at(bi, lambda q, c: q.body.pop())
            if n.k in ("if", "while", "do"):
                for m in expr_muts(n.c): at(bi, lambda q, c, m=m: setattr(q.body[i], "c", m))
            if n.k == "switch":
                pass
            if n.k == "if":
                if n.b: at(bi, lambda q, c: q.body.__setitem__(i, N("if", c=negate(n.c), a=q.body[i].b, b=q.body[i].a, lead=n.lead)))
                try: e = parse(n.c); top = max(e.bins, key=lambda z: z[4] - z[1], default=None)
                except (Bad, IndexError): top = None
                if top and top[1] == 0 and top[4] == len(e.t):
                    l, r = join(e.t[:top[2]]), join(e.t[top[3]:]); un = lambda t: t[1:-1] if t[0] == "(" and match(toks(t), 0) == len(toks(t)) - 1 else t
                    if top[0] == "&&" and not n.b:
                        at(bi, lambda q, c: q.body.__setitem__(i, N("if", c=un(l), lead=n.lead, b=None, a=N("block", tail="", body=[N("if", c=un(r), a=q.body[i].a, b=None)]))))
                    if top[0] == "||" and not n.b and ends(n.a):
                        at(bi, lambda q, c: q.body.__setitem__(slice(i, i + 1), [N("if", c=un(l), lead=n.lead, a=q.body[i].a, b=None), N("if", c=un(r), a=q.body[i].a.copy(), b=None)]))
                if not n.b and len(n.a.body) == 1 and n.a.body[0].k == "if" and not n.a.body[0].b:
                    w = lambda t: f"({t})" if "||" in t else t
                    at(bi, lambda q, c: q.body.__setitem__(i, N("if", c=f"{w(n.c)} && {w(n.a.body[0].c)}", a=q.body[i].a.body[0].a, b=None, lead=n.lead)))
                if n.b and ends(n.a): at(bi, lambda q, c: q.body.__setitem__(slice(i, i + 1), [N("if", c=n.c, a=q.body[i].a, b=None, lead=n.lead)] + q.body[i].b.body) if not any(isdecl(z) for z in n.b.body) else False)
                if not n.b and ends(n.a) and nx is not None and not any(z.k == "label" for z in b.body[i + 1:]):
                    at(bi, lambda q, c: q.body.__setitem__(slice(i, None), [N("if", c=n.c, a=q.body[i].a, lead=n.lead, b=N("block", body=q.body[i + 1:], tail=""))]))
                    if b is root and void and len(n.a.body) == 1 and n.a.body[0].t == "return":
                        at(bi, lambda q, c: q.body.__setitem__(slice(i, None), [N("if", c=negate(n.c), b=None, lead=n.lead, a=N("block", body=q.body[i + 1:], tail=""))]))
                if b is root and void and nx is None and not n.b:
                    at(bi, lambda q, c: q.body.__setitem__(slice(i, None), [N("if", c=negate(n.c), b=None, lead=n.lead, a=N("block", body=[N("s", t="return")], tail=""))] + q.body[i].a.body) if not any(isdecl(z) for z in n.a.body) else False)
            if n.k == "for":
                p = n.c.split(";")
                if len(p) == 3:
                    for m in expr_muts(p[1].strip()): at(bi, lambda q, c, m=m: setattr(q.body[i], "c", f"{p[0]}; {m};{p[2]}"))
                    if not re.search(r"\bcontinue\b", show(n)) and not re.match(r"\s*\w+ \w+", p[0]):
                        st = lambda t: [N("s", t=z.strip()) for z in t.split(",") if z.strip()] if "(" not in t else [N("s", t=t.strip())]
                        at(bi, lambda q, c: q.body.__setitem__(slice(i, i + 1), st(p[0]) + [N("while", c=p[1].strip() or "1", lead=n.lead, a=N("block", tail="", body=q.body[i].a.body + st(p[2])))]))
                    if len(n.a.body) == 1 and n.a.body[0].k == "s" and not ends(n.a) and "," not in n.a.body[0].t: at(bi, lambda q, c: (setattr(q.body[i], "c", f"{p[0]}; {p[1].strip()}; {n.a.body[0].t}, {p[2].strip()}"), q.body[i].a.body.clear()) and None)
                    if p[0].strip(): at(bi, lambda q, c: q.body.__setitem__(slice(i, i + 1), [N("s", t=p[0].strip()), N("for", c=f";{p[1]};{p[2]}", a=q.body[i].a)]))
            if n.k == "while" and n.a.body and n.a.body[-1].k == "s" and not re.search(r"\bcontinue\b", show(n)) and not ends(n.a):
                at(bi, lambda q, c: q.body.__setitem__(i, N("for", c=f"; {n.c}; {n.a.body[-1].t}", lead=n.lead, a=N("block", tail="", body=q.body[i].a.body[:-1]))))
                pv = b.body[i - 1] if i else None
                if pv is not None and pv.k == "s" and not isdecl(pv) and "=" in pv.t:
                    at(bi, lambda q, c: q.body.__setitem__(slice(i - 1, i + 1), [N("for", c=f"{pv.t}; {n.c}; {n.a.body[-1].t}", lead=pv.lead, a=N("block", tail="", body=q.body[i].a.body[:-1]))]))
    ds = [i for i, z in enumerate(root.body) if isdecl(z)]
    for x in ds:
        for y in ds:
            if x != y:
                def mv(q, c): q.body.insert(y, q.body.pop(x))
                at(0, mv)
        if loose:
            m = re.match(r"^(int|uint|short|ushort|char|byte|unsigned|undefined4|unsigned int|unsigned char|unsigned short|dword)\s+(\w+)$", root.body[x].t)
            if m:
                for ty in ("int", "uint", "short", "char", "ushort", "byte"):
                    if ty != m.group(1): out.append(root.copy()); out[-1].body[x].t = f"{ty} {m.group(2)}"; out[-1].typed = True
    return out

def split(text):
    """(text before the body, parsed body) of a function definition; the body starts at column 0 or after the parameter list."""
    c = text.rfind("*/", 0, re.search(r"^[A-Za-z_][^\n;{}=#]*\(", text[(text.find("*/") + 1 if text.startswith("/*") else 0):], re.M).start() + (text.find("*/") + 1 if text.startswith("/*") else 0)) if text.startswith("/*") else 0
    i = text.index("{", max(c, 0)); p = P(text); p.i = i; return text[:i], p.block(), text[p.i:]

LOCK = None
def init(l):
    global LOCK; LOCK = l
def safe(a):
    try: solve(*a)
    except Exception as e: print(f"{a[1]}: {type(e).__name__}: {str(e)[:100]}", flush=True)

def solve(f, func, seconds, dry, loose):
    t = slots.Target(f, func); raw = t.p.read_bytes(); crlf = b"\r\n" in raw; s = raw.decode("utf-8").replace("\r\n", "\n"); a, b = span(s, func)
    try: head, root, tail = split(s[a:b])
    except (Bad, AssertionError, IndexError, AttributeError) as e: print(f"{func}: not parsed ({type(e).__name__})"); return
    sig = re.search(r"([^\n]*?)\b%s\s*\(" % func, head[head.rfind("*/") + 1:]).group(1)
    global INTS; INTS = not any(re.match(r"f(?!s:)", x) for x in t.ot)
    make = lambda r: head + "{\n" + body(r, 1) + "}" + tail
    def types(r):
        d = {"": sig.strip()}
        for z in r.body:
            if isdecl(z):
                m = re.match(r"^(.*?)\s*(\w+)$", z.t)
                if m: d[m.group(2)] = m.group(1)
        return d
    W = 2; t0 = time.time(); rnd = random.Random(1)
    with tempfile.TemporaryDirectory(prefix="perm_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(W) as pool:
        first = t.score(s, tmp, 0); base = t.score(s[:a] + make(root) + s[b:], tmp, 0)
        if first[1]: print(f"{func}: already exact"); return
        if not base[0] or base[0] < first[0] - 1e-6: print(f"{func}: rewritten form differs ({first[0]:.4f} vs {base[0]:.4f})"); return
        top_text = slots.quick_head(t, s[:a], make(root), tmp)
        beam = [(base, root)]; best = (base, root); seen = {make(root)}; n = 0
        while not best[0][1] and time.time() - t0 < seconds:
            cand = []
            for _, r in beam:
                for m in mutants(r, types(r), loose):
                    k = make(m)
                    if k not in seen: seen.add(k); cand.append((k, m))
            if not cand: break
            rnd.shuffle(cand); cand = cand[:24 * W * 6]; parts = [cand[x:x + 24] for x in range(0, len(cand), 24)]; res = []
            def run(kc):
                k, part = kc
                if time.time() - t0 > seconds: return []
                r = t.score_many(top_text, [x[0] for x in part], tmp, k)
                if not any(x[0] for x in r):                        # one version did not compile: halve
                    if len(part) == 1: return r
                    h = len(part) // 2; return run((k, part[:h])) + run((k, part[h:]))
                return r
            for part, rs in zip(parts, pool.map(run, enumerate(parts))): res += [(r, m) for r, (_, m) in zip(rs, part) if r[0]]
            n += len(res); ok = [x for x in res if x[0][1] or not getattr(x[1], "typed", False)]
            if not res: break
            res.sort(key=lambda x: -x[0][0] - x[0][1]); top = max(ok, key=lambda x: (x[0][1], x[0][0]), default=None)
            up = top and (top[0][1], top[0][0]) > (best[0][1], best[0][0] + 1e-9)
            if up: best = top
            beam = res[:3] + ([] if up else [res[i] for i in sorted(rnd.sample(range(len(res)), min(3, len(res))))])
            if res[0][0][0] < best[0][0] - 0.02: beam = [best] + beam[:2]
        final = t.score(s[:a] + make(best[1]) + s[b:], tmp, 0)
    good = final[1] or final[0] > first[0] + 0.004      # a tiny gain is not worth reformatting the function
    print(f"{func}: {first[0]:.4f} -> {'EXACT' if final[1] else '%.4f' % final[0]} ({time.time() - t0:.0f}s, {n} variants)", flush=True)
    if good and not dry:
        with LOCK or contextlib.nullcontext():              # other functions of the file may have been written meanwhile
            cur = t.p.read_bytes().decode("utf-8").replace("\r\n", "\n"); a, b = span(cur, func); r = cur[:a] + make(best[1]) + cur[b:]; t.p.write_bytes((r.replace("\n", "\r\n") if crlf else r).encode("utf-8"))

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("file"); ap.add_argument("funcs", nargs="*"); ap.add_argument("--seconds", type=int, default=20)
    ap.add_argument("--dry", action="store_true"); ap.add_argument("--loose", action="store_true"); ap.add_argument("--all", action="store_true"); ap.add_argument("--min", type=float, default=0.0)
    a = ap.parse_args()
    if a.all:
        from put_funcs import report
        a.funcs = [n for n, (q, e) in sorted(report(a.file)[0].items(), key=lambda x: -x[1][0]) if not e and q >= a.min]
    if len(a.funcs) < 2: [solve(a.file, x, a.seconds, a.dry, a.loose) for x in a.funcs]
    else:
        with multiprocessing.Pool(min(len(a.funcs), max(1, min(7, (os.cpu_count() or 2) // 2 - 1))), init, (multiprocessing.Lock(),)) as pool:
            pool.map(safe, [(a.file, x, a.seconds, a.dry, a.loose) for x in a.funcs], 1)

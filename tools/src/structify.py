"""structify.py: give variables, parameters and globals of trek/ their real types and turn `*(int *)(p + 0x24)` into `p->member`.

Library used by plan scripts (see `Project`).  A plan edits the headers, lists new types, and calls apply(); every function is rewritten
from its syntax tree (cxx_ast.py), compiled and compared with the original.  A function whose code changes falls back to a rewrite
that only adds the casts its new types need, then to its old text."""
import collections, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/src"), str(R / "build/w10/d")]
import cxx_ast as X
from cxx_ast import N, PREC, ASG, Fail, walk

def var_of(n):
    while n.k in ("paren", "cast"): n = n.c[0]
    return n.x if n.k == "id" else None
class Blame(Fail):
    """A rewrite that cannot be expressed; `var` is the variable whose new type is the problem."""
    def __init__(self, msg, n): Fail.__init__(self, msg); self.var = var_of(n)

class Res:
    """Rewritten expression: text, old type, new type, precedence, raw (the same value without its outermost cast)."""
    __slots__ = ("t", "o", "n", "p", "raw", "lit", "lv")
    def __init__(self, t, o, n, p=15, raw=None, lit=None, lv=False): self.t = t; self.o = o; self.n = n; self.p = p; self.raw = raw; self.lit = lit; self.lv = lv

def par(r, p): return r.t if r.p >= p else "(" + r.t + ")"
def num(s):
    s = s.rstrip("uUlL")
    try: return int(s, 0) if not (len(s) > 1 and s[0] == "0" and s.isdigit()) else int(s, 8)
    except ValueError: return None

def flt(v):
    """The shortest C constant that is exactly this float."""
    import struct
    for d in range(1, 18):
        t = "%.*g" % (d, v)
        if struct.pack("<f", float(t)) == struct.pack("<f", v): break
    if "e" in t and 1e-5 < abs(v) < 1e9: t = ("%.9f" % float(t)).rstrip("0")
    return (t + "0" if t.endswith(".") else t if "." in t or "e" in t else t + ".0") + "f"

BASES = {}      # class -> its base class (Project fills it)
def derives(a, b):
    """Is class a derived from b?"""
    while a in BASES:
        a = BASES[a]
        if a == b: return True
    return False

class Scope:
    def __init__(self, T): self.T = T; self.v = {}; self.f = {}

ARRAYS = {'ObjectRec', 'Material', 'EngineeringUnit', 'CameraShot', 'ShipBeam', 'Gauge', 'PanelItem', 'PanelLabel', 'PanelButton', 'PanelTextButton', 'PanelLamp', 'PanelImage', 'PanelAnimation', 'PanelSensor'}      # records that lie in arrays: an offset past the end names another element
class Rewriter:
    def __init__(self, text, T, oldv, newv, funcs, ret, level=1, oldT=None):
        self.t = text; self.T = T; self.oT = oldT or T; self.ov = oldv; self.nv = newv; self.f = funcs; self.ret = ret; self.level = level
        self.moved = set()
    def check(self, n, truth):
        """A mask moved to another bit position is right only where just zero or not matters."""
        if id(n) in self.moved and not truth: raise Fail("a moved mask is used as a number")
        k = n.k
        for i, c in enumerate(n.c):
            ok = k == "paren" and truth or id(n) in self.moved and k == "cast" or k == "un" and n.x == "!" or k == "bin" and n.x in ("&&", "||") or k == "cond" and (i == 0 or truth) \
                 or k == "bin" and n.x in ("==", "!=") and any(z.k == "num" and num(z.x) == 0 for z in n.c) or k == "comma" and (i == 0 or truth)
            self.check(c, ok)
    # ---------------------------------------------------------------- helpers
    def signed(self, t): return t in ("char", "signed char", "short", "int", "long") and not (t == "char")
    def value(self, r):
        """r as an rvalue whose signedness matters: keep the old type's sign when the member's differs."""
        T = self.T
        if r.lv and T.isint(r.o) and T.isfloat(r.n) or r.lv and T.isfloat(r.o) and T.isint(r.n): return Res("*(%s *)&%s" % (r.o, par(r, 14)), r.o, r.o, 14)
        if r.lv and T.isint(r.o) and T.isint(r.n) and r.o != r.n and r.o not in T.enums and r.n not in T.enums:
            same = T.size(r.o) == T.size(r.n) and T.size(r.o) > 1 and (self.signed(r.o) == self.signed(r.n))
            if not same: return Res("(%s)%s" % (r.o, par(r, 14)), r.o, r.o, 14)
        return r
    def flag(self, r):
        """r as a truth value: a float's bits tested as an integer stay so."""
        return self.value(r) if r.lv and self.T.isfloat(r.n) != self.T.isfloat(r.o) else r
    def coerce(self, r, want):
        T = self.T; w = T.norm(want) if want else None
        if w is None or r.n is None: return r
        if "[" in w: w = T.ptr(T.deref(w))
        n = r.n if "[" not in r.n else T.ptr(T.deref(r.n))
        if T.isfloat(w) and T.isfloat(n) and T.isint(r.o): return r                 # the bits of a float, copied to a float
        if T.isint(w) and r.lv and T.isint(r.o) and T.isfloat(n): return self.value(r)
        if n == w: return r
        if T.isptr(w) and T.isptr(n) and derives(T.deref(n), T.deref(w)): return r
        if r.raw is not None and T.isptr(w) and T.isptr(r.raw.n) and derives(T.deref(r.raw.n), T.deref(w)): return r.raw
        if r.raw is not None and r.raw.n is not None:
            q = r.raw; qn = q.n if "[" not in q.n else T.ptr(T.deref(q.n))
            if (qn == w or w == "void *" and T.isptr(qn)) and not (T.isint(n) and (T.size(n) or 4) < (T.size(w) or 4)): return q      # (short)f() keeps its cast
        wp = T.isptr(w); np = T.isptr(n)
        if wp and np:
            if w == "void *" or w == "code *" and n == "code *": return r
            q = r.raw if r.raw is not None and T.isptr(r.raw.n) else r
            return Res("(%s)%s" % (w, par(q, 14)), w, w, 14, q)
        if wp and T.isint(n):
            if r.lit == 0: return r
            q = r.raw if r.raw is not None and T.isptr(r.raw.n) else r
            return Res("(%s)%s" % (w, par(q, 14)), w, w, 14, q)
        if np and T.isint(w): return Res("(%s)%s" % (w, par(r, 14)), w, w, 14, r)
        return self.value(r)
    def casttext(self, n):
        """The cast operator; one to a function pointer or to a pointer to an array stays as written."""
        t = self.t[n.s:n.c[0].s].strip()
        return t if n.x.startswith("code *") and "(*" in t else "(%s)" % self.spell(n.x)
    def spell(self, x):
        """A cast's type as written, or canonical when it names a struct that another one replaces."""
        return self.T.norm(x) if any(w in self.T.alias for w in re.findall(r"\w+", x)) else x
    # ---------------------------------------------------------------- addresses
    def linear(self, n):
        """n as (base Res or None, byte offset, [(index Res, scale)]) when it is a byte address; None when it is not."""
        T = self.T
        if n.k == "paren": return self.linear(n.c[0])
        if n.k == "cast":
            ct = T.norm(n.x)
            if ct in ("int", "unsigned int", "unsigned long", "long", "char *", "unsigned char *", "void *", "signed char *"):
                return self.linear(n.c[0])
            return self.leaf(n)
        if n.k == "num":
            v = num(n.x); return (None, v, []) if v is not None else None
        if n.k == "bin" and n.x in "+-":
            o = self.otype(n)
            if o and (T.isint(o) and T.size(o) == 4 or T.isptr(o) and (T.size(T.deref(o)) or 0) == 1):
                a = self.linear(n.c[0]); b = self.linear(n.c[1])
                if a is None or b is None: return None
                if n.x == "-":
                    if b[0] is not None or b[2]: return None
                    return a[0], a[1] - b[1], a[2]
                if a[0] is not None and b[0] is not None: return None
                return a[0] if a[0] is not None else b[0], a[1] + b[1], a[2] + b[2]
            if T.isptr(o):
                a, b = n.c; z = T.size(T.deref(o)); v = num(b.x) if b.k == "num" else None
                if z and v is not None:
                    l = self.linear(a)
                    if l: return l[0], l[1] + (v * z if n.x == "+" else -v * z), l[2]
            return None
        if n.k == "bin" and n.x == "*" and T.isint(self.otype(n)):
            for a, b in (n.c, n.c[::-1]):
                if b.k == "num" and num(b.x): return None, 0, [(self.rw(a), num(b.x))]
        if n.k == "un" and n.x == "&":
            m = n.c[0]
            while m.k == "paren": m = m.c[0]
            if m.k == "mem" and m.x[0] == "->":
                b = self.rw(m.c[0]); os = self.oT.deref(b.o) if b.o else None
                f = self.oT.member(os, m.x[1]) if os else None
                if f and b.n and self.T.isptr(b.n): return b, f[0], []
            return self.leaf(n)
        return self.leaf(n)
    def leaf(self, n):
        r = self.rw(n)
        if r.n is None: return None
        if self.T.isptr(r.n):
            return r, 0, []
        if self.T.isint(r.n): return None, 0, [(r, 1)]
        return None
    def otype(self, n):
        """The old type of n, without rewriting it."""
        if n.t is None: n.t = (self.ot(n),)
        return n.t[0]
    def ot(self, n):
        T = self.oT; k = n.k; c = n.c
        if k == "num": return "int" if num(n.x) is not None else "float" if n.x.lower().endswith("f") else "double"
        if k == "str": return "char *"
        if k == "chr": return "char"
        if k == "id": return self.ov(n.x)
        if k in ("paren", "post"): return self.otype(c[0])
        if k == "cast": return T.norm(n.x) if n.x else None
        if k == "mem":
            b = self.otype(c[0]); s = T.deref(b) if n.x[0] == "->" and b else b; m = T.member(s, n.x[1]) if s else None
            return ("unsigned int" if m[1] == "$bits" else m[1]) if m else None
        if k == "idx": b = self.otype(c[0]); return T.deref(b) if b else None
        if k == "un":
            b = self.otype(c[0])
            return (T.deref(b) if n.x == "*" else T.ptr(b) if n.x == "&" else "int" if n.x == "!" else b if n.x in ("++", "--") or T.size(b) in (4, 8) else "int") if b else None
        if k == "bin":
            if n.x in ("&&", "||", "==", "!=", "<", ">", "<=", ">="): return "int"
            a, b = [T.ptr(T.deref(x)) if x and "[" in x else x for x in (self.otype(c[0]), self.otype(c[1]))]
            if a is None or b is None: return None
            if n.x in ("<<", ">>"): return a if T.size(a) == 4 else "int"
            if T.isptr(a): return "int" if T.isptr(b) else a
            if T.isptr(b): return b
            for u in ("double", "float", "unsigned long", "unsigned int"):
                if u in (a, b): return u
            return "int"
        if k == "asg": return self.otype(c[0])
        if k == "cond": return self.otype(c[1])
        if k == "comma": return self.otype(c[1])
        if k == "call" and c[0].k == "id": q = self.f(c[0].x); return T.norm(q[2]) if q and q[2] else None
        if k == "new": return T.ptr(n.x)
        return None
    def path(self, lin, want):
        """Member of the base struct at a linear address: (text, type) or None."""
        T = self.T; b, off, idx = lin
        if b is None: return None
        S = T.deref(b.n)
        if S not in T.structs: return None
        z = T.structs[S]["size"]; bt = par(b, 15)
        idx = list(idx); sub = None
        for k, (r, sc) in enumerate(idx):
            if z and sc % z == 0 and sc:
                i = r.t if sc == z else "%s * %d" % (par(r, 13), sc // z)
                e = off // z; off -= e * z
                bt = "%s[%s%s]" % (bt, i, " + %d" % e if e > 0 else " - %d" % -e if e < 0 else ""); idx.pop(k); sub = "."; break
        if sub is None:
            if z and (off >= z or off < 0) and not idx:
                if S not in ARRAYS: return None
                bt = "%s[%d]" % (bt, off // z); off %= z; sub = "."
            else: sub = "->"
        if len(idx) > 1: return None
        if idx:                                              # index into an array member
            r, sc = idx[0]; best = None
            for o, n, t in T.structs[S]["fields"]:
                if t and "[" in t and t != "$bits":
                    e = T.deref(t); ez = T.size(e)
                    if ez == sc and o <= off < o + (T.size(t) or 0):
                        k, d = divmod(off - o, ez)
                        ix = r.t + (" + %d" % k if k else "")
                        if d == 0 and (want is None or T.size(e) == want): return "%s%s%s[%s]" % (bt, sub, n, ix), e
                        if e in T.structs:
                            q = T.at(e, d, want)
                            if q: return "%s%s%s[%s].%s" % (bt, sub, n, ix, q[0]), q[1]
            return None
        q = T.at(S, off, want)
        return ("%s%s%s" % (bt, sub, q[0]), q[1]) if q else None
    def access(self, addr, ty, old):
        """`*(ty *)(addr)`."""
        T = self.T; ty = T.norm(ty); a = addr
        while a.k == "paren": a = a.c[0]
        if a.k == "un" and a.x == "&":
            m = a.c[0]
            while m.k == "paren": m = m.c[0]
            if m.k in ("id", "idx", "mem"):
                try: r = self.rw(m)
                except Fail: r = Res("", None, None)
                if r.n and r.n != r.o and r.n != "$bits" and T.size(r.n) == T.size(ty) and "[" not in r.n and r.n not in T.structs and not (T.isptr(ty) and not T.isptr(r.n)): return Res(r.t, old, r.n, r.p, lv=True)
        z = T.size(ty)
        if z is None: return None
        lin = self.linear(addr)
        if lin and lin[0] is not None:
            q = self.path(lin, z)
            if q and T.isptr(ty) and not T.isptr(q[1]): return Res("*(%s *)&%s" % (ty, q[0]), old, ty, 14)
            if q: return Res(q[0], old, q[1], 15, lv=True)
        return None
    def address(self, n):
        """A byte address as `&base->member`: Res or None."""
        T = self.T; lin = self.linear(n)
        if not lin or lin[0] is None or not (lin[1] or lin[2]): return None
        q = self.path(lin, None)
        if not q: return None
        t, m = q
        if "[" in m: return Res(t, "int", m, 15)
        return Res("&" + t, "int", T.ptr(m), 14)
    def bytes_(self, n):
        """n (byte arithmetic on a retyped pointer) with the pointer cast back."""
        a, b = n.c; l = self.rw(a); r = self.rw(b)
        def f(x): return Res("(int)" + par(x, 14), "int", "int", 14, x) if self.T.isptr(x.n) and not self.T.isptr(x.o) else x
        l = f(l); r = f(r)
        return Res("%s %s %s" % (par(l, PREC[n.x]), n.x, par(r, PREC[n.x] + 1)), "int", "int", PREC[n.x])
    # ---------------------------------------------------------------- expressions
    def src(self, n): return self.t[n.s:n.e]
    def rw(self, n):
        if n.new is None:
            r = getattr(self, "r_" + n.k)(n)
            if r.t is not None and "".join(r.t.split()) == "".join(self.t[n.s:n.e].split()): r.t = self.t[n.s:n.e]
            n.new = r
        return n.new
    def splice(self, n, reps):
        """Source of n with children replaced: reps [(child, text)]."""
        out = []; p = n.s
        for c, t in sorted(reps, key=lambda q: q[0].s): out.append(self.t[p:c.s]); out.append(t); p = c.e
        out.append(self.t[p:n.e]); return "".join(out)
    def r_num(self, n):
        v = num(n.x); isf = v is None
        return Res(n.x, "double" if isf and not n.x.lower().endswith("f") else "float" if isf else "int", "double" if isf and not n.x.lower().endswith("f") else "float" if isf else "int", 15, lit=v)
    def r_str(self, n): return Res(self.src(n), "char *", "char *")
    def r_chr(self, n):
        s = self.src(n); return Res(s, "char", "char", 15, lit=0 if s == "'\\0'" else None)
    def r_id(self, n):
        o = self.ov(n.x); w = self.nv(n.x); return Res(n.x, o, w, 15)
    def r_paren(self, n):
        r = self.rw(n.c[0])
        if r.p >= 15 and r.t != self.src(n.c[0]): return r            # brackets that the rewrite made needless
        return Res("(" + r.t + ")", r.o, r.n, 15, r.raw, r.lit, r.lv)
    def r_mem(self, n):
        T = self.T; b = self.rw(n.c[0]); op, nm = n.x
        def st(t, TT):
            if t is None: return None
            return TT.deref(t) if op == "->" else t
        so = st(b.o, self.oT); sn = st(b.n, T)
        fo = self.oT.member(so, nm) if so else None
        if sn and "[" in sn and op == "." and fo and fo[0] == 0 and T.size(sn) == self.oT.size(fo[1]): return Res(b.t, fo[1], sn, b.p, lv=True)
        fm = T.member(sn, nm) if sn else None
        if sn and so and sn in T.structs and fo and (sn != so or fm is None or fm[0] != fo[0]):   # another struct or layout now: same offset
            z = self.oT.size(fo[1]) if fo[1] != "$bits" and "[" not in (fo[1] or "") and self.oT.norm(fo[1]) not in self.oT.structs else None
            if op == "->":
                lv = self.level; self.level = 1; q = self.path((b, fo[0], []), z); self.level = lv
                if q and ("[" in q[1]) == ("[" in (fo[1] or "")): return Res(q[0], fo[1], q[1], 15, lv=True)
            else:
                q = T.at(sn, fo[0], z)
                if q: return Res(par(b, 15) + op + q[0], fo[1], q[1], 15, lv=True)
            if fm and fm[0] == fo[0] and T.isint(fm[1]) and self.oT.isint(fo[1]): return Res(par(b, 15) + op + nm, fo[1], fm[1], 15, lv=True)      # only its width differs
            raise Fail("member %s of %s" % (nm, sn))
        fn = T.member(sn, nm) if sn else None
        ot = fo[1] if fo else None; nt = fn[1] if fn else None
        if ot == "$bits": ot = "unsigned int"
        if nt == "$bits": nt = "unsigned int"
        return Res(par(b, 15) + op + nm, ot, nt, 15, lv=bool(fo and fn and ot != nt))
    def r_idx(self, n):
        T = self.T; b = n.c[0]; i = self.rw(n.c[1]); c = b
        while c.k == "paren": c = c.c[0]
        if c.k == "cast" and T.isptr(T.norm(c.x)) and self.level == 1:
            e = T.deref(T.norm(c.x)); z = T.size(e); a = c.c[0]
            while a.k == "paren": a = a.c[0]
            lin = self.linear(a)
            if lin and lin[0] is not None and z and not lin[2]:
                S = T.deref(lin[0].n); st = T.structs.get(S)
                if st:
                    for o, nm, t in st["fields"]:
                        if o == lin[1] and t and "[" in t and T.size(T.deref(t)) == z:
                            return Res("%s->%s[%s]" % (par(lin[0], 15), nm, i.t), e, T.deref(t), 15, lv=True)
        r = self.rw(b)
        o = self.oT.deref(r.o) if r.o else None; w = T.deref(r.n) if r.n else None
        if r.o and r.n and o != w and T.size(w) != self.oT.size(o): 
            i0 = num(n.c[1].x) if n.c[1].k == "num" else None; z = self.oT.size(o)
            if i0 is not None and z and T.isptr(r.n) and self.level == 1:
                q = self.path((r, i0 * z, []), z)
                if q: return Res(q[0], o, q[1], 15, lv=True)
            if r.o and T.isptr(r.o) and self.level > 1 or i0 is not None and T.isptr(r.o): return Res("((%s)%s)[%s]" % (r.o, par(r, 14), i.t), o, o, 15)
            raise Blame("index of %s now %s" % (r.o, r.n), b)
        return Res("%s[%s]" % (par(r, 15), i.t), o, w, 15, lv=o != w)
    def r_un(self, n):
        T = self.T; c = n.c[0]
        if n.x == "*":
            q = c
            while q.k == "paren": q = q.c[0]
            if q.k == "cast" and T.isptr(T.norm(q.x)):
                r = self.access(q.c[0], T.deref(T.norm(q.x)), self.oT.deref(self.oT.norm(q.x)))
                if r: return r
            r = self.rw(c); o = self.oT.deref(r.o) if r.o else None; w = T.deref(r.n) if r.n else None
            if r.o and r.n and o != w and (T.size(w) != self.oT.size(o)): 
                q = self.path((r, 0, []), self.oT.size(o)) if self.level == 1 and T.isptr(r.n) and self.oT.size(o) else None
                if q: return Res(q[0], o, q[1], 15, lv=True)
                if T.isptr(r.o): return Res("*(%s)%s" % (r.o, par(r, 14)), o, o, 14)
                raise Blame("deref of %s now %s" % (r.o, r.n), c)
            return Res("*" + par(r, 14), o, w, 14, lv=o != w)
        if n.x == "&" and self.level == 1:
            m = c
            while m.k == "paren": m = m.c[0]
            if m.k == "mem" and m.x[0] == "->":
                try: r = self.rw(c)
                except Fail: r = None
                if r is None or r.n and "[" in r.n and "[" not in (r.o or "["):          # a placeholder byte that is now a record or an array
                    lin = self.linear(n); q = self.path(lin, None) if lin and lin[0] is not None else None
                    if q: return Res(q[0], self.otype(n), q[1], 15) if "[" in q[1] else Res("&" + q[0], self.otype(n), T.ptr(q[1]), 14)
        r = self.rw(c)
        if n.x == "&":
            if r.t.startswith("*") and r.p == 14 and c.k == "un": return Res("&" + r.t, T.ptr(r.o), T.ptr(r.n), 14)
            return Res("&" + par(r, 14), self.oT.ptr(r.o) if r.o else None, T.ptr(r.n) if r.n else None, 14)
        if n.x in ("++", "--"):
            if T.isptr(r.n) and r.o != r.n and (not T.isptr(r.o) or T.size(T.deref(r.n)) != self.oT.size(self.oT.deref(r.o))): raise Blame("step of retyped pointer", n.c[0])
            return Res(n.x + par(r, 14), r.o, r.n, 14)
        if n.x == "!": r = self.flag(r)
        if n.x == "!": return Res("!" + par(r, 14), "int", "int", 14)
        r = self.value(r)
        t = r.n if r.n in ("float", "double") else "unsigned int" if T.size(r.n) == 4 and T.isint(r.n) and not self.signed(r.n) else "int" if T.isint(r.n) else None
        return Res(n.x + (" " if r.t[:1] == n.x else "") + par(r, 14), t, t, 14, lit=-r.lit if r.lit and n.x == "-" else None)
    def r_post(self, n):
        r = self.rw(n.c[0]); T = self.T
        if T.isptr(r.n) and r.o != r.n and (not T.isptr(r.o) or T.size(T.deref(r.n)) != self.oT.size(self.oT.deref(r.o))): raise Blame("step of retyped pointer", n.c[0])
        return Res(par(r, 15) + n.x, r.o, r.n, 15)
    def r_cast(self, n):
        T = self.T; ct = T.norm(n.x) if n.x else None; co = self.oT.norm(n.x) if n.x else None; c = n.c[0]
        if ct is None:
            r = self.rw(c); return Res(self.t[n.s:c.s] + par(r, 14), None, None, 14)
        if T.isptr(ct) and self.level == 1:
            a = self.address(c)
            if a:
                nt = a.n if "[" not in a.n else T.ptr(T.deref(a.n))
                if nt == ct: return Res(a.t, co, ct, a.p)
                return Res(self.casttext(n) + par(a, 14), co, ct, 14, a)
        r = self.rw(c); rn = r.n; ro = self.otype(c); k = c
        while k.k == "paren": k = k.c[0]
        if id(k) in self.moved and T.size(ct) == 1: self.moved.add(id(n)); return Res(r.t, co, r.n, r.p)      # (bool)(flags & 0x100000) would lose the bit
        if rn and "[" in rn: rn = T.ptr(T.deref(rn))
        if rn == ct and ro != rn and not (r.lv and T.isint(ct)): return Res(r.t, co, ct, r.p, r.raw, r.lit)
        q = r
        if T.isptr(ct) and r.raw is not None and (T.isptr(r.raw.n)) and r.raw.n != r.raw.o:       # (T *)(int)p
            q = r.raw
            if q.n == ct: return Res(q.t, co, ct, q.p)
        return Res(self.casttext(n) + par(q, 14), co, ct, 14, q, r.lit)
    def bits(self, n, c, inv=False):
        """n reads part of a 32-bit member (`*(byte *)(p + 0x2a)`) and c is a mask: (the member, the mask moved into place)."""
        T = self.T
        while n.k == "paren": n = n.c[0]
        if self.level > 2 or n.k != "un" or n.x != "*": return None
        q = n.c[0]
        while q.k == "paren": q = q.c[0]
        if q.k != "cast" or not T.isptr(T.norm(q.x)): return None
        z = T.size(T.deref(T.norm(q.x))); lin = self.linear(q.c[0]); v = num(c.x) if c.k == "num" else None
        if not lin or lin[0] is None or lin[2] or v is None or z not in (1, 2, 4): return None
        S = T.deref(lin[0].n); st = T.structs.get(S)
        for o, nm, t in st["fields"] if st else ():
            if o < lin[1] < o + 4 and t in ("unsigned int", "unsigned long"):
                k = 8 * (lin[1] - o); w = 8 * min(z, 4 - lin[1] + o)
                if inv: v = ~v & ((1 << w) - 1)
                if v >> (32 - k) or inv and not v: return None
                m = v << k; return Res("%s->%s" % (par(lin[0], 15), nm), t, t, 15), ("~" if inv else "") + "0x%x" % m
        return None
    def r_bin(self, n):
        T = self.T; a, b = n.c; op = n.x
        if op == "&":
            q = self.bits(a, b)
            if q: self.moved.add(id(n)); return Res(self.splice(n, [(a, q[0].t), (b, q[1])]), "int", "unsigned int", PREC["&"])
        if op == ">>" and b.k == "num" and num(b.x) in (0x10, 0x18) and self.level < 3:      # a short or char read through its int
            q = a
            while q.k == "paren": q = q.c[0]
            if q.k == "un" and q.x == "*":
                h = q.c[0]
                while h.k == "paren": h = h.c[0]
                if h.k == "cast" and T.norm(h.x) == "int *":
                    z = 2 if num(b.x) == 0x10 else 1; lin = self.linear(h.c[0])
                    if lin and lin[0] is not None:
                        p = self.path((lin[0], lin[1] + 4 - z, lin[2]), z)
                        if p and T.isint(p[1]) : return Res(p[0], "int", p[1], 15)
        l = self.rw(a); r = self.rw(b)
        if op in ("&&", "||"): l = self.flag(l); r = self.flag(r)
        if op in ("&&", "||"): return Res(self.splice(n, [(a, par(l, PREC[op])), (b, par(r, PREC[op] + 1))]), "int", "int", PREC[op])
        lp = T.isptr(l.n); rp = T.isptr(r.n)
        if op in ("==", "!=", "<", ">", "<=", ">="):
            if lp and rp:
                if l.n != r.n:
                    if op in ("==", "!="): r = self.coerce(r, l.n)
            elif lp and T.isint(r.n) and not (r.lit == 0 and op in ("==", "!=")):
                if op in ("==", "!=") and r.raw is not None and T.isptr(r.raw.n): r = self.coerce(r, l.n)
                else: l = self.coerce(l, l.o if T.isint(l.o) else "int")
            elif rp and T.isint(l.n) and not (l.lit == 0 and op in ("==", "!=")):
                if op in ("==", "!=") and l.raw is not None and T.isptr(l.raw.n): l = self.coerce(l, r.n)
                else: r = self.coerce(r, r.o if T.isint(r.o) else "int")
            l = self.value(l); r = self.value(r)
            return Res(self.splice(n, [(a, par(l, PREC[op])), (b, par(r, PREC[op] + 1))]), "int", "int", PREC[op])
        if op in "+-" and (lp and l.o != l.n or rp and r.o != r.n):
            oe = lambda x: T.size(self.oT.deref(x.o)) if x.o and T.isptr(x.o) else 1
            ne = lambda x: T.size(T.deref(x.n)) if T.isptr(x.n) else 1
            if not (oe(l) == ne(l) and oe(r) == ne(r)):
                q = self.address(n) if self.level == 1 else None
                if q: return q
                if any(T.isptr(x.o) for x in (l, r)):
                    y, x = (a, l) if T.isptr(l.o) else (b, r)
                    if T.isptr(x.o) and T.isptr(x.n) and (T.isint(l.n) or T.isint(r.n)):
                        cx = Res("(%s)%s" % (x.o, par(x, 14)), x.o, x.o, 14, x)
                        return Res(self.splice(n, [(a, par(cx if x is l else l, PREC[op])), (b, par(cx if x is r else r, PREC[op] + 1))]), x.o, x.o, PREC[op])
                    raise Blame("pointer arithmetic on %s now %s" % (x.o, x.n), y)
                return self.bytes_(n)
        if op in "+-" and self.level >= 2 and (lp and T.isint(l.o) or rp and T.isint(r.o)): return self.bytes_(n)
        l = self.value(l); r = self.value(r)
        def arith(x, y):
            if x is None or y is None: return None
            if T.isptr(x): return ("int" if T.isptr(y) else x)
            if T.isptr(y): return y
            if "double" in (x, y): return "double"
            if "float" in (x, y): return "float"
            for u in ("unsigned long", "unsigned int"):
                if u in (x, y): return u
            return "int"
        dec = lambda t: T.ptr(T.deref(t)) if t and "[" in t else t
        o = arith(dec(l.o), dec(r.o)); w = arith(dec(l.n), dec(r.n))
        if op in ("*", "/", "%", "&", "|", "^", "<<", ">>") and (lp or rp):
            if lp: l = self.coerce(l, "int")
            if rp: r = self.coerce(r, "int")
            w = "int"
        if op in ("<<", ">>"): o = o and ("int" if self.signed(l.o) or T.size(l.o) != 4 else l.o); w = o
        lit = None
        return Res(self.splice(n, [(a, par(l, PREC[op])), (b, par(r, PREC[op] + 1))]), o, w, PREC[op], lit=lit)
    def r_asg(self, n):
        if n.x in ("|=", "&="):
            q = self.bits(n.c[0], n.c[1], n.x == "&=")
            if q: return Res(self.splice(n, [(n.c[0], q[0].t), (n.c[1], q[1])]), "unsigned int", "unsigned int", 2)
        T = self.T; l = self.rw(n.c[0]); r = self.rw(n.c[1])
        if l.t.startswith("(") and n.c[0].k == "cast": raise Fail("assignment to a cast")
        if n.x == "=" and T.isfloat(l.n) and T.isint(l.o) and not (T.isfloat(r.n) and T.isint(r.o)):      # an integer stored as a float's bits
            import struct
            if r.lit is not None: r = Res(flt(struct.unpack("<f", struct.pack("<I", r.lit & 0xffffffff))[0]), "int", "float")
            else: l = self.value(l)
        elif n.x == "=" and T.isint(l.n) and T.isfloat(l.o): l = self.value(l)
        elif n.x == "=": r = self.coerce(r, l.n) if (l.n, r.n) != (l.o, r.o) or l.raw or r.t != self.src(n.c[1]) else r
        elif T.isptr(l.n) and l.o != l.n:
            z = T.size(T.deref(l.n)); oz = self.oT.size(self.oT.deref(l.o)) if T.isptr(l.o) else 1
            if z != oz:
                if n.x in ("+=", "-=") and r.lit is not None and z and r.lit * oz % z == 0: r = Res(str(r.lit * oz // z), "int", "int")
                else: raise Blame("compound assignment to retyped pointer", n.c[0])
        else: r = self.value(r)
        if l.lv and T.isint(l.o) and T.isint(l.n) and l.o != l.n and n.x in ("/=", "%=", ">>=") and self.signed(l.o) != self.signed(l.n): raise Fail("sign of compound assignment")
        return Res(self.splice(n, [(n.c[0], par(l, 3)), (n.c[1], r.t if r.p >= 2 else "(" + r.t + ")")]), l.o, l.n, 2)
    def r_cond(self, n):
        T = self.T; c = self.flag(self.rw(n.c[0])); a = self.rw(n.c[1]); b = self.rw(n.c[2])
        if T.isptr(a.n) and (T.isint(b.n) and b.lit != 0 or T.isptr(b.n) and b.n != a.n): b = self.coerce(b, a.n)
        elif T.isptr(b.n) and T.isint(a.n) and a.lit != 0: a = self.coerce(a, b.n)
        else: a = self.value(a); b = self.value(b)
        x = a if a.lit != 0 or not T.isptr(b.n) else b
        return Res(self.splice(n, [(n.c[0], par(c, 4)), (n.c[1], par(a, 2)), (n.c[2], par(b, 3))]), x.o, x.n, 3)
    def r_comma(self, n):
        a = self.rw(n.c[0]); b = self.rw(n.c[1]); return Res(self.splice(n, [(n.c[0], a.t), (n.c[1], b.t)]), b.o, b.n, 1)
    def r_call(self, n):
        f = n.c[0]; sig = None
        if f.k == "id":
            sig = self.f(f.x)
            if sig is None and self.nv(f.x) is None and self.T.is_type(f.x): sig = (f.x, None, f.x)
        g = self.rw(f); reps = [(f, g.t)]
        for i, a in enumerate(n.c[1:]):
            r = self.rw(a)
            if sig and sig[1] and i < len(sig[1]):
                if r.n != r.o or r.lv or i in (sig[3] if len(sig) > 3 else ()): r = self.coerce(r, sig[1][i])
            elif sig is None or sig[1] is None:
                r = self.value(r)
                if f.k != "id" and self.T.isptr(r.n) and self.T.isint(r.o): r = self.coerce(r, r.o)      # through a function pointer, whose type stays
            reps.append((a, r.t if r.p >= 2 else "(" + r.t + ")"))
        ro = self.oT.norm(sig[2]) if sig and sig[2] else None; rn = self.T.norm(sig[0]) if sig and sig[0] else None
        return Res(self.splice(n, reps), ro, rn, 15)
    def r_new(self, n):
        t = self.T.ptr(n.x); return Res(self.splice(n, [(c, self.rw(c).t) for c in n.c]), t, t, 14)
    def r_delete(self, n): return Res(self.splice(n, [(c, self.rw(c).t) for c in n.c]), "void", "void", 14)
    def r_sizeof(self, n): return Res(self.splice(n, [(c, self.rw(c).t) for c in n.c]), "unsigned int", "unsigned int", 14)
    def r_init(self, n): return Res(self.splice(n, [(c, self.rw(c).t) for c in n.c]), None, None, 15)
    def r_ctor(self, n): return Res(self.splice(n, [(c, self.rw(c).t) for c in n.c]), None, None, 15)

# ---------------------------------------------------------------------------------------------------------------- the project
GENERIC = {"int", "unsigned int", "unsigned long", "long", "char *", "unsigned char *", "signed char *", "void *", "int *", "unsigned long *", "unsigned int *", "Menu *"}
SRC = [p for p in sorted((R / "trek").rglob("*")) if p.suffix in (".c", ".cpp") and p.parent.name not in ("hmi", "scitech")]
HDR = [R / "src/include/types.h", R / "src/include/runtime.h"] + [p for p in sorted((R / "trek/include").glob("*.h"))]

def split_args(a):
    out = []; d = 0; cur = ""
    for c in a:
        if c in "([": d += 1
        elif c in ")]": d -= 1
        if c == "," and d == 0: out.append(cur); cur = ""
        else: cur += c
    return out + [cur] if cur.strip() or out else []

def param(T, a):
    """'int ship' -> ('int', 'ship', start of name) ; None when it is no simple parameter."""
    a0 = a; a = a.strip()
    if a in ("", "void"): return None
    m = re.match(r"^(.*?)(\b[A-Za-z_]\w*)?\s*((?:\[[^\]]*\]\s*)*)$", a, re.S)
    if not m or "(" in a or "..." in a: return ("?", None)
    ty, nm, arr = m[1], m[2], m[3]
    if nm and (not ty.strip() or T.is_type(nm)): ty += nm; nm = None
    if arr: ty += " *"
    return (ty, nm)

class Func: pass

class Project:
    """All of trek/, its old types (headers as committed) and new types (headers as edited)."""
    def __init__(self, old_headers, alias=None, targets=(), dirs=(), black=(), log=print, skip=()):
        self.skip = set(skip)
        self.dirs = set(dirs)
        self.log = log; self.alias = alias or {}
        self.old_headers = old_headers; self.new_headers = {p: p.read_bytes().decode() for p in HDR if p.exists()}; self.cache = {}
        for t in self.new_headers.values():
            for m in re.finditer(r"(?m)^(?:class|struct) (\w+) : (?:public )?(\w+) \{", t): BASES[m[1]] = m[2]
        self.oT = self.types(old_headers); self.T = self.newtypes(self.new_headers)
        self.targets = set(targets); self.text = {p: p.read_bytes().decode() for p in SRC}; self.funcs = []; self.byname = collections.defaultdict(list)
        self.votes = {}; self.black = set(black); self.fixed = {}; self.lvl = collections.Counter(); self.conf = collections.Counter(); self.ftypes = {}; self.keep = {}; self.hp = {}
        self.gold = {}; self.sold = {}
        ht = "\n".join(old_headers.values()); self.scan_globals(ht, self.gold, None)
        for p in SRC: self.load(p)
    def newtypes(self, texts):
        T = X.Types()
        for a, b in self.alias.items():
            if a != b: T.alias[a] = b
        for _ in range(2):
            for t in texts.values(): T.load(t)
        for a, b in self.alias.items():
            T.names.add(a)
            if a != b: T.structs.pop(a, None)
        return T
    def visible(self, p, H):
        """The headers of H that p includes, directly or not, in order."""
        by = {h.name: h for h in H}; out = []
        def go(t):
            for n in re.findall(r'(?m)^[ \t]*#[ \t]*include[ \t]+"(?:[^"\n]*/)?([^"/\n]+)"', t):
                h = by.get(n)
                if h and h not in seen: seen.add(h); go(H[h]); out.append(h)
        seen = set(); go(self.text[p]); return out
    def context(self, p):
        """(old types, new types, prototypes) that p sees."""
        a = self.visible(p, self.old_headers) + [h for h in self.old_headers if h.name in self.extra_old and h.stem.split("_")[0].capitalize() + "State" in self.text[p]]; b = self.visible(p, self.new_headers); k = (tuple(a), tuple(b))
        if k not in self.cache:
            keep = self.sold; self.sold = {}
            for h in a: self.scan_protos(self.old_headers[h], None)
            q = self.sold; self.sold = keep
            self.cache[k] = (self.types({h: self.old_headers[h] for h in a}), self.newtypes({h: self.new_headers[h] for h in b}), q)
        return self.cache[k]
    def types(self, texts):
        T = X.Types()
        for _ in range(2):
            for t in texts.values(): T.load(t)
        return T
    def scan_globals(self, t, G, L):
        b = X.nopp(X.blank(t)); T = L or self.oT
        for m in re.finditer(r"^[ \t]*(?:extern|static)?[ \t]*((?:(?:const|unsigned|signed|struct|class|volatile)\s+)*\w+(?:[ \t]+(?:int|char|short|long))*)([ \t\*]+)(g_\w+|\w+)[ \t]*((?:\[[^\]]*\])*)[ \t]*(?:=[^;{(]*)?;", b, re.M):
            if m[1].split()[0] in ("return", "typedef", "goto", "else", "delete", "case") or not (m[3].startswith("g_") or m[0].lstrip().startswith("extern") or m[0].lstrip().startswith("static")): continue
            G.setdefault(m[3], m[1] + " " + m[2].strip() + re.sub(r"\[\s*\]", "[1]", m[4]))
    def scan_protos(self, t, p):
        b = X.nopp(X.blank(t)); T = self.oT
        for m in re.finditer(r"^[ \t]*((?:extern(?:\s+\"_*\")?\s+|static\s+|inline\s+|const\s+|unsigned\s+|signed\s+|struct\s+|class\s+)*\w+[\w \t]*?[\s\*]+)(\w+)\s*\(([^;{}()]*)\)\s*;", b, re.M):
            r = re.sub(r'extern(\s+"_*")?|static|inline', "", m[1])
            if m[2] in ("return", "else") or r.split()[:1] in (["return"], ["else"]): continue
            a = split_args(m[3]); ps = [param(T, x) for x in a]
            if any(x and x[1] is None and not T.is_type(re.sub(r"[\s\*].*", "", re.sub(r"^(const|struct|class|unsigned|signed)\s+", "", x[0].strip()))) and x[0] != "?" and "unsigned" not in x[0] for x in ps): continue
            q = (r, None if any(x and x[0] == "?" for x in ps) or "..." in m[3] else [x[0] for x in ps if x])
            k = (p, m[2]) if p else m[2]
            if k not in self.sold or self.sold[k][1] is None: self.sold[k] = q
    def load(self, p):
        import sigs
        t = self.text[p]; b = X.nopp(X.blank(t)); C = self.context(p); L = C[0].copy(); L.load(t); L.load(t); N_ = C[1].copy(); self.hp[p] = C[2]
        N_.load(t); N_.load(t)
        for a, z in self.alias.items():
            if a == z and a in C[1].structs: N_.structs[a] = C[1].structs[a]
            else: N_.structs.pop(a, None)
        G = {}; self.scan_globals(t, G, L); self.scan_protos(t, p); self.ftypes[p] = (L, N_, G); self.keep[p] = dict(N_.structs)
        for n, r, a, st, i, j in sigs.defs_in(t):
            k = b.index("{", j); e = X.match(b, k); f = Func(); f.p = p; f.n = n; f.key = (p.name, n); f.i = i; f.k = k; f.e = e + 1; f.ret = r; f.static = st
            m = sigs.SIG.match(b, i); f.ps = m.start(3); f.pe = m.end(3); f.pt = t[f.ps:f.pe]
            f.params = [param(L, X.blank(x)) for x in split_args(X.blank(f.pt))]; f.params = [x for x in f.params if x]
            try: f.a = X.Parser(b, k, e + 1, L).body()
            except Exception as x: f.a = None
            f.loc = {}
            for ty, nm in f.params:
                if nm: f.loc[nm] = ty
            if f.a:
                for d in f.a.decls: f.loc.setdefault(d["name"], d["type"])
            f.words = set(re.findall(r"\w+", b[i:e + 1])); self.funcs.append(f); self.byname[n].append(f)
            if n not in self.sold and "::" not in n: self.sold[n] = (r, None if any(x[0] == "?" for x in f.params) else [x[0] for x in f.params])
    # ---------------------------------------------------------------- types of names
    def scope(self, f):
        L, N_, G = self.ftypes[f.p]; frozen = self.lvl[f.key] >= 4
        def ov(x):
            if x in f.loc: return L.norm(f.loc[x])
            t = G.get(x) or self.gold.get(x); return L.norm(t) if t else None
        def nv(x):
            if x in f.loc:
                v = None if frozen else self.votes.get(("v", f.key, x)); return v or N_.norm(f.loc[x])
            if (f.p.name, x) in ((0, 0),): return None
            v = self.votes.get(("g", x)); t = G.get(x) or self.gold.get(x); return (v if t else None) or (N_.norm(t) if t else None)
        def fn(x):
            s = self.sold.get((f.p, x)) or self.hp[f.p].get(x) or self.sold.get(x)
            d = self.byname.get(x)
            if s is None: return None
            ps = s[1]
            if ps is not None and d: ps = [self.votes.get(("v", d[0].key, d[0].params[i][1]), y) if i < len(d[0].params) and self.lvl[d[0].key] < 4 else y for i, y in enumerate(ps)]
            r = self.votes.get(("r", x), s[0]); return (r, ps, s[0], {i for i, y in enumerate(ps or ()) if y != s[1][i]})
        return ov, nv, fn
    def rewriter(self, f):
        L, N_, G = self.ftypes[f.p]; ov, nv, fn = self.scope(f)
        w = Rewriter(self.text[f.p], N_, ov, nv, fn, None, min(self.lvl[f.key] or 1, 3), L)
        for e in self.tops(f):
            for n in walk(e): n.new = None; n.t = None
        return w
    def tops(self, f):
        r = list(f.a.exprs); return r
    # ---------------------------------------------------------------- inference
    def target(self, T, r):
        """The struct pointer type a rewritten expression really has, looking through a cast."""
        for q in (r.raw, r):
            if q is not None and q.n and "[" not in q.n and q.n.count("*") == 1 and T.isptr(q.n) and T.deref(q.n) in self.targets: return q.n
        return None
    def vote(self, key, t, why=""):
        if key in self.black or t is None: return False
        if key[0] in "vr" and self.dirs:
            d = self.byname[key[1][1] if key[0] == "v" else key[1]]
            if not any(f.p.parent.name in self.dirs for f in d if key[0] == "r" or f.key == key[1]): return False
        o = self.votes.get(key)
        if o == t or key in self.fixed: return False
        if o is not None and self.T.isptr(o) and self.T.isptr(t):
            a, b = self.T.deref(o), self.T.deref(t)
            if derives(a, b):
                if why.startswith("arg "): self.votes[key] = t; return True      # a parameter takes the common base
                return False
            if derives(b, a): return False
        if o is not None: self.conf[key] += 1; self.black.add(key); self.votes.pop(key); self.log("  conflict", key, o, t, why); return True
        self.votes[key] = t; return True
    def keyof(self, f, n):
        """What a node names, when its type may be changed."""
        while n.k in ("paren", "cast"): n = n.c[0]
        L, N_, G = self.ftypes[f.p]
        if n.k == "id":
            if n.x in f.loc:
                return ("v", f.key, n.x) if L.norm(f.loc[n.x]) in GENERIC else None
            t = G.get(n.x) or self.gold.get(n.x)
            return ("g", n.x) if t and L.norm(t) in GENERIC and n.x.startswith("g_") else None
        if n.k == "mem" and n.c[0].new is not None:
            b = n.c[0].new; s = N_.deref(b.n) if n.x[0] == "->" and b.n else b.n
            so = L.deref(b.o) if n.x[0] == "->" and b.o else b.o
            if s and s == so and s not in self.targets:
                m = L.member(s, n.x[1])
                if m and m[1] in GENERIC: return ("m", s, n.x[1], None if s in self.oT.structs else f.p.name)
        if n.k == "call" and n.c[0].k == "id":
            q = self.sold.get((f.p, n.c[0].x)) or self.hp[f.p].get(n.c[0].x) or self.sold.get(n.c[0].x)
            if q and n.c[0].x in self.byname and L.norm(q[0]) in GENERIC: return ("r", n.c[0].x)
        return None
    def infer_one(self, f):
        w = self.rewriter(f); ch = False; T = w.T; ov, nv, fn = self.scope(f)
        def pair(a, b):
            nonlocal ch
            for x, y in ((a, b), (b, a)):
                if y.new is None: continue
                t = self.target(T, y.new)
                if t:
                    k = self.keyof(f, x)
                    if k and self.votes.get(k) != t: ch |= self.vote(k, t, "%s:%s" % (f.key, self.text[f.p][min(x.s, y.s):max(x.e, y.e)][:80]))
        for e in self.tops(f):
            try: w.rw(e)
            except Blame as x:
                if x.var:
                    k = ("v", f.key, x.var) if x.var in f.loc else ("g", x.var)
                    if k in self.votes: self.black.add(k); self.votes.pop(k); self.log("  drop", k, x); return True
            except Fail: pass
            for n in walk(e):
                if n.k == "asg" and n.x == "=": pair(n.c[0], n.c[1])
                elif n.k == "bin" and n.x in ("==", "!="): pair(n.c[0], n.c[1])
                elif n.k == "call" and n.c[0].k == "id":
                    g = n.c[0].x; d = self.byname.get(g); s = fn(g)
                    if not s: continue
                    for i, a in enumerate(n.c[1:]):
                        if a.new is None: continue
                        t = self.target(T, a.new)
                        if t and d and i < len(d[0].params) and d[0].params[i][1]:
                            pt = self.ftypes[d[0].p][0].norm(d[0].params[i][0]); k = ("v", d[0].key, d[0].params[i][1])
                            if pt in GENERIC and self.votes.get(k) != t: ch |= self.vote(k, t, "arg %d of %s in %s" % (i, g, f.key))
                        pt = T.norm(s[1][i]) if s[1] and i < len(s[1]) else (self.votes.get(("v", d[0].key, d[0].params[i][1])) if d and i < len(d[0].params) else None)
                        if pt and T.isptr(pt) and T.deref(pt) in self.targets:
                            k = self.keyof(f, a)
                            if k and self.votes.get(k) != pt: ch |= self.vote(k, pt, "to %s in %s" % (g, f.key))
        for d in f.a.decls:
            if d.get("init") is not None and d["init"].new is not None:
                t = self.target(T, d["init"].new); k = ("v", f.key, d["name"])
                if t and L_generic(self.ftypes[f.p][0], d["type"]) and self.votes.get(k) != t: ch |= self.vote(k, t, "init in %s" % (f.key,))
        for r in f.a.rets:
            if r.new is not None:
                t = self.target(T, r.new)
                if t and L_generic(self.ftypes[f.p][0], f.ret) and self.votes.get(("r", f.n)) != t: ch |= self.vote(("r", f.n), t, "return in %s" % (f.key,))
        return ch
    def members(self):
        """Apply the member votes to the new layouts."""
        for k, t in self.votes.items():
            if k[0] != "m": continue
            for p, (L, N_, G) in self.ftypes.items():
                if k[3] and p.name != k[3] or k[1] not in N_.structs: continue
                s = N_.structs[k[1]]; N_.structs[k[1]] = dict(s, fields=[(o, n, t if n == k[2] else y) for o, n, y in s["fields"]])
    def infer(self):
        """Votes from scratch, again whenever a contradiction took a variable out (what was concluded from it goes too)."""
        for k in range(12):
            nb = len(self.black); self.votes = dict(self.fixed)
            for p, (L, N_, G) in self.ftypes.items():
                for a, y in self.keep[p].items(): N_.structs[a] = y
            self.pass_()
            if len(self.black) == nb: break
    def pass_(self, rounds=12):
        todo = [f for f in self.funcs if f.a]
        for it in range(rounds):
            before = dict(self.votes); nblack = len(self.black)
            for f in todo: self.infer_one(f)
            self.members(); diff = {k for k in set(before) | set(self.votes) if before.get(k) != self.votes.get(k)}
            if not diff: break
            names = {k[1][1] if k[0] == "v" else k[1] for k in diff} | {k[2] for k in diff if k[0] == "m"}
            todo = [f for f in self.funcs if f.a and names & (f.words | {f.n})]
    # ---------------------------------------------------------------- output
    def relevant(self, f):
        """Does f use anything whose type changes?"""
        if self.rel is None:
            L = {k[2] if k[0] in "m" else k[1] for k in self.votes if k[0] != "v"} | {k[1][1] for k in self.votes if k[0] == "v"}
            self.rel = L | set(self.alias) | self.targets | {n for n, t in self.gold.items() if self.oT.deref(self.oT.norm(t) or "") in self.targets}
        return bool(self.rel & (f.words | {f.n}))
    def emit_func(self, f):
        """New text of f from its return type to its closing brace, or None when nothing changes."""
        if not self.relevant(f) or f.p.name in self.skip: return None
        t = self.text[f.p]; reps = []; frozen = self.lvl[f.key] >= 4; w = self.rewriter(f)
        L, N_, G = self.ftypes[f.p]; done = set()
        rv = self.votes.get(("r", f.n))
        for d in f.a.decls:
            if "group" not in d or id(d["group"]) in done: continue
            D = d["group"]; done.add(id(D)); V = {x["name"]: None if frozen else self.votes.get(("v", f.key, x["name"])) for x in D}
            alias = any(a in re.findall(r"\w+", D[0]["base"]) for a in self.alias)
            def itext(x, want):
                i = x["init"]
                if i is None: return ""
                r = w.rw(i) if i.k != "ctor" else None
                if r is None: return t[i.s:i.e]
                r = w.coerce(r, want or x["type"]); return " = " + r.t
            if not any(V.values()) and not alias:
                for x in D:
                    i = x["init"]
                    if i is not None and i.k not in ("ctor",):
                        r = w.coerce(w.rw(i), x["type"])
                        if r.t != t[i.s:i.e]: reps.append((i.s, i.e, r.t))
                continue
            ls = t.rfind("\n", 0, D[0]["bs"]) + 1; ind = re.match(r"[ \t]*", t[ls:])[0]; nl = "\r\n" if "\r\n" in t[ls:D[0]["end"] + 2] else "\n"; out = []
            for x in D:
                ty = V[x["name"]]
                if ty: out.append("%s%s%s;" % (ty if ty.endswith("*") else ty + " ", x["name"], itext(x, ty)))
                else:
                    bs = D[0]["base"]
                    for a, z in self.alias.items(): bs = re.sub(r"\b(?:struct\s+)?%s\b" % a, z, bs)
                    a0 = t[x["ns"] + len(x["name"]):x["init"].s if x["init"] is not None and x["init"].k != "ctor" else x["de"]]
                    a0 = a0.rstrip().rstrip("=").rstrip() if x["init"] is not None and x["init"].k != "ctor" else a0
                    out.append("%s %s%s%s%s;" % (bs, x["stars"], x["name"], a0, itext(x, bs + " " + x["stars"] + x["arr"]) if x["init"] is None or x["init"].k != "ctor" else ""))
            reps.append((D[0]["bs"], D[0]["end"], (nl + ind).join(out)))
        inits = [(a, b) for a, b, _ in reps]
        dspans = [(d["group"][0]["bs"], d["end"]) for d in f.a.decls if "group" in d]
        rets = {id(r) for r in f.a.rets}
        for e in f.a.exprs:
            if any(a <= e.s and e.e <= b for a, b in dspans): continue
            r = w.flag(w.rw(e)); w.check(e, id(e) not in rets)
            if id(e) in rets:
                r = w.coerce(r, rv or f.ret) if N_.norm(rv or f.ret) != "void" else r
            if r.t != t[e.s:e.e]: reps.append((e.s, e.e, r.t))
        sig = self.newparams(f.pt, {i: self.votes[("v", f.key, x[1])] for i, x in enumerate(f.params) if x[1] and not frozen and ("v", f.key, x[1]) in self.votes})
        if sig != f.pt: reps.append((f.ps, f.pe, sig))
        if rv:
            m = re.search(r"\b%s\s*$" % re.escape(f.n), t[f.i:f.ps - 1]); st = "static " if f.static else ""
            reps.append((f.i, f.i + m.start(), st + (rv if rv.endswith("*") else rv + " ")))
        if not reps: return None
        out = []; q = f.i
        for a, b, s in sorted(reps): out.append(t[q:a]); out.append(s); q = b
        u = "".join(out) + t[q:f.e]
        for a, b in self.post: u = re.sub(a, b, u)
        return u
    def newparams(self, pt, ch):
        a = split_args(pt); out = []; k = -1
        for x in a:
            q = param(self.oT, X.blank(x))
            if q: k += 1
            if q and k in ch or q and any(re.search(r"\b%s\b" % z, x) for z in self.alias):
                ld = re.match(r"\s*", x)[0]; ty = ch.get(k)
                if ty: out.append(ld + (ty if ty.endswith("*") else ty + " ") + (q[1] or "")); continue
                for z, y in self.alias.items(): x = re.sub(r"\b(?:struct\s+)?%s\b" % z, y, x)
            out.append(x)
        return ",".join(out).rstrip() if not a or out != a else pt
    def fix_outside(self, t, p, hdr=False):
        """Prototypes, extern declarations and struct members outside function bodies."""
        for (k, *rest), ty in self.votes.items():
            if k == "g":
                t = re.sub(r"(?m)^([ \t]*(?:extern[ \t]+|static[ \t]+)?)(?:const[ \t]+)?(?:unsigned[ \t]+)?\w+(?:[ \t]+(?:int|char|long))?[ \t\*]+(%s[ \t]*[;=])" % rest[0], lambda m: m[1] + ty + m[2], t)
            elif k == "m" and (rest[2] is None and hdr or rest[2] == p.name):
                m = re.search(r"\b(?:struct|class)\s+%s\s*\{" % rest[0], t)
                if m:
                    e = X.match(X.blank(t), m.end() - 1)
                    b = re.sub(r"(?m)^([ \t]*)[\w \t\*]+?\b%s[ \t]*;" % rest[1], lambda q: q[1] + ty + rest[1] + ";", t[m.end():e]); t = t[:m.end()] + b + t[e:]
        b = X.nopp(X.blank(t)); reps = []; fwd = set()
        P = {}
        for (k, *rest), ty in self.votes.items():
            if k == "v":
                for d in self.byname[rest[0][1]]:
                    if d.key == rest[0] and self.lvl[d.key] < 4:
                        for i, x in enumerate(d.params):
                            if x[1] == rest[1]: P.setdefault(rest[0][1], {})[i] = ty
        for m in re.finditer(r"^([ \t]*(?:extern(?:\s+\"_*\")?\s+)?(?:static\s+)?)((?:const\s+|unsigned\s+|struct\s+|class\s+)*\w+[ \t\*]*[ \t\*])(\w+)(\s*\()([^;{}()]*)(?=\)\s*;)", b, re.M):
            n = m[3]
            if m[2].split()[0] in ("return", "else", "goto", "case"): continue
            rv = self.votes.get(("r", n)); ch = P.get(n) if m[5].strip() not in ("...", "", "void") else None
            al = any(re.search(r"\b%s\b" % z, m[0]) for z in self.alias)
            if not (rv or ch or al) or n not in self.byname and not al: continue
            if rv: reps.append((m.start(2), m.end(2), rv if rv.endswith("*") else rv + " "))
            if ch or al: reps.append((m.start(5), m.end(5), self.newparams(t[m.start(5):m.end(5)], ch or {})))
            if not re.search(r'#include "(?:classes|protos_loose|combat)\.h"', t) and not hdr:
                for y in {self.T.deref(z) for z in list((ch or {}).values()) + ([rv] if rv else [])} - fwd:
                    fwd.add(y); reps.append((m.start(), m.start(), "%s %s;\n" % (self.T.kind.get(y, "struct"), y)))
        q = 0; out = []
        for a, c, s in sorted(reps, key=lambda z: (z[0], z[1])): out.append(t[q:a]); out.append(s); q = c
        return "".join(out) + t[q:]
    def strip_alias(self, t, header=False):
        """Remove the definitions of structs that a shared one replaces, with their comment."""
        for a in self.alias:
            if header and a == self.alias[a]: continue
            b = X.blank(t); m = re.search(r"^(?:typedef\s+)?(?:struct|class)\s+%s\s*\{" % a, b, re.M)
            if m:
                e = X.match(b, m.end() - 1); e = b.index(";", e) + 1
                while t[e:e + 1] in ("\r", "\n", " ") and t[e - 1] != "\n": e += 1
                c = re.search(r"/\*(?:(?!\*/).)*\*/[ \t]*\r?\n$", t[:m.start()], re.S); s = c.start() if c else m.start()
                eol = re.match(r"[ \t]*/\*[^\n]*\*/[ \t]*\r?\n", t[e:])
                if eol: e += eol.end()
                t = t[:s] + t[e:]
            if a != self.alias[a]:
                t = re.sub(r"(?m)^(?:struct|class)\s+%s\s*;[^\n]*\n" % a, "", t)
                t = re.sub(r"\b(?:struct\s+)?%s\b" % a, self.alias[a], t)
        return t
    def write(self):
        from put_funcs import put_bytes
        n = 0; self.rel = None
        for p in SRC:
            t = self.text[p]; out = []; q = 0
            for f in sorted((f for f in self.funcs if f.p == p and f.a), key=lambda f: f.i):
                if f.i < q: continue
                while True:
                    try: s = self.emit_func(f); break
                    except Fail as x:
                        self.lvl[f.key] += 1 if self.lvl[f.key] else 2
                        if self.lvl[f.key] > 4: self.log("  cannot rewrite", f.key, x); s = None; break
                if s is None: continue
                self.emitted[f.key] = s
                out.append(("o", t[q:f.i])); out.append(("f", s)); q = f.e; n += 1
            out.append(("o", t[q:])); mark = {}; u = ""
            for i, (k, s) in enumerate(out):
                if k == "f": mark["@@F%d@@" % i] = s; u += "/*@@F%d@@*/" % i
                else: u += s
            u = self.strip_alias(self.fix_outside(u, p)) if p.name not in self.skip else t
            for a, s in mark.items():
                for x, y in self.alias.items(): s = re.sub(r"\b(?:struct\s+)?%s\b" % x, y, s) if x != y else s
                u = u.replace("/*" + a + "*/", s)
            if u.encode() != p.read_bytes(): put_bytes(p, u.encode())
        for h in HDR:
            if h.parent.name != "include" or "trek" not in h.as_posix() or h.name in self.keep_headers: continue
            t = h.read_bytes().decode() if h not in self.hdr else self.hdr[h]
            u = self.strip_alias(self.fix_outside(t, h, True), True)
            if u.encode() != h.read_bytes(): put_bytes(h, u.encode())
        return n
    post = []; stop = False; kept = {}; emitted = {}; extra_old = ("combat_env.h",); hdr = {}; keep_headers = ("combat.h",); rel = None
    def func_at(self, path, line):
        import sigs
        p = R / path; t = p.read_bytes().decode(); b = X.nopp(X.blank(t)); r = None
        for n, *_, i, j in sigs.defs_in(t):
            if b.count("\n", 0, i) + 1 <= line: r = n
        return (p.name, r)
    def run(self, base, rounds=10):
        """Write, compile, compare; functions that fail or lose their match fall back one level at a time."""
        import engine
        self.hdr = {h: h.read_bytes().decode() for h in HDR}
        for it in range(rounds):
            n = self.write(); E = engine.compile_errors(); bad = {}
            for f, l, m, p in E:
                if f.endswith(".h"): self.log("  header error", f, l, m); continue
                k = self.func_at(f, l); bad.setdefault(k, (l, m))
            if any(f.endswith(".h") for f, *_ in E): return False
            if E:
                self.log("round", it, "rewritten", n, "errors", len(E), "functions", len(bad)); 
                for k, v in list(bad.items())[:14]: self.log("   ", k, self.lvl[k], v)
                up = 0
                for k in bad:
                    if self.lvl[k] < 5 and k[1]: self.lvl[k] += 1 if self.lvl[k] else 2; up += 1
                if not up or it == rounds - 1: return False
                self.infer(); continue
            new, fail = engine.score(); lo = engine.lost(base, new); self.log("round", it, "rewritten", n, "lost", len(lo), fail)
            if not lo: return True
            if self.stop: return False
            for k in lo:
                nm = k.split("@")[0]
                for d in self.byname.get(nm, []): self.lvl[d.key] += 1 if self.lvl[d.key] else 2
            for k in lo:
                f = self.byname.get(k.split("@")[0])
                if f and k not in self.kept: self.kept[k] = (new.get(k), self.emitted.get(f[0].key))
            self.log("   ", [(k.split("@")[0], self.lvl[self.byname[k.split("@")[0]][0].key] if self.byname.get(k.split("@")[0]) else None) for k in lo][:30])
        return False

def L_generic(L, t): return L.norm(t) in GENERIC

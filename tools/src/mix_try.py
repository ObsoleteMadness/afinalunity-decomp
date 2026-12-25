"""mix_try.py FILE FUNC [SECS] [SEED] [WEIGHT] [--from TEXT]: search the original's source form of an optimised function by changing several things at once.

In optimised code the number of values, their order and the variables that share a name decide the registers and stack slots of everything else. One change
alone mostly looks like a loss, so this tool combines them and keeps a population: declarations moved, two variables merged into one or one split into two,
values held in a variable, casts, `x += y` / `x = x + y`, conditional expressions, loops as for / while / do, comparisons and branches turned round, neighbouring
assignments swapped or chained. Every rewrite is meant to keep the meaning, but the checks work on the text: REVIEW the result, then run verify_trek.py, the
tests and emu_compare.py. The score is the similarity plus WEIGHT times the similarity with registers and stack slots masked (default 3).
The best text goes to build/w10/c/mix_FUNC_SEED.txt; nothing is saved into src/."""
import difflib
import os
import pathlib
import random
import re
import sys
import time

os.environ.setdefault('TREK_CC_TIMEOUT', '8')       # some variants make Watcom loop
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from variant_try import Tgt, F, V                   # noqa: E402

SCORES = {}
_similarity = V.similarity


def similarity(a, b):
    """most variants compile to code that was seen before: score each code once"""
    k = (bytes(a), bytes(b))
    if k not in SCORES:
        SCORES[k] = _similarity(a, b)
    return SCORES[k]


V.similarity = similarity

REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|ebp)\b')
SLOT = re.compile(r'\[esp \+ \w+\]|\[esp\]')
JUMP = re.compile(r'^(j\w+|call) .*')
DECL = re.compile(r'^\s+(?:(?:unsigned|signed|struct|const|register) )*[A-Za-z_]\w*(?: \*+| )\w+(?:\[\w+\])*;[^\n]*$')
KEYWORD = re.compile(r'^\s*(return|else|if|for|while|case|do|goto|switch|break|default|continue)\b')
SIMPLE = r'[\w.]+(?:->\w+|\[\w+\])*'
ASSIGN = re.compile(r'^(\s*)(\*?[\w.]+(?:->[\w.]+|\[[^\[\]=]+\])*) = ([^=;{}?][^;{}]*);$')


def masked(insns):
    return [SLOT.sub('[S]', REG.sub('R', JUMP.sub(r'\1', z.mnemonic + ' ' + z.op_str))) for z in insns]


def structure(r):
    """similarity of the instructions with registers, stack slots and jump targets masked"""
    if r[0] == 2:
        return 1.0
    k = bytes(r[2][1])
    if k in SCORES:
        return SCORES[k]
    a, b = masked(F.insns(r[2][0])), masked(F.insns(r[2][1]))
    while len(b) > len(a) and (b[-1].startswith('nop') or 'lea R, [R]' in b[-1] or b[-1] == 'mov R, R'):
        b.pop()
    SCORES[k] = difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()
    return SCORES[k]


class Text:
    """a function as lines, with the declarations at its top"""
    def __init__(self, text):
        lines = text.split('\n')
        self.open = next(i for i, l in enumerate(lines) if l.rstrip().endswith('{'))
        self.head = lines[:self.open + 1]
        i = self.open + 1
        while i < len(lines) and DECL.match(lines[i]) and not KEYWORD.match(lines[i]):
            i += 1
        self.decls, self.body = lines[self.open + 1:i], lines[i:]

    def text(self):
        return '\n'.join(self.head + self.decls + self.body)

    def type_of(self, name):
        for d in self.decls:
            m = re.match(r'^\s+(.*?)(\**)%s((?:\[\w+\])*);' % re.escape(name), d)
            if m and not m[3]:
                return (m[1] + m[2]).strip()
        return None

    def names(self):
        return [m[1] for m in (re.search(r'(\w+);', d) for d in self.decls) if m]

    def fresh(self, stem='t'):
        n = 1
        whole = self.text()
        while re.search(r'\b%s%d\b' % (stem, n), whole):
            n += 1
        return '%s%d' % (stem, n)

    def controlled(self, i):
        """line i is the unbraced statement of an if, else or loop"""
        j = i - 1
        while j >= 0 and not self.body[j].strip():
            j -= 1
        p = self.body[j].strip() if j >= 0 else ''
        return bool(re.match(r'^(\} )?(if|else|for|while)\b', p)) and not p.endswith('{') and not p.endswith(';') or p == 'do' or p.endswith((',', '&&', '||', '('))

    def loops(self):
        """(first, last) lines of each loop"""
        res = []
        for i, l in enumerate(self.body):
            if re.match(r'^\s*(for|while|do)\b', l) and not l.rstrip().endswith(';'):
                ind = len(l) - len(l.lstrip())
                j = i + 1
                if l.rstrip().endswith('{'):
                    while j < len(self.body) and not (self.body[j].strip().startswith('}') and len(self.body[j]) - len(self.body[j].lstrip()) == ind):
                        j += 1
                else:
                    while j < len(self.body) and self.body[j].strip() and len(self.body[j]) - len(self.body[j].lstrip()) > ind:
                        j += 1
                res.append((i, min(j, len(self.body) - 1)))
        return res

    def span(self, name):
        rx = re.compile(r'(?<![.>\w])%s\b' % re.escape(name))
        at = [i for i, l in enumerate(self.body) if rx.search(l)]
        if not at:
            return None
        a, b = at[0], at[-1]
        if 'goto ' in '\n'.join(self.body):
            return 0, len(self.body)
        for x, y in sorted(self.loops(), key=lambda z: z[0] - z[1]):
            if x <= a <= y or x <= b <= y:
                a, b = min(a, x), max(b, y)
        return a, b


def move_decl(t, rnd):
    if len(t.decls) < 2:
        return False
    d = t.decls.pop(rnd.randrange(len(t.decls)))
    t.decls.insert(rnd.randrange(len(t.decls) + 1), d)
    return True


def shuffle_decls(t, rnd):
    rnd.shuffle(t.decls)
    return True


def merge(t, rnd):
    """one variable for two whose uses do not overlap"""
    n = [x for x in t.names() if t.type_of(x) and '&' + x not in t.text()]
    pairs = []
    for a in n:
        for b in n:
            if a != b and t.type_of(a) == t.type_of(b):
                p, q = t.span(a), t.span(b)
                if p and q and p[1] < q[0]:
                    pairs.append((a, b))
    if not pairs:
        return False
    a, b = rnd.choice(pairs)
    t.decls = [d for d in t.decls if not re.search(r'\b%s;' % b, d)]
    t.body = [re.sub(r'(?<![.>\w])%s\b' % b, a, l) for l in t.body]
    return True


def split(t, rnd):
    """a new variable from an assignment of an old one on, when nothing before it is used later"""
    c = []
    for i, l in enumerate(t.body):
        m = ASSIGN.match(l)
        if not m or not t.type_of(m[2]) or '&' + m[2] in t.text() or t.controlled(i):
            continue
        rx = re.compile(r'(?<![.>\w])%s\b' % m[2])
        if len(m[1]) > min(len(x) - len(x.lstrip()) for x in t.body if x.strip() and x.strip() != '}'):
            continue                                # top level of the function only
        if any(rx.search(x) for x in t.body[:i]) and any(rx.search(x) for x in t.body[i + 1:]) and 'goto ' not in t.text():
            c.append((i, m[2]))
    if not c:
        return False
    i, v = rnd.choice(c)
    w = t.fresh('s')
    rx = re.compile(r'(?<![.>\w])%s\b' % v)
    m = ASSIGN.match(t.body[i])
    t.body[i] = '%s%s = %s;' % (m[1], w, m[3])
    t.body[i + 1:] = [rx.sub(w, l) for l in t.body[i + 1:]]
    d = next(d for d in t.decls if re.search(r'\b%s;' % v, d))
    t.decls.insert(rnd.randrange(len(t.decls) + 1), re.sub(r'\b%s;.*' % v, w + ';', d))
    return True


def lines_of(t, rx):
    return [(i, m) for i, m in ((i, rx.match(l)) for i, l in enumerate(t.body)) if m and not KEYWORD.match(t.body[i])]


def hold(t, rnd):
    c = [(i, m) for i, m in lines_of(t, ASSIGN) if not t.controlled(i) and not re.match(r'^-?\w+$', m[3])]
    if not c:
        return False
    i, m = rnd.choice(c)
    ty = t.type_of(m[2]) or rnd.choice(['int', 'int', 'unsigned', 'unsigned char *', 'char *'])
    if re.search(r'\b(char|short)$', ty):
        ty = 'int'
    v = t.fresh('t')
    t.body[i:i + 1] = ['%s%s = %s;' % (m[1], v, m[3]), '%s%s = %s;' % (m[1], m[2], v)]
    t.decls.insert(rnd.randrange(len(t.decls) + 1), '    %s%s;' % (ty + ('' if ty.endswith('*') else ' '), v))
    return True


def unhold(t, rnd):
    """`v = E; X = v;` with no other use of v -> `X = E;`"""
    c = []
    for i, m in lines_of(t, ASSIGN):
        if i + 1 < len(t.body) and t.type_of(m[2]):
            rx = re.compile(r'(?<![.>\w])%s\b' % m[2])
            if len(rx.findall('\n'.join(t.body))) == 2 and len(rx.findall(t.body[i + 1])) == 1 and re.search(r' [-+*|&]?= .*(?<![.>\w])%s\b' % m[2], t.body[i + 1]):
                c.append((i, m, rx))
    if not c:
        return False
    i, m, rx = rnd.choice(c)
    e = m[3] if re.match(r'^%s$' % SIMPLE, m[3]) else '(' + m[3] + ')'
    if re.search(r'= %s;$' % m[2], t.body[i + 1]):
        e = m[3]
    t.body[i:i + 2] = [rx.sub(lambda _: e, t.body[i + 1])]
    t.decls = [d for d in t.decls if not re.search(r'\b%s;' % m[2], d)]
    return True


COMPOUND = re.compile(r'^(\s*)(%s) ([-+*|&^]|<<|>>)= ([^;]+);$' % SIMPLE)
SPREAD = re.compile(r'^(\s*)(%s) = (%s) ([-+*|&^]|<<|>>) (%s);$' % (SIMPLE, SIMPLE, SIMPLE))


def compound(t, rnd):
    c = [('c', i, m) for i, m in lines_of(t, COMPOUND)] + [('s', i, m) for i, m in lines_of(t, SPREAD)]
    if not c:
        return False
    k, i, m = rnd.choice(c)
    if k == 'c':
        e = m[4] if re.match(r'^%s$' % SIMPLE, m[4]) else '(' + m[4] + ')'
        if m[3] in '+*|&^' and rnd.random() < .5:
            t.body[i] = '%s%s = %s %s %s;' % (m[1], m[2], e, m[3], m[2])
        else:
            t.body[i] = '%s%s = %s %s %s;' % (m[1], m[2], m[2], m[3], e)
        return True
    if m[3] == m[2]:
        t.body[i] = '%s%s %s= %s;' % (m[1], m[2], m[4], m[5])
    elif m[5] == m[2] and m[4] in '+*|&^':
        t.body[i] = '%s%s %s= %s;' % (m[1], m[2], m[4], m[3])
    elif m[4] in '+*|&^':
        t.body[i] = '%s%s = %s %s %s;' % (m[1], m[2], m[5], m[4], m[3])
    elif m[2] not in m[5]:
        t.body[i:i + 1] = ['%s%s = %s;' % (m[1], m[2], m[3]), '%s%s %s= %s;' % (m[1], m[2], m[4], m[5])]
        return not t.controlled(i)
    return True


TURN = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
INVERT = {'<': '>=', '>': '<=', '<=': '>', '>=': '<', '==': '!=', '!=': '=='}
IF = re.compile(r'^(\s*)((?:\} else )?if) \(([^()<>=!&|]+) (<|>|<=|>=|==|!=) ([^()<>=!&|]+)\)( \{)?$')


def turn_compare(t, rnd):
    c = [(i, m) for i, m in ((i, IF.match(l)) for i, l in enumerate(t.body)) if m]
    if not c:
        return False
    i, m = rnd.choice(c)
    t.body[i] = '%s%s (%s %s %s)%s' % (m[1], m[2], m[5], TURN[m[4]], m[3], m[6] or '')
    return True


def ternary(t, rnd):
    """if / else that set one variable <-> a conditional expression"""
    c = []
    for i, l in enumerate(t.body):
        m = IF.match(l)
        if m and not m[6] and m[2] == 'if' and i + 1 < len(t.body):
            a = ASSIGN.match(t.body[i + 1])
            if not a:
                continue
            cond = '%s %s %s' % (m[3], m[4], m[5])
            if i + 3 < len(t.body) and t.body[i + 2].strip() == 'else':
                b = ASSIGN.match(t.body[i + 3])
                if b and b[2] == a[2]:
                    c.append((i, 4, '%s%s = %s ? %s : %s;' % (m[1], a[2], cond, a[3], b[3])))
                    continue
            nxt = t.body[i + 2].strip() if i + 2 < len(t.body) else ''
            if nxt.startswith('else'):
                continue
            if t.type_of(a[2]):
                c.append((i, 2, '%s%s = %s ? %s : %s;' % (m[1], a[2], cond, a[3], a[2])))
                c.append((i, 2, '%s%s = %s %s %s ? %s : %s;' % (m[1], a[2], m[3], INVERT[m[4]], m[5], a[2], a[3])))
        m = re.match(r'^(\s*)(%s) = ([^?;()]+) \? ([^?:;]+) : ([^?:;]+);$' % SIMPLE, l)
        if m and not t.controlled(i):
            p = m[1]
            c.append((i, 1, '%sif (%s)\n%s    %s = %s;\n%selse\n%s    %s = %s;' % (p, m[3], p, m[2], m[4], p, p, m[2], m[5])))
    if not c:
        return False
    i, n, s = rnd.choice(c)
    t.body[i:i + n] = s.split('\n')
    return True


def loop_form(t, rnd):
    """for (a; b; c) { } -> a; while (b) { c; }, and a do loop when it starts at 0 below a constant"""
    c = []
    for a, b in t.loops():
        m = re.match(r'^(\s*)for \((\w+) = ([^;]+); ([^;]+); ([^;]+)\) \{$', t.body[a])
        if m and not t.controlled(a) and not any(re.search(r'\bcontinue\b', l) for l in t.body[a:b]):
            c.append((a, b, m))
    if not c:
        return False
    a, b, m = rnd.choice(c)
    p = m[1]
    const = re.match(r'^0$', m[3]) and re.match(r'^%s < \d+$' % m[2], m[4])
    if const and rnd.random() < .5:
        t.body[b] = p + '} while (%s);' % m[4]
        first = p + 'do {'
    else:
        first = p + 'while (%s) {' % m[4]
    t.body.insert(b, '%s    %s;' % (p, m[5]))
    t.body[a:a + 1] = ['%s%s = %s;' % (p, m[2], m[3]), first]
    return True


def words(s):
    return set(re.findall(r'[A-Za-z_]\w*', s))


def swap_lines(t, rnd):
    c = []
    anyassign = re.compile(r'^(\s*)([^=]+?) ([-+*|&^]|<<|>>)?= ([^=][^;{}]*);$')
    for i in range(len(t.body) - 1):
        x, y = anyassign.match(t.body[i]), anyassign.match(t.body[i + 1])
        if not x or not y or x[1] != y[1] or KEYWORD.match(t.body[i]) or KEYWORD.match(t.body[i + 1]) or t.controlled(i) or re.search(r'\w\(', t.body[i] + t.body[i + 1]):
            continue
        lx, ly = t.type_of(x[2]) is not None, t.type_of(y[2]) is not None
        if not lx and not ly:
            if words(x[2]) & words(y[2]) and x[2] != y[2] and not re.search(r'[*\[]', x[2] + y[2]) or re.search(r'[*\[>]|g_', x[4] + y[4]):
                continue
            if x[2] == y[2] or re.search(r'^\*', x[2] + y[2]):
                continue
        if lx and x[2] in words(t.body[i + 1]) or ly and y[2] in words(t.body[i]):
            continue
        if (not lx and re.search(r'[*\[>]|g_', y[4])) or (not ly and re.search(r'[*\[>]|g_', x[4])):
            continue                                # one writes memory that the other may read
        c.append(i)
    if not c:
        return False
    i = rnd.choice(c)
    t.body[i], t.body[i + 1] = t.body[i + 1], t.body[i]
    return True


def chain(t, rnd):
    """a = 0; b = 0; <-> b = a = 0;"""
    c = []
    for i in range(len(t.body)):
        m = re.match(r'^(\s*)(%s) = (%s) = (-?[\w.]+);$' % (SIMPLE, SIMPLE), t.body[i])
        if m and not t.controlled(i):
            c.append((i, 1, ['%s%s = %s;' % (m[1], m[3], m[4]), '%s%s = %s;' % (m[1], m[2], m[4])]))
            c.append((i, 1, ['%s%s = %s = %s;' % (m[1], m[3], m[2], m[4])]))
        if i + 1 < len(t.body):
            x, y = (re.match(r'^(\s*)(%s) = (-?[\d.]+f?);$' % SIMPLE, t.body[j]) for j in (i, i + 1))
            if x and y and x[3] == y[3] and x[1] == y[1] and not t.controlled(i):
                c.append((i, 2, ['%s%s = %s = %s;' % (x[1], y[2], x[2], x[3])]))
                c.append((i, 2, ['%s%s = %s = %s;' % (x[1], x[2], y[2], x[3])]))
                c.append((i, 2, [t.body[i], '%s%s = %s;' % (x[1], y[2], x[2])]))
    if not c:
        return False
    i, n, s = rnd.choice(c)
    t.body[i:i + n] = s
    return True


def swap_operands(t, rnd):
    c = []
    for i, l in enumerate(t.body):
        if KEYWORD.match(l) and not re.match(r'^\s*if\b', l):
            continue
        for m in re.finditer(r'(?<=[(=\[] )?(?<![\w.\])*/%%-] )(?<![\w.\])>*&-])(%s) ([+*]) (%s)(?![\w.\[(]|->| [*/%%])' % (SIMPLE, SIMPLE), l):
            before = l[:m.start()].rstrip()
            if before.endswith(('=', '(', '[', ',')):
                c.append((i, m))
    if not c:
        return False
    i, m = rnd.choice(c)
    l = t.body[i]
    t.body[i] = l[:m.start()] + '%s %s %s' % (m[3], m[2], m[1]) + l[m.end():]
    return True


def empty_block(t, rnd):
    """an empty debug macro: no code, but the end of a block for the register allocator (mono_debug_init); a second call takes one out"""
    at = [i for i, l in enumerate(t.body) if l.strip() == 'do { } while (0);']
    if at and rnd.random() < .5:
        t.body.pop(rnd.choice(at))
        return True
    c = [i for i in range(1, len(t.body)) if t.body[i - 1].rstrip().endswith((';', '{')) and not re.match(r'^\s*(\} )?(else|case|default)\b', t.body[i])
         and not t.controlled(i)]
    if not c or len(at) > 3:
        return False
    t.body.insert(rnd.choice(c), '    do { } while (0);')
    return True


CAST = r'\((?:int|long|unsigned|float|double|short)\)'


def cast(t, rnd):
    """a cast of a number to its own kind, put in or taken out: often a temporary without an instruction, which moves registers elsewhere (astro_engage)"""
    if rnd.random() < .3:
        c = [(i, m) for i, l in enumerate(t.body) for m in re.finditer(CAST + r'(?=[\w(])', l)]
        if c:
            i, m = rnd.choice(c)
            t.body[i] = t.body[i][:m.start()] + t.body[i][m.end():]
            return True
    c = []
    for i, l in enumerate(t.body):
        if '"' in l or re.match(r'^\s*(case|goto|return;|//|/?\*)', l):
            continue
        for m in re.finditer(r'(?<![\w.>)&*])(?<!\) )[A-Za-z_][\w.]*(?:->\w+|\[[^\[\]]+\])*(?![\w(\[.]|->| *(?:[-+*/|&^]|<<|>>)?= |\+\+|--|:)', l):
            if m.start() and re.match(r'^\s*(for|while|if)?$', l[:m.start()].rstrip(' (')) and m[0] in ('if', 'for', 'while', 'return', 'else', 'do', 'switch'):
                continue
            ty = t.type_of(m[0])
            if ty is None:                      # its type is unknown: only a factor is surely a number
                if not re.match(r' [*/] ', l[m.end():]) and not re.search(r'[\w)] [*/] $', l[:m.start()]):
                    continue
                ty = 'float' if re.search(r'\d\.\d|float|double', l) else 'int'
            if '*' in ty or not re.search(r'\b(int|long|unsigned|float|double)$', ty):
                continue
            c.append((i, m, ('(float)', '(double)') if re.search('float|double', ty) else ('(unsigned)', '(int)') if 'unsigned' in ty else ('(int)', '(long)')))
    if not c:
        return False
    i, m, kinds = rnd.choice(c)
    t.body[i] = t.body[i][:m.start()] + rnd.choice(kinds) + t.body[i][m.start():]
    return True


def slim(T):
    """leave the bodies of the file's other functions out of the trial text (about five times as fast), if the code stays the same"""
    want, old = T.one(T.src), (T.t, T.a, T.b)
    out, i = [], 0
    pre = T.t[:T.a]
    for m in re.finditer(r'(?m)^(?!inline|static inline|#|typedef|struct|class|enum|union|extern|/|\s)([A-Za-z_][^\n;={}]*\([^;{}=]*?\))\s*\n?\{\n(.*?)^\}\n', pre, re.S):
        if 'inline' not in m[1]:
            out.append(pre[i:m.start()] + ('' if '::' in m[1] else m[1] + ';\n'))
            i = m.end()
    p = ''.join(out) + pre[i:]
    T.t, T.a, T.b = p + T.src, len(p), len(p) + len(T.src)
    got = T.safe(T.src)
    if got[0] < 0 or got[2][1] != want[2][1]:
        T.t, T.a, T.b = old
        return False
    return True


RULES = [(cast, 3), (move_decl, 6), (shuffle_decls, .4), (merge, 2), (split, 1), (hold, 3), (unhold, 1.5), (compound, 2), (turn_compare, 1), (ternary, 2.5), (loop_form, .7),
         (swap_lines, 2.5), (chain, 1.5), (swap_operands, 1.5), (empty_block, .8)]


def mutate(text, rnd):
    t = Text(text)
    names = []
    for _ in range(rnd.choice((1, 1, 2, 3, 4))):
        rule = rnd.choices([r for r, _ in RULES], [w for _, w in RULES])[0]
        if rule(t, rnd):
            names.append(rule.__name__)
    return t.text(), names


def search(file, func, secs, seed=1, weight=3.0, start=None, log=print):
    rnd = random.Random(seed)
    tgt = Tgt(file, func)
    slim(tgt)
    start = start or tgt.src
    r = tgt.one(start)
    key = lambda r: 0 if r[0] <= 0 else 99 if r[0] == 2 else r[0] + weight * structure(r)       # noqa: E731
    best = key(r)
    log('%s start %.4f structure %.4f' % (func, r[0], structure(r)), flush=True)
    out = pathlib.Path(__file__).resolve().parents[2] / 'build/w10/c'
    pop, seen, done, end, n = [(best, start, ())], {start}, {}, time.time() + secs, 0
    while time.time() < end and best < 99:
        batch, tries = {}, 0
        while len(batch) < 240 and tries < 5000:
            tries += 1
            _, text, path = pop[min(int(rnd.expovariate(1 / 25.0)), len(pop) - 1)]
            if len(path) > 40:
                text, path = start, ()
            new, names = mutate(text, rnd)
            if new not in seen:
                seen.add(new)
                batch[new] = path + tuple(names)
        if not batch:
            break
        n += len(batch)
        for text, r in tgt.many({x: x for x in batch}).items():
            k = key(r)
            if not k:
                continue
            code = bytes(r[2][1]) if r[0] < 2 else b''
            done[code] = done.get(code, 0) + 1
            if done[code] <= 4:                     # few copies of one result, so that the population stays mixed
                pop.append((k, text, batch[text]))
            if k > best + 1e-9:
                best = k
                log('%.4f structure %.4f after %d: %s' % (r[0], structure(r), n, ' '.join(batch[text][-8:])), flush=True)
                (out / ('mix_%s_%d.txt' % (func, seed))).write_text(text, encoding='latin1')
        rnd.shuffle(pop)
        pop.sort(key=lambda z: -z[0])
        del pop[250:]
    log('tried %d' % n, flush=True)
    return best


if __name__ == '__main__':
    a = sys.argv[1:]
    first = pathlib.Path(a.pop(a.index('--from') + 1)).read_text(encoding='latin1') if '--from' in a else None
    a = [x for x in a if x != '--from']
    search(a[0], a[1], float(a[2]) if len(a) > 2 else 300, int(a[3]) if len(a) > 3 else 1, float(a[4]) if len(a) > 4 else 3.0, first)

"""Two source patterns that the optimiser hides, tried on one function until the original's bytes come out.

  python tools/src/forms_try.py FILE FUNC --branches          the statements after an `if` copied into both of its branches (the optimiser
                                                              merges them again, but the block they are in moves an instruction)
  python tools/src/forms_try.py FILE FUNC --hold SECS [SEED]  values held in a variable before they are stored or used as an index: the
                                                              number of values decides which register or stack slot each one gets

The best text goes to build/w10/c/forms_FUNC.txt; nothing is written into src/. Read it before you use it: give a held value (`h_0`) its
real type and a name, and compile again. Several holds can mean the same: the number counts, not the place."""
import argparse, difflib, pathlib, random, re, sys, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from variant_try import *
import fdiff as F

def keep(fn, text):
    p = pathlib.Path(__file__).resolve().parents[2] / "build/w10/c"; p.mkdir(parents=True, exist_ok=True)
    (p / f"forms_{fn}.txt").write_text(text); print("   written to", (p / f"forms_{fn}.txt").relative_to(p.parents[2]))

RG=re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|ebp)\b'); SL=re.compile(r'\[esp \+ \w+\]|\[esp\]'); J=re.compile(r'^(j\w+|call) .*')
def mk1(r,w,base=0): return [SL.sub('[S]',RG.sub('R',J.sub(r'\1',z.mnemonic+' '+z.op_str))) for z in F.insns(r[2][w],base)]
def full(r):
    if r[0]==2: return 1.0
    A,B=mk1(r,0),mk1(r,1)
    while len(B)>len(A) and (B[-1].startswith('nop') or 'lea R, [R]' in B[-1] or B[-1]=='mov R, R'): B.pop()
    return difflib.SequenceMatcher(None,A,B,autojunk=False).ratio()
TY=['int','unsigned','char *','unsigned char *','long']
def sites(x):
    b=x.index('{',x.index(')')); S=[]
    for m in re.finditer(r'(?m)^( *)((?:\*?[\w\->\.\[\]\(\)\* +]+?)) = ([^=;{}][^;{}]*);',x):
        if m.start()<b: continue
        if re.match(r'(return|else|if|for|while|case|do)\b',m[2].strip()): continue
        if re.match(r'^(?:unsigned |signed |struct |const |static )*\w+ \**\w+$',m[2].strip()): continue
        if re.match(r'^-?\w+$',m[3].strip()) and re.match(r'^-?\d|^0x',m[3].strip()): continue
        S.append((m.start(3),m.end(3),m.start(1),m[3]))
        for a in re.finditer(r'\[([^\[\]]*[^\w\[\]][^\[\]]*)\]',m[3]): S.append((m.start(3)+a.start(1),m.start(3)+a.end(1),m.start(1),a[1]))
        for a in re.finditer(r'\[([^\[\]]*[^\w\[\]][^\[\]]*)\]',m[2]): S.append((m.start(2)+a.start(1),m.start(2)+a.end(1),m.start(1),a[1]))
    for m in re.finditer(r'(?m)^( *)if \(([^&|;{}()]+?) (<|>|<=|>=|==|!=) ',x):
        if m.start()>b and not re.search(r'else\s*$',x[:m.start()]): S.append((m.start(2),m.end(2),m.start(1),m[2]))
    return S
def build(x,ch):
    """ch: list of (site, type, n)"""
    b=x.index('{',x.index(')')); ed=[]; decl=''
    for (a,e,ln,t),ty,n in ch:
        ed.append((a,e,'h_%d'%n)); ed.append((ln,ln,'    h_%d = %s;\n'%(n,t)));  decl+='    %s%sh_%d;\n'%(ty,'' if ty.endswith('*') else ' ',n)
    # overlapping replacements are refused
    R_=sorted((z for z in ed if z[0]!=z[1]))
    for p,q in zip(R_,R_[1:]):
        if q[0]<p[1]: return None
    for a,e,t in sorted(ed,key=lambda z:(z[0],z[1]),reverse=True): x=x[:a]+t+x[e:]
    b=x.index('{\n',x.index(')'))+2
    return x[:b]+decl+x[b:]
# a hold before an unbraced controlled statement would change the meaning: leave those out
def braced(x,ln):
    p=x[:ln].rstrip(); return p.endswith(('{',';','}','*/')) and not re.search(r'(?:\belse|\))\s*$',p) and not re.search(r'case [^:]*:\s*$',p)

def match(s,i,o='{',c='}'):
    d=0
    while i<len(s):
        if s[i]==o: d+=1
        elif s[i]==c:
            d-=1
            if d==0: return i
        i+=1
    raise ValueError
def ws(s,i):
    while i<len(s):
        if s[i].isspace(): i+=1
        elif s.startswith('/*',i): i=s.index('*/',i)+2
        elif s.startswith('//',i): i=s.index('\n',i)
        elif s[i]=='#': i=s.index('\n',i)
        else: break
    return i
def stmt(s,i):
    """end of the statement that starts at i (i at its first character)"""
    if s[i]=='{': return match(s,i)+1
    m=re.match(r'(if|while|for|switch)\b\s*',s[i:])
    if m:
        j=match(s,i+m.end(),'(',')')+1; j=stmt(s,ws(s,j))
        if m[1]=='if':
            k=ws(s,j)
            if re.match(r'else\b',s[k:]): return stmt(s,ws(s,k+4))
        return j
    if re.match(r'do\b',s[i:]):
        j=stmt(s,ws(s,i+2)); return s.index(';',j)+1
    d=0
    while True:
        if s[i] in '({': d+=1
        elif s[i] in ')}': d-=1
        elif s[i]==';' and d==0: return i+1
        i+=1
def variants(x):
    b=x.index('{',x.index(')'))
    for m in re.finditer(r'\bif\b\s*\(',x):
        i=m.start()
        if i<b: continue
        pre=x[:i].rstrip()
        c=match(x,x.index('(',i),'(',')')+1; a=ws(x,c); ae=stmt(x,a); A=x[a:ae]; k=ws(x,ae); B=None; e=ae
        if re.match(r'else\b',x[k:]): q=ws(x,k+4); e=stmt(x,q); B=x[q:e]
        if pre.endswith('else'): pass
        # following statements in the same block
        j=e; F_=[]
        for n in range(6):
            q=ws(x,j)
            if q>=len(x) or x[q]=='}' or re.match(r'(case|default)\b|\w+:',x[q:]): break
            f=stmt(x,q); F_.append(x[q:f]); j=f
            t='\n'.join(F_)
            yield ('push',x[i:c][:40],n+1),x[:i]+x[i:c]+' {\n'+A+'\n'+t+'\n} else {\n'+(B or '')+'\n'+t+'\n}'+x[f:]
            if re.match(r'return\b',x[q:]): break
        # the statement before, into both branches
        if B is not None and A.startswith('{') and B.startswith('{'):
            la=A[1:-1].strip(); lb=B[1:-1].strip()
            sa=[]; 
            def split(z):
                o=[]; p=ws(z,0)
                while p<len(z): f=stmt(z,p); o.append(z[p:f]); p=ws(z,f) if f<len(z) else f
                return o
            try: sa,sb=split(la),split(lb)
            except Exception: continue
            n=0
            while n<min(len(sa),len(sb)) and sa[-1-n]==sb[-1-n]: n+=1; yield ('pull',x[i:c][:40],n),x[:i]+x[i:c]+' {\n'+'\n'.join(sa[:len(sa)-n])+'\n} else {\n'+'\n'.join(sb[:len(sb)-n])+'\n}\n'+'\n'.join(sa[len(sa)-n:])+x[e:]

def branches(f, fn):
    T = Tgt(f, fn); x = T.src; r0 = T.one(x); D = {k + (n,): t for n, (k, t) in enumerate(variants(x))}
    R = T.many(D) if D else {}; q = sorted(((r[0], str(k), k) for k, r in R.items() if r[0] > 0), reverse=True)
    print('##', fn, '%.4f' % r0[0], len(D), 'forms')
    for z in q[:3]:
        if z[0] > r0[0] + 1e-6: print('   %.4f' % z[0], z[1])
    if q and q[0][0] > r0[0] + 1e-6: keep(fn, D[q[0][2]])

def hold(f,fn,secs,seed=1):
    rnd=random.Random(seed); T=Tgt(f,fn); x=T.src; r0=T.one(x); f0=full(r0); S=[s for s in sites(x) if braced(x,s[2])]
    D={(i,t):build(x,[(s,t,0)]) for i,s in enumerate(S) for t in TY}; D={k:v for k,v in D.items() if v}
    R=T.many(D); ok={}; best=r0[0]; bt=x; seen_code={}
    for k,r in R.items():
        if r[0]<=0: continue
        if full(r)>=f0-.05: 
            c=(k[0],bytes(r[2][1])); 
            if c not in seen_code: seen_code[c]=k; ok[k]=r
        if r[0]>best+1e-6: best=r[0]; bt=D[k]
    print('##',fn,'%.4f full %.4f'%(r0[0],f0),'sites',len(S),'usable',len(ok),'best single %.4f'%best,flush=True)
    K=list(ok); t0=time.time(); pop=[(ok[k][0],(k,)) for k in K]+[(r0[0],())]; seen=set(); n=0
    if not K: return
    while time.time()-t0<secs and best<2:
        C={}
        tr=0
        while len(C)<320 and tr<4000:
            tr+=1; g=list(rnd.choice(pop)[1]) if rnd.random()<.6 else []
            for _ in range(rnd.choice((1,1,2,3))):
                if g and rnd.random()<.3: g.pop(rnd.randrange(len(g)))
                else: g.append(rnd.choice(K))
            d={k[0]:k for k in g}; g=tuple(sorted(d.values()))
            if g in seen: continue
            seen.add(g); t=build(x,[(S[i],ty,j) for j,(i,ty) in enumerate(g)])
            if t: C[g]=t
        if not C: break
        R=T.many(C); n+=len(C)
        for g,r in R.items():
            if r[0]<=0: continue
            pop.append((r[0]+full(r)-f0,g))
            if r[0]>best+1e-6: best=r[0]; bt=C[g]; print('   %.4f full %.4f %d holds, %d tried'%(best,full(r),len(g),n),flush=True)
        rnd.shuffle(pop); pop.sort(key=lambda z:-z[0]); del pop[150:]
    print('   end',n,'%.4f'%best,flush=True)
    if best>r0[0]: keep(fn,bt)

if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("file"); a.add_argument("func"); a.add_argument("--branches", action="store_true"); a.add_argument("--hold", type=float, nargs="+", metavar="N")
    a = a.parse_args()
    if a.branches: branches(a.file, a.func)
    if a.hold: hold(a.file, a.func, a.hold[0], int(a.hold[1]) if len(a.hold) > 1 else 1)

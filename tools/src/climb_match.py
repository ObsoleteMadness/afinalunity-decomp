"""climb_match.py FILE FUNC [secs] [seed] [--save] [--diff]: climb over declaration order, order of independent statements and operands of + * | & (meaning kept)"""
from variant_try import *
import time
ID=re.compile(r'[A-Za-z_]\w*')
ST=re.compile(r'^(\s+)((?:\*?[A-Za-z_][\w.]*(?:->\w+|\.\w+|\[[^\]=]*\])*)\s*(?:[-+*|&^/]|<<|>>)?=(?!=)[^;{}]*;|\*?[A-Za-z_]\w*(?:\+\+|--);)\s*$')
CALL=re.compile(r'\b(?!sizeof|int|char|short|long|unsigned)[A-Za-z_]\w*\(')
def rw(l):
    """(reads, writes, mem_store, mem_load, call)"""
    l=re.sub(r'/\*.*?\*/','',l).strip(); m=re.match(r'(\*?)([A-Za-z_]\w*)((?:->\w+|\.\w+|\[[^\]=]*\])*)\s*(\S+)',l)
    ids=set(ID.findall(l)); call=bool(CALL.search(l)) or l.count('=')-l.count('==')*2-l.count('<=')-l.count('>=')-l.count('!=')>1 or '++ ' in l or '--' in l[3:-3] or '++' in l[3:-3]
    if '=' in l and re.search(r'\+\+|--',l.split('=',1)[1]): call=True   # x = *p++; also moves p
    deref=m[1] or '->' in m[3]
    w={m[2]}; ptr=bool(deref); 
    rest=l[m.end(2):]; load=bool(re.search(r'(^|[^\w\s)\]]\s*)\*\s*[A-Za-z(]|->',rest)) or '[' in rest
    return ids,w,ptr or '[' in m[3],load,call,ptr
def indep(a,b):
    A,B=rw(a),rw(b)
    if A[4] or B[4]: return False
    if A[1]&B[0] or B[1]&A[0]: return False
    if (A[5] and (B[3] or B[2])) or (B[5] and (A[3] or A[2])): return False
    return True
SW=re.compile(r'(?<=[(=] )?(?<=[(])((?:[A-Za-z_][\w.\[\]>-]*)(?: \* [\w.\[\]>-]+)?) ([+|&]) ((?:[A-Za-z_][\w.\[\]>-]*)(?: \* [\w.\[\]>-]+)?)(?=\))')
SW2=re.compile(r'(?<== )([A-Za-z_][\w.\[\]>-]*) ([+|&*]) ([A-Za-z_][\w.\[\]>-]*)(?=;)')
SW3=re.compile(r'(?<=[(])([A-Za-z_][\w.\[\]>-]*) (\*) ([A-Za-z_][\w.\[\]>-]*)(?=\))')
OPD=r'(?:[A-Za-z_][\w]*(?:->\w+|\.\w+|\[[^\]=]*\])*|0x[0-9a-f]+|\d+(?:\.\d+f?)?)'
CMP=re.compile(r'(?<=[( ])(?<!; )('+OPD+r') (<|>|<=|>=|==|!=) ('+OPD+r')(?=[) ;])(?! [-+*/])')
isnum=re.compile(r'\d')
FL={'<':'>','>':'<','<=':'>=','>=':'<=','==':'==','!=':'!='}
def flip(x,rnd):
    M=[m for m in CMP.finditer(x) if x[max(0,m.start()-1)]=='(' or x[m.start()-3:m.start()] in('&& ','|| ')]; M=[m for m in M if not m[3][0].isdigit()]
    if not M: return x
    m=rnd.choice(M); return x[:m.start()]+f'{m[3]} {FL[m[2]]} {m[1]}'+x[m.end():]
CONST=re.compile(r'^\d')
def mutate(T,x,rnd):
    k=rnd.random()
    if k<.12: return flip(x,rnd)
    k=(k-.12)/.88
    if k<.4:
        try: i,j,L=T.decls(x)
        except Exception: k=.5
        else:
            a=rnd.randrange(len(L)); q=L.pop(a); L.insert(rnd.randrange(len(L)+1),q); return x[:i]+''.join(L)+x[j:]
    if k<.85:
        L=x.splitlines(True); c=[i for i in range(len(L)-1) if ST.match(L[i]) and ST.match(L[i+1])]
        if not c: return x
        i=rnd.choice(c); d=rnd.choice((1,1,1,2,3,5)); 
        if rnd.random()<.5:
            while d and i+1<len(L) and ST.match(L[i+1]) and indep(L[i],L[i+1]): L[i],L[i+1]=L[i+1],L[i]; i+=1; d-=1
        else:
            i+=1
            while d and i>0 and ST.match(L[i-1]) and indep(L[i-1],L[i]): L[i],L[i-1]=L[i-1],L[i]; i-=1; d-=1
        return ''.join(L)
    r=rnd.choice((SW,SW2,SW3)); M=list(r.finditer(x))
    if not M: return x
    m=rnd.choice(M); return x[:m.start()]+f'{m[3]} {m[2]} {m[1]}'+x[m.end():]
def climb(T,x=None,secs=40,seed=1,width=24,loud=True):
    sc=lambda r:2 if r[0]==2 else -1 if r[0]<0 else .5*r[0]+.5*struct(T,r)
    rnd=random.Random(seed); t0=time.time(); x=x or T.src; r0=T.one(x); s=sc(r0); s0=s; seen={x}
    if s<0: print('does not compile',T.one(x)[1]); return x
    while time.time()-t0<secs and s<2:
        C=[]; g=0
        while len(C)<width and g<2000:
            g+=1; y=x
            for _ in range(rnd.choice((1,1,2,3,4))): y=mutate(T,y,rnd)
            if y not in seen: seen.add(y); C.append(y)
        if not C: break
        r=T.many(dict(enumerate(C))); q={k:sc(z) for k,z in r.items()}; k=max(q,key=q.get)
        if q[k]>=s:
            s,x=q[k],C[k]
    print(f'{T.fn}: {s0:.4f} -> {s:.4f} ({len(seen)} tried)',flush=True); T.last=x; T.lasts=T.one(x)[0]; return x
if __name__=='__main__':
    a=[z for z in sys.argv[1:] if not z.startswith('--')]; T=Tgt(a[0],a[1]); s0=T.one(T.src)[0]; climb(T,secs=float(a[2]) if len(a)>2 else 40,seed=int(a[3]) if len(a)>3 else 1)
    if '--save' in sys.argv and T.last!=T.src and T.lasts>=s0: T.save()
    if '--diff' in sys.argv: sdiff(T)

"""slotplace.py FILE FUNC [SECONDS] [WORKERS] [SEED] [--late|--mid] [--keep=a,b]: place a function's locals in the original's stack slots.
The slot of a local depends only on its place in the declaration list and on the sizes of the others, so equally sized locals can be swapped into
their slots exactly.  What has to be searched is the rest: the places of odd-sized locals, unused locals and an early return (they change the length
of the list), and which locals are declared in inner scopes.  The cost is the number of hidden temporaries and odd-sized names in a wrong slot.
--late also moves declarations behind function-scope statements, in front of their first use, as C++ allows (--mid starts with all of them at the top).
--continue starts from the best arrangement of the earlier runs (build/w10/c/place_FUNC.json; delete it after an edit of the function).
--no-return never adds the early return.
--keep gives the names whose constructors run in that order."""
import json,sys,re,random,time,pathlib,tempfile,os
sys.path[:0]=[str(pathlib.Path(__file__).resolve().parent)]
import slots,scopes
from concurrent.futures import ThreadPoolExecutor
from put_funcs import span
DR=re.compile(r"^  (?!return\b|delete\b|goto\b|case\b|else\b)((?:const |unsigned |signed |struct )*[A-Za-z_]\w*)(\s*[*&]+\s*|\s+)(\w+)((?:\[[^\]]*\])*|\([\w, ]*\));\s*$")
DI=re.compile(r'^(\s+)((?:const |unsigned |signed |struct )*[A-Za-z_]\w*(?:\s*\*+\s*|\s+))(\w+)( = .*)$')
def main():
    MID='--mid' in sys.argv; LATE=MID or '--late' in sys.argv; KEEP=[x[7:].split(',') for x in sys.argv if x.startswith('--keep=')]; KEEP=KEEP[0] if KEEP else []; GO='--continue' in sys.argv; PLAIN='--no-return' in sys.argv; sys.argv=[x for x in sys.argv if not x.startswith('--')]; f,fn=sys.argv[1:3]; T=float(sys.argv[3]) if len(sys.argv)>3 else 60; W=int(sys.argv[4]) if len(sys.argv)>4 else 8
    t=slots.Target(f,fn); s=t.p.read_bytes().decode('utf-8'); crlf='\r\n' in s; s=s.replace('\r\n','\n'); a,b=span(s,fn); L=s[a:b].split('\n')
    st=next(k for k,l in enumerate(L) if l.startswith('{'))+1; idx=[k for k in range(st,len(L)) if DR.match(L[k])]
    decl={}; size={}; top0=[]
    for k in idx:
        m=DR.match(L[k]); decl[m[3]]=L[k].strip(); size[m[3]]=scopes.size((m[1],m[2],m[3],m[4],None)); top0.append(m[3])
    for v,d in decl.items():
        if re.match(r'ScreenPoint \w+(\(|;)',d): size[v]=4      # an object of 4 bytes takes a slot like any other
    rest=[l for k,l in enumerate(L) if k not in idx]; at={}; inn0=[]
    for k,l in enumerate(rest):
        m=DI.match(l)
        if m and m[2].split()[0] not in('return','delete','goto','else','case') and m[3] not in decl and '*/' not in l:
            decl[m[3]]=(m[2]+m[3]+';').strip(); size[m[3]]=4 if '*' in m[2] else scopes.size((m[2].strip(),' ',m[3],'',None)); rest[k]=m[1]+m[3]+m[4]; inn0.append(m[3])
    for v in decl:
        k=next((k for k in range(st,len(rest)) if re.search(r'\b%s\b'%v,rest[k])),None)
        if k is not None and '[' not in decl[v] and re.match(r'\s+(for \()?%s = '%v,rest[k]): at[v]=k
    void='::' in fn and fn.split('::')[0]==fn.split('::')[1].lstrip('~') or re.search(r'\bvoid \*?%s'%re.escape(fn),s[a:b]) and 1
    X={'if (0) return%s;'%('' if void else ' 0'):'ret','int unused1;':4,'int unused2;':4,'char unused3;':1,'short unused4;':2}
    if PLAIN: X={k:v for k,v in X.items() if v!='ret'}
    # places for a declaration: in front of any function-scope statement up to its first use ('#k' marks line k in the list)
    marks=[k for k in range(st,len(rest)) if re.match(r'  [\w*(+-]',rest[k]) and not re.match(r'  (else|case|default|\w+:)',rest[k]) and re.search(r'([;{}]|\*/|^\s*)$',rest[k-1].rstrip())]
    first={v:next((k for k in range(st,len(rest)) if re.search(r'\b%s\b'%v,rest[k])),st) for v in decl}
    def violations(top):
        pos=st; k=0
        for v in top:
            if v[0]=='#': pos=int(v[1:])+1
            elif v in first and pos>first[v]: k+=1
        return k
    def legal(top):
        pos=st
        for v in top:
            if v[0]=='#': pos=int(v[1:])+1                # declarations after the mark come behind that statement's line
            elif v in first and pos>first[v]+0: return False
        return True
    def make(c):
        top,inn=c; r=rest[:]
        if any(v[0]=='#' for v in top):
            r2=r[:]; 
            for v in inn: r2[at[v]]=re.sub(r'\b%s = '%v,lambda m:decl[v][:-1]+' = ',r2[at[v]],count=1)
            out=[]; q=st
            for v in top:
                if v[0]=='#':
                    nx=next((k for k in marks if k>int(v[1:])),None)
                    e=nx if nx is not None else int(v[1:])+1
                    out+=r2[q:e]; q=e
                else: out.append('  '+decl.get(v,v))
            return '\n'.join(r2[:st]+out+r2[q:])
        for v in inn: r[at[v]]=re.sub(r'\b%s = '%v,lambda m:decl[v][:-1]+' = ',r[at[v]],count=1)
        return '\n'.join(r[:st]+['  '+decl.get(v,v) for v in top]+r[st:])
    in_order=lambda top:[v for v in top if v in KEEP]==[v for v in KEEP if v in top]
    def evaluate(c,g):                                  # -> (cost, better arrangement)
        sc,ex,loc,m=g
        if ex: return -1,c
        if not loc: return 1e6,c
        name={o:v for v,o in loc.items()}; bad=0; want={}
        for mine,orig in m.items():
            v=name.get(mine)
            if v in c[0] and size.get(v) in (4,2,1): want[size[v],orig]=v
            elif mine!=orig: bad+=1
        new=dict(); miss=0
        for z in (4,2,1):                                    # locals of one size trade places
            place={loc[v]:v for v in c[0] if v in loc and size.get(v)==z}; used=set(); mine_=dict()
            for sl,holder in place.items():
                if (z,sl) in want: mine_[holder]=want[z,sl]; used.add(want[z,sl])
            left=[v for v in place.values() if v not in used]
            for h in place.values():
                if h not in mine_: mine_[h]=left.pop()
            new.update(mine_); miss+=sum(1 for y,sl in want if y==z and sl not in place)
        n2=([new.get(v,v) for v in c[0]],c[1])
        late=(violations(n2[0]) if LATE else 0)+(not in_order(n2[0]))       # an order that C++ does not allow is not a solution
        return bad*10+miss*10+late*10+(1-sc),(c if late else n2)
    rg=random.Random(int(sys.argv[5]) if len(sys.argv)>5 else 3)
    def mutate(c):
        top,inn=list(c[0]),list(c[1])
        for _ in range(rg.choice((1,1,2,3))):
            r=rg.random(); x=[v for v in top if v in X]
            if r<.25:
                if x and rg.random()<.5: top.remove(rg.choice(x))
                else:
                    v=rg.choice([v for v in X if v not in top] or [None])
                    if v: top.insert(rg.randrange(len(top)+1),v)
            elif r<.45 and at:
                v=rg.choice(list(at))
                if v in inn: inn.remove(v); top.insert(rg.randrange(len(top)+1),v)
                else: top.remove(v); inn.append(v)
            else:
                top_=[v for v in top if v[0]!='#']; odd=[v for v in top_ if size.get(v)!=4]; v=rg.choice(odd if odd and rg.random()<.5 else top_); top.remove(v); top.insert(rg.randrange(len(top)+1),v)
        return top,inn
    with tempfile.TemporaryDirectory(prefix='plc_',dir=slots.R/'build/w10',ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(W) as pool:
        cur=(top0,[v for v in inn0 if v in at])
        if KEEP:                                        # names whose constructors run in this order
            q=[i for i,v in enumerate(cur[0]) if v in KEEP]
            for i,v in zip(q,KEEP): cur[0][i]=v
        if MID: cur=(cur[0]+['#%d'%k for k in marks],cur[1])
        elif LATE:                                      # start from every local declared in front of the statement that first uses it
            lst=[]; rank={v:i for i,v in enumerate(top0+inn0)}; allv=[v for v in cur[0]]
            for k in marks:
                nx=next((q for q in marks if q>k),len(rest)); lst+=[v for v in sorted(allv,key=lambda v:(first[v],rank[v])) if k<=first[v]<nx]+['#%d'%k]
            cur=(lst,cur[1])
        state=slots.R/f'build/w10/c/place_{fn.replace("::","_")}.json'
        if GO and state.exists(): old=json.loads(state.read_text()); cur=(old[1],old[2])
        head=slots.quick_head(t,s[:a],make(cur),tmp); best=level=1e9; t0=time.time(); seen=set(); n=0; kk=0; fixed=None
        while time.time()-t0<T:
            B=[cur] if not n else []; tries=0
            if fixed: B+=fixed
            while len(B)<W*10 and tries<3000:
                tries+=1; c=mutate(cur); key=(tuple(size.get(v,v) if size.get(v)==4 else v for v in c[0]),frozenset(c[1]))
                if key in seen: continue
                seen.add(key)
                if LATE and not legal(c[0]) or [v for v in c[0] if v in KEEP]!=[v for v in KEEP if v in c[0]]: continue
                B.append(c)
            C=[B[i:i+10] for i in range(0,len(B),10)]; kk+=1
            G=[g for q in pool.map(lambda z:scopes.measure(t,head,[make(c) for c in z[1]],tmp,kk*100+z[0]),enumerate(C)) for g in q]; n+=len(B)
            R=[evaluate(c,g) for c,g in zip(B,G)]; j=min(range(len(B)),key=lambda i:R[i][0])
            if R[j][0]==-1:
                (t.p).write_bytes((s[:a]+make(B[j])+s[b:]).replace('\n','\r\n' if crlf else '\n').encode('utf-8')); print('HIT',fn,n,B[j],flush=True); return
            c0=int(R[j][0]/10+.5); lim=int(level/10+.5)         # sideways moves are free, one step up is taken now and then
            if R[j][0]<best-1e-6:
                best=R[j][0]; bestc=B[j]; print(fn,n,int(time.time()-t0),'%.3f'%best,B[j],flush=True)
            if c0<=lim or (c0==lim+1 and c0<=int(best/10+.5)+2 and rg.random()<.3):
                ties=[i for i in range(len(B)) if int(R[i][0]/10+.5)==c0]; i=rg.choice(ties); level=R[i][0]; cur=R[i][1]; fixed=[cur]
            else: fixed=None
        print('end',fn,best,n)
        if not state.exists() or json.loads(state.read_text())[0]>best: state.write_text(json.dumps([best,bestc[0],bestc[1]]))
        pathlib.Path(f'build/w10/c/place_{fn.replace("::","_")}.txt').write_text(make(bestc),encoding='utf-8')
if __name__=='__main__': main()

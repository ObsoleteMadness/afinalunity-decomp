"""variant_try.py: try variants of one function and score them against the original.
  from variant_try import *;  T=Tgt('3d/palette.c','palette_set')
  T.best({'name':'whole function text' or [(old,new),...]})      prints scores best first, returns the best text
  T.grid([[(old,new1),(old,new2)],...])                          every combination ('' keeps it)
  T.perm()                                                        climbs over the order of the declarations
  T.diff(text)  T.save(text)
  sdiff(T) / sbest(T,D)                                           the same with the stack slots masked: use these when the frame differs"""
import sys,os,re,io,shutil,pathlib,contextlib,itertools,random,argparse,difflib,tempfile,threading
R=pathlib.Path(__file__).resolve().parents[2]; os.chdir(R); sys.path[:0]=['tools/src','tools/re','tools']
import verify_trek as V, fdiff as F, le_loader
from concurrent.futures import ThreadPoolExecutor
LE=le_loader.LE('original/stunity/cd/STTNGINS/STTNG.OVL'); FX=set(LE.fix); SZ=F.sizes_map()
IDX={}
for l in open('trek/MERGED.tsv',encoding='utf-8').read().splitlines()[1:]:
    q=l.split('\t')
    if len(q)>2: IDX.setdefault(q[2],{})[q[1]]=int(q[0],16)
TMP=pathlib.Path(tempfile.mkdtemp(prefix='ot_',dir=R/'build/w10'))
CNT=itertools.count()
class Tgt:
    def __init__(s,f,fn,flags=None,watcom=None):
        s.f=f; s.fn=fn; s.p=R/'trek'/f; s.raw=s.p.read_bytes(); s.t=s.raw.decode('latin1').replace('\r\n','\n'); s.n=CNT; s.flags=flags; s.w=watcom
        m=re.search(r'^(?:[A-Za-z_][^\n;]*\b)?'+re.escape(fn)+r'\((?:[^;{}]|\n)*?\)\s*\n?\{',s.t,re.M); s.a=m.start(); s.b=s.t.index('\n}\n',s.a)+3; s.src=s.t[s.a:s.b]; s.va=IDX[f][fn]
    def edit(s,e,src=None):
        x=src or s.src
        if isinstance(e,str): return e.strip('\n')+'\n'
        for a,b in e:
            if a not in x: raise KeyError(a[:70])
            x=x.replace(a,b,1)
        return x
    def comp(s,x):
        k=next(s.n); d=TMP/f'{s.fn.replace(":","_")}{k}'; d.mkdir(); [shutil.copy(h,d) for h in s.p.parent.glob('*.h')]; c=d/s.p.name; t=s.t[:s.a]+x+s.t[s.b:]
        c.write_bytes(t.encode('latin1')); o=d/'m.obj'
        ff,cf,W=V.flags_for,V.compiler_for,None
        ok,log=V.compile_obj(c,o)
        return ok,log,o
    def one(s,x):
        ok,log,o=s.comp(x)
        if not ok: return -1,log.strip().replace(str(TMP),'')[-300:],0
        text,mask=V.omf_text(o); names=IDX[s.f]; plain={n.strip('_'):n for n in names}
        fl=[(q,plain.get(n.strip('_'),n.strip('_'))) for q,n in V.omf_publics(o)] if s.f.endswith('.c') else V.disasm_funcs(o)
        k=next(i for i,(q,n) in enumerate(fl) if n==s.fn); off=fl[k][0]; end=next((q for q,_ in fl[k+1:] if q>off),len(text)); oz=SZ[s.va]; orig=LE.read(s.va,oz); m=text[off:end]
        pad=len(m)-oz
        if 0<pad<=15 and bytes(m[oz:])==LE.read(s.va+oz,pad): m=m[:oz]
        if 0<len(m)-oz<=256:
            e=bytes(m[oz:]); th=LE.read(s.va+oz,len(e))
            if all(a==b or off+oz+i in mask for i,(a,b) in enumerate(zip(e,th))): m=m[:oz]
        a,b=V.normalize(s.va,orig,FX,off,m,mask)
        ex=a==b
        return (2 if ex else V.similarity(a,b)),'EXACT' if ex else '',(a,b)
    def safe(s,x):
        try: return s.one(x)
        except RuntimeError as e: return -1,str(e)[:80],0
    def many(s,D):
        ks=list(D); 
        with ThreadPoolExecutor(12) as ex: return dict(zip(ks,ex.map(lambda k:s.safe(D[k]),ks)))
    def best(s,D,show=12,base=True,quiet=False):
        X={}
        if base: X['(base)']=s.src
        for k,e in D.items():
            try: X[k]=s.edit(e)
            except KeyError as z: print('missing in',k,z)
        r=s.many(X); o=sorted(r,key=lambda k:-r[k][0])
        if not quiet:
            for k in o[:show]: print('%.4f'%r[k][0],k,r[k][1][:300])
        s.last=X[o[0]]; s.lasts=r[o[0]][0]; return s.last
    def grid(s,G,show=8):
        D={}
        for c in itertools.product(*[[None]+g for g in G]):
            e=[x for x in c if x]; D[' + '.join(x[1][:60].replace('\n','|') for x in e) or 'none']=[y for x in e for y in ([x] if isinstance(x[0],str) else x)]
        print(len(D),'combinations'); return s.best(D,show)
    def decls(s,x):
        i=x.index('{\n')+2; m=re.match(r'(?:[ \t]+(?:unsigned |struct |signed |register )?[A-Za-z_]\w* [^\n=(){}]*;[^\n]*\n)+',x[i:]); L=m[0].splitlines(True); return i,i+m.end(),L
    def perm(s,x=None,rounds=30,width=36,seed=1,secs=45):
        import time; t0=time.time(); rnd=random.Random(seed); x=x or s.src; i,j,L=s.decls(x); mk=lambda p:x[:i]+''.join(p)+x[j:]; cur=(s.one(mk(L))[0],L); seen={tuple(L)}; print('start',cur[0],len(L))
        while time.time()-t0<secs and cur[0]<2:
            C=[]
            while len(C)<width:
                p=cur[1][:]
                for _ in range(rnd.choice((1,1,1,2,3))):
                    a=rnd.randrange(len(p)); q=p.pop(a); p.insert(rnd.randrange(len(p)+1),q)
                if tuple(p) in seen:
                    if rnd.random()<.05: break
                    continue
                seen.add(tuple(p)); C.append(p)
            if not C: break
            r=s.many({k:mk(p) for k,p in enumerate(C)}); k=max(r,key=lambda k:r[k][0])
            if r[k][0]>=cur[0]:
                if r[k][0]>cur[0]: print('%.4f'%r[k][0],[re.sub(r'.*?(\w+)(\[.*)?;.*',r'\1',z.strip()) for z in C[k]],flush=True)
                cur=(r[k][0],C[k])
        s.last=mk(cur[1]); s.lasts=cur[0]; return s.last
    def diff(s,x=None,ctx=2):
        r=s.one(x or s.last); print(s.fn,r[0],r[1])
        if r[0]<0 or r[0]==2: return
        A=F.insns(r[2][0],s.va); B=F.insns(r[2][1]); raw=F.insns(LE.read(s.va,SZ[s.va]),s.va)
        fa=lambda z:f'{z.mnemonic} {z.op_str}'
        for tag,a,b,c,d in difflib.SequenceMatcher(None,[F.key(z) for z in A],[F.key(z) for z in B],autojunk=False).get_opcodes():
            if tag=='equal':
                n=b-a
                for k in range(n):
                    if k<ctx or k>=n-ctx: print('    ',f'{A[a+k].address:x}',fa(A[a+k]))
                    elif k==ctx: print('     ..')
            else:
                for z in A[a:b]: print('O    ',f'{z.address:x}',fa(z))
                for z in B[c:d]: print('  M  ',f'{z.address:x}',fa(z))
    def save(s,x=None):
        x=x or s.last; t=s.p.read_bytes().decode('latin1'); crlf='\r\n' in t; t=t.replace('\r\n','\n'); assert s.src in t; t=t.replace(s.src,x,1); s.p.write_bytes((t.replace('\n','\r\n') if crlf else t).encode('latin1')); print('saved',s.fn,s.lasts)
        s.t=t; s.b=s.a+len(x); s.src=x
import atexit; atexit.register(lambda:shutil.rmtree(TMP,ignore_errors=True))
_slot=re.compile(r'\[(esp|ebp)( [-+] \w+)?\]')
def keys(T,r):
    A=F.insns(r[2][0],T.va); B=F.insns(r[2][1]); fa=lambda z:_slot.sub('[S]',re.sub(r'^(\w+) (0x)?[0-9a-f]+$',lambda m:m[1]+' L' if m[1][0]=='j' or m[1] in('call','loop') else m[0],f'{z.mnemonic} {z.op_str}')) if z.op_str[:3] not in('esp','ebp') or z.mnemonic not in('sub','add') else z.mnemonic+' esp'
    return A,B,[fa(z) for z in A],[fa(z) for z in B]
def struct(T,r):
    if r[0]<0: return -1
    if r[0]==2: return 1
    A,B,a,b=keys(T,r); return difflib.SequenceMatcher(None,a,b,autojunk=False).ratio()
def sdiff(T,x=None,cap=90):
    r=T.one(x or T.last); print(T.fn,r[0],'struct %.4f'%struct(T,r),r[1])
    if r[0]<0 or r[0]==2: return
    A,B,a,b=keys(T,r); raw=lambda z:f'{z.mnemonic} {z.op_str}'; n=0; out=[]
    for tag,i,j,k,l in difflib.SequenceMatcher(None,a,b,autojunk=False).get_opcodes():
        if tag=='equal': continue
        out.append(f'  -- {A[i].address if i<len(A) else 0:x}'); out+=['O '+raw(z) for z in A[i:j]]+['    M '+raw(z) for z in B[k:l]]
    print('\n'.join(out[:cap])); 
    if len(out)>cap: print('...',len(out)-cap,'more')
def sbest(T,D,show=8):
    X={'(base)':T.src}
    for k,e in D.items():
        try: X[k]=T.edit(e)
        except KeyError as z: print('missing in',k,z)
    R=T.many(X); S={k:(struct(T,r)+r[0]/10 if r[0]!=2 else 2) for k,r in R.items()}; o=sorted(S,key=lambda k:-S[k])
    for k in o[:show]: print('%.4f sim %.4f'%(S[k],R[k][0]),k,R[k][1][:200])
    T.last=X[o[0]]; T.lasts=R[o[0]][0]; return T.last

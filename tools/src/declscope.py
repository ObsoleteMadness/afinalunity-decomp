"""declscope.py FILE FUNC VA [SECONDS] [WORKERS]: random search over where a function's locals are declared, for functions that differ only in stack slots.
Each local is either in the declaration list at the top (in any order) or declared at its first assignment, `int x = ...;`, which puts it in the
inner scope: inner locals are not part of the function's name list, so they change how that list is sorted.  An exact hit is written to the source."""
import sys,re,random,time
sys.path.insert(0,'build/w10/c')
from par import *
from put_funcs import span
from climb import DR
DI=re.compile(r'^(\s+)((?:const |unsigned |signed |struct )*[A-Za-z_]\w*(?:\s*\*+\s*|\s+))(\w+)( = .*)$')
def main():
    f,fn,va=sys.argv[1],sys.argv[2],int(sys.argv[3],16); T=float(sys.argv[4]) if len(sys.argv)>4 else 60; W=int(sys.argv[5]) if len(sys.argv)>5 else 10
    rg=random.Random(7); s=open('trek/'+f,'rb').read().decode(); crlf='\r\n' in s; u=s.replace('\r\n','\n'); a,b=span(u,fn); L=u[a:b].split('\n')
    st=next(k for k,l in enumerate(L) if l.startswith('{'))+1
    kw=('return','delete','goto','else','case')
    idx=[k for k in range(st,len(L)) if DR.match(L[k]) and re.match(r'  \S',L[k])]
    decl={DR.match(L[k]).group(1):L[k].strip() for k in idx}; rest=[l for k,l in enumerate(L) if k not in idx]
    start=[]                                           # locals now declared at their first use
    for k,l in enumerate(rest):
        m=DI.match(l)
        if m and m[2].split()[0] not in kw and m[3] not in decl: decl[m[3]]=(m[2]+m[3]+';').strip(); rest[k]=m[1]+m[3]+m[4]; start.append(m[3])
    at={}                                              # first textual use that is a plain assignment or a for-init
    for v in decl:
        k=next((k for k in range(st,len(rest)) if re.search(r'\b%s\b'%v,rest[k])),None)
        if k is not None and '[' not in decl[v] and re.match(r'\s+(for \()?%s = '%v,rest[k]): at[v]=k
    top0=[v for v in decl if v not in start]
    def make(top,inn,ret):
        r=rest[:]
        for v in inn:
            k=at[v]; r[k]=re.sub(r'\b%s = '%v,lambda m:decl[v][:-1]+' = ',r[k],count=1)
        return '\n'.join(r[:st]+['  '+(decl[v] if v in decl else v) for v in top]+r[st:])
    RET=None if re.search(r'\bvoid \*?%s'%fn.split('::')[-1],u[a:b]) else 'if (0) return 0;'
    cur=(top0,[v for v in start if v in at]); seen=set(); t0=time.time(); best=1e9; n=0
    with ProcessPoolExecutor(W,initializer=init) as ex:
        while time.time()-t0<T:
            B=[] if n else [cur]; tries=0
            while len(B)<W*8 and tries<4000:
                tries+=1; top,inn=list(cur[0]),list(cur[1])
                for _ in range(rg.choice((1,1,2,3))):
                    if rg.random()<.3:                     # unused names and an early return: both only lengthen the name list
                        x=[v for v in top if v not in decl]
                        if x and rg.random()<.5: top.remove(rg.choice(x))
                        elif len(x)<4:
                            v=rg.choice((RET,'int unused1;','int unused2;','char unused3;','Coord3 unused4;'))
                            if v and v not in top: top.insert(rg.randrange(len(top)+1),v)
                        continue
                    if at and rg.random()<.4:
                        v=rg.choice(list(at))
                        if v in inn: inn.remove(v); top.insert(rg.randrange(len(top)+1),v)
                        else: top.remove(v); inn.append(v)
                    elif len(top)>1: v=top.pop(rg.randrange(len(top))); top.insert(rg.randrange(len(top)+1),v)
                key=(tuple(top),frozenset(inn))
                if key in seen: continue
                seen.add(key); B.append((top,inn))
            if not B: break
            J=[(f,fn,va,(u[:a]+make(t,i,0)+u[b:]).replace('\n','\r\n' if crlf else '\n')) for t,i in B]
            r=list(ex.map(one,J)); n+=len(B); j=min(range(len(B)),key=lambda q:r[q][0])
            if r[j][0]<best or (r[j][0]==best and rg.random()<.5):
                if r[j][0]<best: print(fn,n,r[j][0],B[j],flush=True); open(f'build/w10/c/best_{fn}.txt','w',encoding='utf-8').write(J[j][3])
                best=r[j][0]; cur=B[j]
            if best==0:
                p=pathlib.Path('trek')/f; now=p.read_bytes().decode().replace('\r\n','\n'); x,y=span(now,fn)
                p.write_bytes((now[:x]+make(*B[j],0)+now[y:]).replace('\n','\r\n' if crlf else '\n').encode()); print('HIT',fn,flush=True); return
    print('end',fn,best,n)
if __name__=='__main__': main()

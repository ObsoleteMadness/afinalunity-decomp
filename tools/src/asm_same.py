"""asm_same.py OLD.asm [NEW.asm]: assembles both with WASM and compares every byte of code and data and every fixup by address; exit code 1 = different.
NEW defaults to trek/platform/dos/lowlevel.asm."""
import sys,pathlib; R=pathlib.Path(__file__).resolve().parents[2]; sys.path[:0]=[str(R/x) for x in('tools/src','tools','tools/re')]
import asm_module as A
def recs(p):
    d=p.read_bytes();i=0;o=[]
    while i<len(d):
        t=d[i];n=int.from_bytes(d[i+1:i+3],'little')
        if t not in(0x80,0x88,0x90,0x91,0x96,0xB6,0xB7): o.append((t,d[i+3:i+2+n]))
        i+=3+n
    return o
r=[]
NEW=sys.argv[2] if len(sys.argv)>2 else str(R/'trek/platform/dos/lowlevel.asm')
for f,n in((sys.argv[1],'old'),(NEW,'new')):
    ob=R/f'build/w10/asm_same_{n}.obj'; ob.unlink(missing_ok=True)
    ok,log=A.assemble(pathlib.Path(f).resolve(),ob); print(n,ok,log[-1500:]); r.append(recs(ob) if ok else [])
if not all(r): sys.exit(1)
def seg(q):
    im={};fx={};last=None
    for t,x in q:
        if t in(0xA0,0xA1):
            w=4 if t==0xA1 else 2; o=int.from_bytes(x[1:1+w],'little'); last=(x[0],o)
            for i,c in enumerate(x[1+w:]): im[(x[0],o+i)]=c
        elif t in(0xA2,0xA3): last=None
        elif t in(0x9C,0x9D):
            i=0;w=4 if t==0x9D else 2
            while i<len(x):
                if not x[i]&0x80: raise SystemExit('FIXUPP thread records are not handled')
                pos=((x[i]&3)<<8)|x[i+1]; j=i+2; f=x[j]; j+=1
                if not f&0x80 and (f>>4&7)<3: j+=1+(x[j]>>7)
                if not f&8: j+=1+(x[j]>>7)
                if not f&4: j+=w
                fx[(last[0],last[1]+pos)]=(x[i]&0xfc,x[i+2:j]); i=j
    return im,fx
(a,fa),(b,fb)=map(seg,r)
D=[k for k in sorted(set(a)|set(b)) if a.get(k)!=b.get(k)]; bad=len(D); print('bytes',len(a),'differ',len(D),[(k[0],hex(k[1]),a.get(k),b.get(k)) for k in D[:20]])
D=[k for k in sorted(set(fa)|set(fb)) if fa.get(k)!=fb.get(k)]; print('fixups',len(fa),'differ',len(D),[(k[0],hex(k[1]),fa.get(k),fb.get(k)) for k in D[:6]])
sys.exit(1 if bad or D else 0)

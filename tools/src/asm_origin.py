"""asm_origin.py: does any code of lowlevel.asm come from a library, and is any of it compiler output?
1. every N-byte window of the original code (relocated operands excluded) is looked up in the raw bytes of the vendor .lib/.obj files.
2. per function: register-to-register encodings (assembler 8B/33/2B form or Watcom 89/31/29 form), frame style, hand-only instructions."""
import sys,os,pathlib,re,collections,capstone
sys.path[:0]=['tools','tools/re','tools/src']
import le_loader, verify_trek as V
b=open('build/re/flat.bin','rb').read(); BASE=0x10000; N=int(sys.argv[1]) if len(sys.argv)>1 else 11
rows=[]
allv=[]
for l in open('src/MERGED.tsv',encoding='utf-8'):
    c=l.rstrip('\n').split('\t')
    try: v=int(c[0],16)
    except ValueError: continue
    allv.append(v)
    if 'lowlevel.asm' in l: rows.append((v,c[1]))
rows.sort(); S=[v for v,_ in rows]; END=0x36e54
# library bytes: LEDATA payloads joined per file
def omf(d):
    out=[];i=0
    while i+3<=len(d):
        t=d[i]; n=int.from_bytes(d[i+1:i+3],'little')
        if t in(0xA0,0xA1): out.append(d[i+4:i+2+n])
        if n==0 or t==0: i=(i//16+1)*16; continue
        i+=3+n
        if t in(0x8A,0x8B): i=(i+15)//16*16
        if t==0xF1: break
    return b''.join(out)
G=collections.defaultdict(list)
for root,tag in[('vendor/WATCOM10a','watcom'),('vendor/WATCOM95','watcom')]+[(d,t) for v,t in (('SCITECH_LIBS','scitech'),('HMI_LIBS','hmi')) if (d:=os.environ.get(v))]:
    for p in pathlib.Path(root).rglob('*'):
        if p.suffix.lower() in('.lib','.obj') and p.is_file(): G[tag].append((p,omf(p.read_bytes())))
W={}
for tag,L in G.items():
    print(tag,len(L),'files',sum(len(d) for _,d in L),'bytes of code and data')
want=collections.defaultdict(list)
def add(lo,hi):
    for a in range(lo,hi-N): 
        w=b[a-BASE:a-BASE+N]
        if len(set(w))>5: want[w].append(a)
add(S[0],END); add(0xc33e0-0x1300,0xc33e0); add(0xddc00,0xdf200)      # the last two: known Watcom runtime, the control
hits=collections.defaultdict(set)
for tag,L in G.items():
    seen=set()
    for p,d in L:
        for i in range(len(d)-N):
            w=d[i:i+N]
            if w in want:
                for a in want[w]: hits[a].add((tag,p.name))
def cover(lo,hi):
    c=set(); who=collections.Counter()
    for a in range(lo,hi):
        if a in hits: c|=set(range(a,a+N)); who.update(hits[a])
    return len(c&set(range(lo,hi)))/(hi-lo),who.most_common(2)
for lo,hi in((0xc33e0-0x1300,0xc33e0),(0xddc00,0xdf200)): print('control: runtime %x'%lo,'%.0f%%'%(100*cover(lo,hi)[0]))
tot=cover(S[0],END); print('lowlevel.asm total %.1f%%'%(100*tot[0]))
md=capstone.Cs(3,4); md.detail=False
ASM={0x8b,0x33,0x2b,0x03,0x0b,0x23,0x3b,0x8a,0x32,0x2a,0x02,0x0a,0x22,0x3a,0x13,0x1b}; WAT={x-2 for x in ASM}
T=collections.Counter()
for k,(v,n) in enumerate(rows):
    e=S[k+1] if k+1<len(S) else END
    r=w=0; hand=set(); ins=list(md.disasm(b[v-BASE:e-BASE],v))
    for i in ins:
        o=bytes(i.bytes); j=1 if o[0]==0x66 else 0
        if len(o)>j+1 and o[j+1]>=0xC0:
            r+=o[j] in ASM; w+=o[j] in WAT
        if re.match(r'pushal|popal|int|iret|cli|sti|in$|out$|loop|lods|stos|movs|rep|pushf|popf|stc|clc|cld|xlat|lcall|jecxz|std',i.mnemonic) or re.search(r'\b[defgs]s\b,|, [cdefgs]s\b',i.op_str) and i.mnemonic in('mov','push','pop'): hand.add(i.mnemonic)
        if i.mnemonic in('push','pop') and re.fullmatch('[cdefgs]s',i.op_str): hand.add('segment')
    c,who=cover(v,e); T['asm form']+=r; T['watcom form']+=w
    if c>.3 or w or not hand: print('%x %-34s %4d bytes lib %3.0f%% %s | asm-form %d watcom-form %d | %s | %s'%(v,n,e-v,c*100,[x[0][1] for x in who][:2] if c>.15 else '',r,w,'frame' if [i.mnemonic+i.op_str for i in ins[:2]]==['pushebp','movebp, esp'] else '-',','.join(sorted(hand))))
print(dict(T))

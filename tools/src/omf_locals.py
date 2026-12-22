"""omf_locals.py OBJ [FUNCSUBSTR]: list local variables and their [ebp] offsets from Watcom -d2 $$SYMBOLS."""
import struct, sys, re
def segdata(path, want='$$SYMBOLS'):
    d=open(path,'rb').read(); i=0; lnames=['']; segnames=[None]; data={}
    while i<len(d):
        t=d[i]; ln=struct.unpack('<H',d[i+1:i+3])[0]; b=d[i+3:i+2+ln]
        if t==0x96:
            j=0
            while j<len(b):
                n=b[j]; lnames.append(b[j+1:j+1+n].decode('latin1')); j+=1+n
        elif t in (0x98,0x99):
            # attr, length (4 for 0x99), segname idx, classname idx
            k=1
            if (b[0]>>5)==0: k+=3
            k+=4 if t==0x99 else 2
            idx=b[k]; 
            if idx&0x80: idx=((idx&0x7f)<<8)|b[k+1]
            segnames.append(lnames[idx])
        elif t in (0xA0,0xA1):
            seg=b[0]; off=struct.unpack('<I',b[1:5])[0] if t==0xA1 else struct.unpack('<H',b[1:3])[0]
            dat=b[5:] if t==0xA1 else b[3:]
            name=segnames[seg] if seg<len(segnames) else None
            if name==want:
                buf=data.setdefault(name,bytearray())
                if len(buf)<off+len(dat): buf.extend(b'\0'*(off+len(dat)-len(buf)))
                buf[off:off+len(dat)]=dat
        i+=3+ln
    return bytes(data.get(want,b''))
def records(sym):
    i=0
    while i<len(sym):
        n=sym[i]
        if n==0: break
        yield sym[i:i+n]; i+=n
if __name__=='__main__':
    sym=segdata(sys.argv[1]); sub=sys.argv[2] if len(sys.argv)>2 else None
    cur=None; show=sub is None
    for r in records(sym):
        kind=r[1]
        if kind in (0x24,0x21,0x25,0x22):   # routine
            nm=re.findall(rb'[\x20-\x7e]{3,}', r)
            cur=nm[-1].decode() if nm else '?'
            show = sub is None or sub in cur
            if show: print('ROUTINE', cur)
        elif kind in (0x23,0x20):
            if show: print('  BLOCK')
        elif kind==0x11 and show:
            loc=r[2]
            if loc in (0x10,0x11,0x12):
                sz={0x10:1,0x11:2,0x12:4}[loc]; off=int.from_bytes(r[3:3+sz],'little',signed=True)
                rest=r[3+sz:]
            else:
                off=None; rest=r[3:]
            nm=re.findall(rb'[\x20-\x7e]+$', r)
            print('   local %-20s bp%+d  (loc %02x)' % (nm[0].decode() if nm else '?', off if off is not None else 0, loc))

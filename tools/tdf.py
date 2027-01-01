"""Lists EA Blaze's messages from the game's own tables: every class with its fields (tag, type, offset). usage: tdf.py [regex]"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import struct,re,sys,pickle
sys.path.insert(0,ROOT+r'\tools'); import asm
D=open(asm.L+r'\image.bin','rb').read(); B=0x82000000; F=asm.F
u=lambda a:struct.unpack('>I',D[a-B:a-B+4])[0]
def s(a):
    o=a-B; return D[o:D.index(b'\0',o)].decode('latin1')
def const(f):  # a function that only returns an address
    x=F.get('%08X'%f)
    if not x or len(x)>4: return None
    r=0
    for l in x:
        m=re.match(r'lis r\d+,(-?\d+)',l)
        if m: r=int(m[1])<<16&0xffffffff
        m=re.match(r'(?:addi|ori) r3,r\d+,(-?\d+)',l)
        if m: r=(r+int(m[1]))&0xffffffff
    return r
def tag(t):
    t>>=8; return ''.join(chr((t>>k&63)+32) if t>>k&63 else '' for k in (18,12,6,0))
T=['0 objs?']*28
def main(rx):
    names={}
    for f,x in F.items():
        if len(x)<=4 and re.fullmatch('[0-9A-F]{8}',f):
            a=const(int(f,16))
            if a and B<=a<B+len(D) and D[a-B:a-B+7]==b'Blaze::': names[int(f,16)]=s(a)
    out={}
    for o in range(0,0x100000 if 0 else len(D)-40,4):
        w=struct.unpack('>I',D[o:o+4])[0]
        if w in names:
            v=o-20; t=const(struct.unpack('>I',D[v+32:v+36])[0])
            out.setdefault(names[w],(v+B,t))
    for n in sorted(out):
        if not re.search(rx,n): continue
        v,t=out[n]; print(n,'vtable %08X'%v)
        if not t: continue
        for _ in range(100):
            w,ty,size,off,d1,d2=struct.unpack('>IBBHII',D[t-B:t-B+16])
            nt=''
            print('   %-4s type %-2d %s+%d  %x %x'%(tag(w),ty,'*' if w&1 else ' ',off,d1,d2))
            if not size: break
            t+=size
if __name__=='__main__': main(sys.argv[1] if len(sys.argv)>1 else '.')

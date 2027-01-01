"""Prints recompiled functions as PowerPC with data addresses and float constants filled in. usage: asm.py <addr>[:from-to] ...
callers:<addr> lists callers. The first run makes an index (tw14\\logs\\asm.pickle)."""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import re,sys,glob,os,pickle,struct
G=ROOT+r'\tw14\generated\default'; L=ROOT+r'\tw14\logs'; idx=L+r'\asm.pickle'
if not os.path.exists(idx):
    F={}
    for f in glob.glob(G+r'\*recomp*.cpp'):
        cur=None
        for l in open(f,encoding='utf-8'):
            if l.startswith('DEFINE_REX_FUNC'): cur=F.setdefault(l[20:28],[])
            elif cur is not None and l.startswith('\t// '): cur.append(l[4:].strip())
            elif cur is not None and l.startswith('loc_'): cur.append(l.strip())
    pickle.dump(F,open(idx,'wb'))
F=pickle.load(open(idx,'rb')); C={}
def fl(a):  # constants from a memory dump, if there is one
    global D
    try: D
    except NameError: D=open(L+r'\image.bin','rb').read() if os.path.exists(L+r'\image.bin') else b''
    o=a-0x82000000; return struct.unpack('>f',D[o:o+4])[0] if 0<=o<len(D)-4 else None
if __name__=='__main__':
    for q in sys.argv[1:]:
        if q.startswith('callers:'):
            t='0x'+q[8:].lower(); print(q,' '.join(f for f,x in F.items() if any(l.endswith(t) and l.startswith(('bl ','b ')) for l in x) and f.lower()!=t[2:])); continue
        a,_,r=q.partition(':'); lo,hi=(int(v) for v in r.split('-')) if r else (0,10**9); reg={}; print('==',a,len(F[a]),'lines')
        for n,l in enumerate(F[a]):
            s=l.split(None,1); op=s[0]; x=s[1] if len(s)>1 else ''; note=''
            if op=='lis': d,v=x.split(','); reg[d]=(int(v)<<16)&0xffffffff
            else:
                m=re.match(r'(\w+),(-?\d+)\((r\d+)\)$',x) or None
                if m and m[3] in reg:
                    e=(reg[m[3]]+int(m[2]))&0xffffffff; v=fl(e); note='   ; %08X'%e+(' = %g'%v if op=='lfs' and v is not None else '')
                m2=re.match(r'(r\d+),(r\d+),(-?\d+)$',x)
                if op=='addi' and m2 and m2[2] in reg: reg[m2[1]]=(reg[m2[2]]+int(m2[3]))&0xffffffff; note='   ; %08X'%reg[m2[1]]
                elif not op.startswith(('st','cmp','mt','lf','b')):
                    m3=re.match(r'(r\d+)',x)
                    if m3: reg.pop(m3[1],None)
            if lo<=n<=hi: print('%4d  %s%s'%(n,l,note))

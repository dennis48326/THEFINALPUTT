"""Which recompiled functions use a data address (lis + offset). usage: refs.py <address hex>...   (run anywhere)"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import re,sys,glob,os,pickle
G=ROOT+r'\tw14\generated\default'; idx=os.path.join(ROOT+r'\tw14\logs','refs.pickle')
if not os.path.exists(idx):
    R={}
    for f in glob.glob(G+r'\*recomp*.cpp'):
        fn=None; reg={}
        for l in open(f,encoding='utf-8'):
            if l.startswith('DEFINE_REX_FUNC'): fn=l[16:28]; reg={}; continue
            if not l.startswith('\t// '): continue
            s=l[4:].split(None,1); op=s[0]; a=s[1].strip() if len(s)>1 else ''
            if op=='lis': r,v=a.split(','); reg[r]=(int(v)<<16)&0xffffffff; continue
            m=re.match(r'(\w+),(-?\d+)\((r\d+)\)$',a)
            if m and m[3] in reg: R.setdefault((reg[m[3]]+int(m[2]))&0xffffffff,[]).append((fn,op))
            m=re.match(r'(r\d+),(r\d+),(-?\d+)$',a)
            if op=='addi' and m and m[2] in reg:
                v=(reg[m[2]]+int(m[3]))&0xffffffff; R.setdefault(v,[]).append((fn,'addi')); reg[m[1]]=v; continue
            m=re.match(r'(r\d+)',a)
            if m and m[1] in reg and not op.startswith(('st','cmp','mt')): reg.pop(m[1],None)
    pickle.dump(R,open(idx,'wb'))
R=pickle.load(open(idx,'rb'))
for a in sys.argv[1:]:
    c={}
    for x in R.get(int(a,16),[]): c[x]=c.get(x,0)+1
    print(a,' '.join('%s:%s%s'%(f,o,'x%d'%n if n>1 else '') for (f,o),n in c.items()))

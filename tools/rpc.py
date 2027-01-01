"""Lists the commands of EA Blaze's components: runs the game's own id -> name functions. usage: rpc.py"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import re,sys,struct
sys.path.insert(0,ROOT+r'\tools'); import asm
D=open(asm.L+r'\image.bin','rb').read(); B=0x82000000; F=asm.F; M=0xffffffff
def run(f,arg,r3=0):
    x=F[f]; a=int(f,16); at={}; code=[]
    for l in x:
        if l.startswith('loc_'): at[int(l[4:12],16)]=len(code)
        else: at[a+4*len(code)]=len(code); code.append(l)
    r=[0]*32; r[3]=r3; r[4]=arg; r[1]=0x70000000; cr=0; ctr=0; pc=0
    R=lambda n:int(n[1:])
    for _ in range(400):
        l=code[pc]; pc+=1; op,_,o=l.partition(' '); o=o.strip().split(',')
        if op=='blr': return r[3]
        if op in('nop',): continue
        if op=='lis': r[R(o[0])]=int(o[1])<<16&M
        elif op=='li': r[R(o[0])]=int(o[1])&M
        elif op=='addi': r[R(o[0])]=((r[R(o[1])] if o[1]!='r0' else 0)+int(o[2]))&M
        elif op=='ori': r[R(o[0])]=r[R(o[1])]|int(o[2])
        elif op=='mr': r[R(o[0])]=r[R(o[1])]
        elif op=='add': r[R(o[0])]=(r[R(o[1])]+r[R(o[2])])&M
        elif op=='clrlwi': r[R(o[0])]=r[R(o[1])]&(M>>int(o[2]))
        elif op=='rlwinm':
            v=r[R(o[1])]; s,b,e=map(int,o[2:]); v=(v<<s|v>>(32-s))&M if s else v; r[R(o[0])]=v&(M>>b)&(M<<(31-e))&M
        elif op in('cmpwi','cmplwi'):
            v=r[R(o[-2])]; w=int(o[-1]); v=v-(1<<32) if op=='cmpwi' and v>>31 else v; cr=(v>w)-(v<w)
        elif op in('beq','bne','bgt','blt','bge','ble'):
            if {'beq':cr==0,'bne':cr!=0,'bgt':cr>0,'blt':cr<0,'bge':cr>=0,'ble':cr<=0}[op]: pc=at[int(o[-1],16)]
        elif op=='b':
            t=int(o[-1],16)
            if t not in at: return None
            pc=at[t]
        elif op in('lbzx','lhzx','lwzx'):
            n={'b':1,'h':2,'w':4}[op[1]]; e=((r[R(o[1])] if o[1]!='r0' else 0)+r[R(o[2])])&M; r[R(o[0])]=int.from_bytes(D[e-B:e-B+n],'big')
        elif op=='mtctr': ctr=r[R(o[0])]
        elif op=='bctr': pc=at[ctr]
        else: return None
    return None
def s(a):
    if not a or not B<=a<B+len(D): return None
    o=a-B; t=D[o:D.index(b'\0',o)]
    return t.decode() if re.fullmatch(rb'[A-Za-z][A-Za-z0-9_]{2,}',t) else None
if __name__=='__main__':
    for f,x in sorted(F.items()):
        if not re.fullmatch('8[0-9A-F]{7}',f) or len(x)<8 or len(x)>2500 or not re.match(r'clrlwi r11,r4,16',x[0]): continue
        got={}
        try:
            for c in range(0,1300):
                n=s(run(f,c))
                if n: got[c]=n
        except (KeyError,IndexError,ValueError): pass
        if got: print('==',f,len(got)); print('  '+', '.join('%d %s'%(c,n) for c,n in got.items()))

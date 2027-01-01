"""Finds numbers in the running game that advance steadily, and compares their speed per real second at 30 and 60 fps.
usage: speedscan.py <pid> [seconds between samples]   Prints groups by (speed at 30, ratio 60/30)."""
import sys,time,struct,ctypes as C,numpy as np
import dtscan as d
np.seterr(all='ignore'); gap=float(sys.argv[2]) if len(sys.argv)>2 else .5; k=d.k; h=d.h; B=d.B
class M(C.Structure): _fields_=[('b',C.c_uint64),('ab',C.c_uint64),('ap',C.c_uint32),('p',C.c_uint16),('s',C.c_uint64),('st',C.c_uint32),('pr',C.c_uint32),('t',C.c_uint32)]
k.VirtualQueryEx.restype=C.c_size_t; k.VirtualQueryEx.argtypes=[C.c_void_p,C.c_uint64,C.POINTER(M),C.c_size_t]
R=[];a=B; m=M()
while a<B+0xA0000000 and k.VirtualQueryEx(h,a,C.byref(m),C.sizeof(m)):
    if m.st==0x1000 and m.pr&0xE6 and not m.pr&0x100:
        s=max(m.b,a)
        while s<m.b+m.s: n=min(0x200000,m.b+m.s-s); R.append((s,n)); s+=n
    a=m.b+m.s
print('MB',sum(n for _,n in R)>>20,len(R),'from %x to %x'%(R[0][0]-B,R[-1][0]-B))
bufs=[[np.zeros(n//4,'>u4') for _,n in R] for _ in range(4)]
def take(i):
    T=[]
    for (s,n),b in zip(R,bufs[i]): g=C.c_size_t(); k.ReadProcessMemory(h,C.c_void_p(s),b.ctypes.data_as(C.c_void_p),n,C.byref(g)); T.append(time.perf_counter())
    return T
def slopes(f):
    d.rate(f); time.sleep(1.5); t0=time.perf_counter(); T=[]
    for i in range(4):
        while time.perf_counter()<t0+i*gap: time.sleep(.001)
        T.append(take(i))
    print('one pass',round(T[0][-1]-T[0][0],2),'s'); out={}
    for c,(s,n) in enumerate(R):
        w=[bufs[i][c] for i in range(4)]; ch=np.nonzero((w[0]!=w[1])&(w[1]!=w[2])&(w[2]!=w[3]))[0]
        if not len(ch): continue
        for kind in 'fi':
            x=np.array([v[ch].view('>f4' if kind=='f' else '>i4').astype('f8') for v in w]); dt=np.diff([T[i][c] for i in range(4)])[:,None]; v=np.diff(x,axis=0)/dt; me=v.mean(0)
            ok=np.isfinite(me)&(abs(me)>.02)&(abs(me)<3e5)&((v.max(0)-v.min(0))<.13*abs(me))&(abs(x[0])<1e7)&(abs(x[0])>(1e-3 if kind=='f' else 0))
            for j in np.nonzero(ok)[0]: out[(s-B+4*int(ch[j]),kind)]=me[j]
    return out
A=slopes(30); Z=slopes(60); d.rate(30)
from collections import defaultdict
g=defaultdict(list)
for q in A:
    if q in Z: g[(q[1],float('%.2g'%A[q]),round(Z[q]/A[q]*4)/4)].append(q[0])
for key,l in sorted(g.items(),key=lambda e:(-e[0][2],-len(e[1])))[:int(sys.argv[3]) if len(sys.argv)>3 else 70]: print(*key,len(l),' '.join('%X'%x for x in l[:6]))

"""Like swingscan.py for one swing at one rate, but lists the numbers that move along with the club (0x8370AC30) and those that count.
usage: corscan.py <pid> <30|60>"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import sys,time,ctypes as C,numpy as np
a0=sys.argv; sys.argv=[a0[0],a0[1]]
import dtscan as d, speedscan_regions as r
np.seterr(all='ignore'); pad=ROOT+r'\tw14\logs\pad.txt'; f=int(a0[2])
def put(b=0,y=0):
    for _ in range(50):
        try:
            with open(pad,'w') as h: h.write('%x 0 %d 0 0 0 0'%(b,y)); return
        except OSError: time.sleep(.001)
R=r.regions(d); N=34; bufs=[[np.zeros(n//4,'>u4') for _,n in R] for _ in range(N)]
d.rate(f); time.sleep(1); put(0x1000); time.sleep(.3); put(); time.sleep(3.5); t=time.perf_counter(); put(0,-32767); T=[]; fwd=0
for i in range(N):
    while time.perf_counter()<t+i*.04:
        if not fwd and time.perf_counter()>t+.9: put(0,32767); fwd=1
        time.sleep(.0005)
    for (s,n),b in zip(R,bufs[i]): g=C.c_size_t(); d.k.ReadProcessMemory(d.h,C.c_void_p(s),b.ctypes.data_as(C.c_void_p),n,C.byref(g))
    T.append(time.perf_counter()-t)
time.sleep(.3); put(); d.rate(30)
def get(a): 
    for c,(s,n) in enumerate(R):
        if s<=d.B+a<s+n: return np.array([bufs[i][c][(d.B+a-s)//4:][:1].view('>f4')[0] for i in range(N)],'f8')

bk=[i for i in range(N) if .06<T[i]<.62]; dn=[i for i in range(N) if .96<T[i]<1.3]; H={}
for c,(s,n) in enumerate(R):
    x=np.array([bufs[i][c] for i in range(N)]); q=np.nonzero(((x[bk][1:]!=x[bk][:-1]).sum(0)>=7)&((x[dn][1:]!=x[dn][:-1]).sum(0)>=4))[0]
    if not len(q): continue
    for kind,w in (('f','>f4'),('i','>i4')):
        v=x[:,q].view(w).astype('f8'); mo=lambda ix:np.maximum((np.diff(v[ix],axis=0)>=0).mean(0),(np.diff(v[ix],axis=0)<=0).mean(0))
        L=len(bk)-1; ok=np.isfinite(v).all(0)&(mo(bk)>.93)&(mo(dn)>.8)&(np.ptp(v,0)>(1e-3 if kind=='f' else 3))&(abs(v).max(0)<(1e5 if kind=='f' else 2e9))
        hold=[i for i in range(N) if .78<T[i]<.9]; ok&=np.ptp(v[hold],0)<.05*np.ptp(v,0)
        for j in np.nonzero(ok)[0]: H[(s-d.B+4*int(q[j]),kind)]=v[:,j]
print(len(H),'t',' '.join('%.2f'%t for t in T[::2]))
for (a,k),y in sorted(H.items()):
    if not 0x8370C000<=a<0x8370E000: print('%s%X '%(k,a),' '.join('%.4g'%v for v in y[::2]))

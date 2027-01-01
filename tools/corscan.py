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
W=[i for i in range(N) if T[i]<1.25]; ref=get(0x8370AC30)[W]; ref=(ref-ref.mean())/ref.std(); hit=[]
for c,(s,n) in enumerate(R):
    for kind,w,step in (('f','>f4',4),('i','>i4',4),('h','>i2',2)):
        x=np.array([bufs[i][c] for i in W]); ch=(x[1:]!=x[:-1]).sum(0); q=np.nonzero(ch>=8)[0]
        if not len(q): continue
        v=x[:,q].view(w) if step==4 else np.ascontiguousarray(x[:,q]).view(w)
        v=v.astype('f8'); sd=v.std(0); v=(v-v.mean(0))/sd; cor=(v*ref[:,None]).mean(0)
        for j in np.nonzero(np.isfinite(cor)&(abs(cor)>.94)&(sd>(1e-3 if kind=='f' else 3)))[0]:
            a=s-d.B+(4*int(q[j]) if step==4 else 4*int(q[j//2])+2*(j%2)); y=x[:,q[j]].view(w) if step==4 else np.ascontiguousarray(x[:,q]).view(w)[:,j]
            hit.append((abs(cor[j]),kind,a,y.astype('f8')))
hit.sort(key=lambda h:-h[0]); print(len(hit)); print('ref',' '.join('%.3g'%v for v in get(0x8370AC30)[W][::2]))
for c,k,a,y in hit[:45]: print('%.3f %s%X '%(c,k,a),' '.join('%.4g'%v for v in y[::3]))

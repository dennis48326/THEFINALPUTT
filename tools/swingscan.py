"""Records the game's memory through swings at 30 and 60 fps and compares how fast every number moves.
usage: swingscan.py <pid> <from s> <to s> <step s> [repeats]   times count from the forward push; practice tee, golfer standing"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import sys,time,ctypes as C,numpy as np,pickle
a0=sys.argv; sys.argv=[a0[0],a0[1]]
import dtscan as d, speedscan_regions as r
np.seterr(all='ignore'); t0_,t1_,st=map(float,a0[2:5]); rep=int(a0[5]) if len(a0)>5 else 2; pad=ROOT+r'\tw14\logs\pad.txt'
def put(b=0,y=0):
    for _ in range(50):
        try:
            with open(pad,'w') as f: f.write('%x 0 %d 0 0 0 0'%(b,y)); return
        except OSError: time.sleep(.001)
R=r.regions(d); N=int((t1_-t0_)/st)+1; bufs=[[np.zeros(n//4,'>u4') for _,n in R] for _ in range(N)]
def run(f):
    d.rate(f); time.sleep(1); put(0x1000); time.sleep(.3); put(); time.sleep(3.5); put(0,-32767); t=time.perf_counter(); push=t+.9; T=[]; fwd=0; i=0
    while i<N:
        now=time.perf_counter()
        if not fwd and now>=push: put(0,32767); fwd=time.perf_counter()
        if now>=push+t0_+i*st:
            for (s,n),b in zip(R,bufs[i]): g=C.c_size_t(); d.k.ReadProcessMemory(d.h,C.c_void_p(s),b.ctypes.data_as(C.c_void_p),n,C.byref(g))
            T.append((now+time.perf_counter())/2-push); i+=1
        else: time.sleep(.0005)
    time.sleep(.3); put(); out={}
    for c,(s,n) in enumerate(R):
        ch=np.zeros(n//4,'i4')
        for i in range(N-1): ch+=bufs[i][c]!=bufs[i+1][c]
        q=np.nonzero(ch>=5)[0]
        if not len(q): continue
        x=np.array([bufs[i][c][q].view('>f4') for i in range(N)]).astype('f4'); ok=np.isfinite(x).all(0)&(abs(x).max(0)<1e5)&(np.ptp(x,0)>1e-3)
        xi=np.array([bufs[i][c][q].view(">i4") for i in range(N)]); oi=(abs(xi.astype("f8")).max(0)<5000)&(np.ptp(xi,0)>4)
        for j in np.nonzero(oi)[0]: out[-(s-d.B+4*int(q[j]))]=xi[:,j].astype("f4")
        for j in np.nonzero(ok)[0]: out[s-d.B+4*int(q[j])]=x[:,j]
    time.sleep(13); return np.array(T),out
L=[]
for i in range(rep):
    for f in ((30,60) if i%2==0 else (60,30)): L.append((f,)+run(f)); print(f,len(L[-1][2]),'numbers',flush=True)
d.rate(30); pickle.dump(L,open(ROOT+r'\tw14\logs\swing.pickle','wb'))

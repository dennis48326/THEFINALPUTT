"""Finds clocks in the float arguments of every game function during a downswing (tw14_cover build, practice tee).
usage: floats.py run | floats.py show"""
import sys,time,os,numpy as np,collections
from cover import put,snap,D
B=D+'floats_done.bin'
if sys.argv[1]=='run':
    if os.path.exists(B): os.remove(B)
    snap('zz'); put(0x1000); time.sleep(.3); put(); time.sleep(3); put(0,-32767); t=time.perf_counter()
    while time.perf_counter()<t+1.1: time.sleep(.001)
    put(0,32767); time.sleep(.1); snap('rec'); time.sleep(float(sys.argv[2]) if len(sys.argv)>2 else .24); snap('recend'); time.sleep(1); put()
else:
    raw=open(B,'rb').read(); S=32+4*(1+192*4); O=[]
    for i in range(0,len(raw)//S*S,S):
        n=raw[i:i+32].split(b'\0')[0].decode().replace('__imp__',''); f=np.frombuffer(raw,'<f4',1+192*4,i+32); c=int(f[0]); r=f[1:1+4*c].reshape(-1,4)
        fr=r[:,0].astype(int)
        for col in (1,2,3):
            for j in range(4):
                q=[(k,r[np.nonzero(fr==k)[0][j],col]) for k in np.unique(fr) if (fr==k).sum()>j]
                if len(q)<7: continue
                k=np.array([a for a,_ in q][1:-1]); v=np.array([b for _,b in q][1:-1],'f8')
                if not np.isfinite(v).all() or np.ptp(v)==0: continue
                d=np.diff(v)/np.diff(k); m=np.median(d)
                if abs(m)>1e-4 and abs(m)<50 and (abs(d-m)<abs(m)*.04).mean()>.85: O.append((n,col,j,m,v[0],v[-1])); break
    print(len(O)); 
    for o in sorted(O): print('%s f%d call%d step %.5f  %.4g..%.4g'%o)

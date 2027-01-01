"""Looks for frame times in the running game's global data at 30 and at 60 frames per second.
usage: dtscan.py <pid>   Prints words that hold about 1/30 at 30 and 1/60 at 60 (they follow the rate), and the ones that stay."""
import ctypes as C, sys, time, struct, numpy as np
k=C.WinDLL('kernel32'); k.OpenProcess.restype=C.c_void_p; h=C.c_void_p(k.OpenProcess(0x38,False,int(sys.argv[1]))); B=0x100000000
def rb(a,n):
    b=C.create_string_buffer(n); g=C.c_size_t(); ok=k.ReadProcessMemory(h,C.c_void_p(B+a),b,n,C.byref(g)); return b.raw if ok else None
def rd(a): return struct.unpack('>I',rb(a,4))[0]
def rate(f):
    g=rd(0x8364AAC0); o=rd(g+8); d=rd(o+16) if rd(o+188) else rd(o+12); v=struct.pack('>I',2 if f==30 else 1); n=C.c_size_t()
    for a in (o+3552,d+14000): assert rd(a) in (1,2); k.WriteProcessMemory(h,C.c_void_p(B+a),v,4,C.byref(n))
LO,HI=0x82000000,0x83800000
def snap():
    P=[]
    for a in range(LO,HI,0x10000): P.append(rb(a,0x10000) or b'\0'*0x10000)
    return np.frombuffer(b''.join(P),'>f4').astype('f8'), np.frombuffer(b''.join(P),'>u4').astype('i8')
def many(f,n=8):
    rate(f); time.sleep(1.5); s=[]
    for _ in range(n): s.append(snap()); time.sleep(.11)
    return np.array([x[0] for x in s]),np.array([x[1] for x in s])
if __name__=='__main__':
    np.seterr(all='ignore')
    a,ai=many(30); b,bi=many(60); rate(30)
    ma,mb=np.median(a,0),np.median(b,0)
    for name,x,y in (('seconds',1/30,1/60),('ms',33.33,16.67),('per second',30,60),('one per frame of 60',2,1)):
        ok=(abs(ma/x-1)<.15)&(abs(mb/y-1)<.15); print(name,[hex(LO+4*i) for i in np.nonzero(ok)[0][:60]])
    va,vb=np.median(ai,0),np.median(bi,0)
    print('int ms',[hex(LO+4*i) for i in np.nonzero((va>=32)&(va<=35)&(vb>=15)&(vb<=18))[0][:60]])
    print('int 2 then 1',[hex(LO+4*i) for i in np.nonzero((ai==2).all(0)&(bi==1).all(0))[0][:60]])
    for name,x in (('stays 1/30',1/30),('stays 1/60',1/60)):
        ok=(abs(a/x-1)<.0001).all(0)&(abs(b/x-1)<.0001).all(0); print(name,[hex(LO+4*i) for i in np.nonzero(ok)[0][:80]])
    # counters: how much they grow per second at each rate

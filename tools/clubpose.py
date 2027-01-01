"""Samples chosen floats every 4 ms through one swing at 30 and at 60. usage: clubpose.py <pid> [addr hex ...]  (default: the club's matrix)"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import sys,time,struct,ctypes as C,numpy as np
a0=sys.argv; sys.argv=a0[:2]
import dtscan as d
pad=ROOT+r'\tw14\logs\pad.txt'; AD=[int(x,16) for x in a0[2:]] or [0x8370AC30,0x8370AC20,0x8370AC14]
def put(b=0,y=0):
    for _ in range(50):
        try:
            with open(pad,'w') as f: f.write('%x 0 %d 0 0 0 0'%(b,y)); return
        except OSError: time.sleep(.001)
def rd(a):
    b=C.create_string_buffer(4); g=C.c_size_t(); d.k.ReadProcessMemory(d.h,C.c_void_p(d.B+a),b,4,C.byref(g)); return b.raw
OUT={}
for f in (30,60):
    d.rate(f); time.sleep(1); put(0x1000); time.sleep(.3); put(); time.sleep(3.5); put(0,-32767); time.sleep(.9); t0=time.perf_counter(); put(0,32767); S=[]
    while time.perf_counter()-t0<1.6: S.append((time.perf_counter()-t0,[struct.unpack('>f',rd(a))[0] for a in AD],struct.unpack('>I',rd(0x83696328))[0])); time.sleep(.004)
    put(); OUT[f]=S; time.sleep(14)
d.rate(30)
for f in OUT:
    last=None; print(f)
    n0=OUT[f][0][2]
    for t,v,n in OUT[f]:
        if v!=last and t<(.75 if f==30 else .55): print('  %.3f f%d '%(t,n-n0),' '.join('%8.4f'%x for x in v))
        last=v

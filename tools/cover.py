"""Which game functions run in which part of a swing. Needs the tw14_cover build (TW14_EXE), practice tee, golfer standing.
usage: cover.py run | cover.py show <phase> [other phases that must be quiet ...]   phases: idle back hold down follow"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import sys,time,os,re
D=ROOT+'\\tw14\\logs\\'
def put(b=0,y=0):
    for _ in range(50):
        try:
            with open(D+'pad.txt','w') as f: f.write('%x 0 %d 0 0 0 0'%(b,y)); return
        except OSError: time.sleep(.001)
def snap(l):
    for _ in range(50):
        try:
            with open(D+'cover_at.txt','w') as f: f.write(l); return
        except OSError: time.sleep(.001)
P=[('idle','a0','a1'),('back','b0','b1'),('hold','c0','c1'),('down','d0','d1'),('follow','e0','e1')]
def load(l): return {x.split()[0].replace('__imp__',''):int(x.split()[1]) for x in open(D+'cover_%s.txt'%l)}
if __name__!="__main__": pass
elif sys.argv[1]=="run":
    snap('zz'); put(0x1000); time.sleep(.3); put(); time.sleep(3); snap('a0'); time.sleep(.5); snap('a1'); time.sleep(.3)
    put(0,-32767); t=time.perf_counter(); fwd=t+1.3
    for at,l in ((t+.2,'b0'),(t+.6,'b1'),(t+1.0,'c0'),(t+1.25,'c1'),(fwd,None),(fwd+.12,'d0'),(fwd+.34,'d1'),(fwd+.6,'e0'),(fwd+1,'e1')):
        while time.perf_counter()<at: time.sleep(.001)
        if l: snap(l)
        else: put(0,32767)
    time.sleep(.5); put(); time.sleep(1)
else:
    T={}
    for n,a,b in P:
        A,B=load(a),load(b); T[n]={k:B[k]-A.get(k,0) for k in B}
    # turns: how often the main frame function ran
    F={n:max(1,T[n].get('sub_8339CF98',0)) for n in T}; print('frames',F)
    want=sys.argv[2]; quiet=sys.argv[3:]
    r=[k for k in T[want] if T[want][k] and all(not T[q].get(k,0) for q in quiet)]
    print(len(r)); 
    for k in sorted(r): print(k,' '.join('%s %.2f'%(n,T[n].get(k,0)/F[n]) for n in T))

"""Compares the phases recorded by cover.py run: calls per frame. usage: cover_diff.py"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
D=ROOT+'/tw14/logs/cover_%s.txt'
L=lambda l:{x.split()[0].replace('__imp__',''):int(x.split()[1]) for x in open(D%l)}
T={}
for n in 'abcde':
    A,B=L(n+'0'),L(n+'1'); T[n]={k:B[k]-A.get(k,0) for k in B}
F={n:T[n]['sub_8339CF98'] for n in T}; print('frames',F)
R=lambda n,k:T[n].get(k,0)/F[n]
def show(t,f):
    o=[(k,v) for k in T['e'] for v in [[R(n,k) for n in 'abcde']] if f(v)]
    print(t,len(o))
    for k,v in sorted(o): print(' ',k,' '.join('%.2f'%x for x in v))
print('order: idle back hold down follow')
show('only down/follow',lambda v:v[3]>.5 and max(v[:3])<.05)
show('up in down',lambda v:v[3]>1.8*max(v[:3])+.3 and max(v[:3])>=.05)
show('quiet in down, not in hold',lambda v:v[2]>=.4 and v[3]<.5*v[2])
show('only down/follow, any',lambda v:v[3]>0 and max(v[:3])<.05)
show('up a little in down',lambda v:v[3]>v[2]*1.15+.12 and v[3]>v[1]*1.05 and v[2]<12)

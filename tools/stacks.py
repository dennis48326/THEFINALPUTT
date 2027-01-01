"""Names the functions in tw14\\logs\\stacks.txt (tw14_cover build). usage: stacks.py [lines]"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
def _symbolizer():  # LLVM's, from Visual Studio
    import glob
    return (sorted(glob.glob(r'C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\x64\bin\llvm-symbolizer.exe')) or ['llvm-symbolizer.exe'])[-1]
import subprocess,re,sys
LP=_symbolizer(); EXE=ROOT+r'\tw14_cover\out\build\win-amd64\RelWithDebInfo\tw14.exe'
L=open(ROOT+r'\tw14\logs\stacks.txt').read().splitlines()[:int(sys.argv[1]) if len(sys.argv)>1 else 60]
A=sorted({x for l in L for x in re.findall(r'tw14.exe\+(0x[0-9a-f]+)',l)})
o=subprocess.run([LP,'--obj='+EXE,'--relative-address','--functions=linkage','--no-inlines'],input='\n'.join(A),capture_output=True,text=True).stdout
N={a:b.splitlines()[0].replace('__imp__','').replace('sub_','') for a,b in zip(A,o.split('\n\n'))}
for l in L:
    if ':' not in l: continue
    h,t=l.split(':',1); s=[]
    for x in re.findall(r'tw14.exe\+(0x[0-9a-f]+)',t):
        if not s or s[-1]!=N[x]: s.append(N[x])
    print(h,'|',' '.join(x for x in s if len(x)<20))

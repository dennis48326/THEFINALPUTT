"""The stacks of every thread of a running copy, for hangs. usage: live_stacks.py <process id> [frames]"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
def _symbolizer():  # LLVM's, from Visual Studio
    import glob
    return (sorted(glob.glob(r'C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\x64\bin\llvm-symbolizer.exe')) or ['llvm-symbolizer.exe'])[-1]
import ctypes as C, ctypes.wintypes as W, subprocess, sys, re
LP=_symbolizer()
EXE=ROOT+r'\tw14\out\build\win-amd64\RelWithDebInfo\tw14.exe'
pid=int(sys.argv[1]); most=int(sys.argv[2]) if len(sys.argv)>2 else 40
k=C.WinDLL('kernel32',use_last_error=True); d=C.WinDLL('dbghelp',use_last_error=True); u=C.c_uint64
for f in ('OpenProcess','OpenThread','CreateToolhelp32Snapshot'): getattr(k,f).restype=C.c_void_p
class TE(C.Structure): _fields_=[('n',W.DWORD),('u',W.DWORD),('tid',W.DWORD),('pid',W.DWORD),('a',W.LONG),('b',W.LONG),('c',W.DWORD)]
class ME(C.Structure): _fields_=[('n',W.DWORD),('i',W.DWORD),('p',W.DWORD),('g',W.DWORD),('q',W.DWORD),('base',C.c_void_p),('size',W.DWORD),('h',C.c_void_p),('name',C.c_wchar*256),('path',C.c_wchar*260)]
class AD(C.Structure): _fields_=[('off',u),('seg',C.c_ushort),('mode',C.c_int)]
class SF(C.Structure): _fields_=[('pc',AD),('ret',AD),('fr',AD),('sp',AD),('bs',AD),('ft',C.c_void_p),('p',u*4),('far',W.BOOL),('virt',W.BOOL),('r',u*3),('kd',C.c_byte*512)]
h=C.c_void_p(k.OpenProcess(0x1F0FFF,0,pid))
def snap(flag,T,first,nxt):
    s=C.c_void_p(k.CreateToolhelp32Snapshot(flag,pid)); e=T(); e.n=C.sizeof(T); ok=first(s,C.byref(e))
    while ok: yield e; ok=nxt(s,C.byref(e))
    k.CloseHandle(s)
mods=[(e.base,e.size,e.name) for e in snap(8,ME,k.Module32FirstW,k.Module32NextW)]
d.SymInitialize(h,None,True)
for f in ('SymFunctionTableAccess64','SymGetModuleBase64'): getattr(d,f).argtypes=[C.c_void_p,u]; getattr(d,f).restype=u
d.StackWalk64.argtypes=[W.DWORD,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p]
out=[]
for t in [e.tid for e in snap(4,TE,k.Thread32First,k.Thread32Next) if e.pid==pid]:
    th=C.c_void_p(k.OpenThread(0x1FFFFF,0,t)); raw=C.create_string_buffer(1232+16); at=(C.addressof(raw)+15)&~15
    C.c_uint32.from_address(at+0x30).value=0x10000B
    k.SuspendThread(th); fr=[]
    if k.GetThreadContext(th,C.c_void_p(at)):
        R=lambda o:u.from_address(at+o).value
        s=SF(); s.pc.off=R(0xF8); s.fr.off=R(0xA0); s.sp.off=R(0x98); s.pc.mode=s.fr.mode=s.sp.mode=3
        while len(fr)<most and d.StackWalk64(0x8664,h,th,C.byref(s),C.c_void_p(at),None,d.SymFunctionTableAccess64,d.SymGetModuleBase64,None) and s.pc.off: fr.append(s.pc.off)
    k.ResumeThread(th); out.append((t,fr))
def place(a):
    for b,n,m in mods:
        if b<=a<b+n: return m,a-b
    return '?',a
A=sorted({place(a)[1] for t,f in out for a in f if place(a)[0]=='tw14.exe'})
o=subprocess.run([LP,'--obj='+EXE,'--relative-address','--functions=linkage','--no-inlines'],input='\n'.join(map(hex,A)),capture_output=True,text=True).stdout
N={a:b.splitlines()[0].replace('__imp__','') for a,b in zip(A,o.split('\n\n'))}
for t,f in out:
    if any(place(a)[0]=='tw14.exe' for a in f): print(t,' < '.join(N.get(place(a)[1]) if place(a)[0]=='tw14.exe' else '%s+%x'%place(a) for a in f),'\n')

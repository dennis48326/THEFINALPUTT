"""Starts the game with the memory range at 0x100000000 already taken, so that the SDK maps the game's memory at
0x200000000, as Windows causes in about 1 start of 70. Watches it for a minute, then stops it.
usage: otherbase.py <run name>   (log in tw14/logs/<run name>)"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import ctypes as C, ctypes.wintypes as W, os, sys, time, glob
k = C.WinDLL('kernel32', use_last_error=True)
class SI(C.Structure): _fields_ = [('cb', W.DWORD)] + [(f'p{i}', C.c_void_p) for i in range(3)] + [(f'd{i}', W.DWORD) for i in range(8)] + [('w', W.WORD), ('c', W.WORD)] + [(f'q{i}', C.c_void_p) for i in range(4)]
class PI(C.Structure): _fields_ = [('proc', W.HANDLE), ('thread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]
root = ROOT+r'\tw14'; out = rf'{root}\logs\{sys.argv[1]}'; os.makedirs(out, exist_ok=True)
exe = rf'{root}\out\build\win-amd64\RelWithDebInfo\tw14.exe'
cmd = C.create_unicode_buffer(f'"{exe}" --app.log_root={out} --app.user_root={root}\\userdata --log.level=debug')
si = SI(); si.cb = C.sizeof(si); pi = PI()
if not k.CreateProcessW(exe, cmd, None, None, False, 4, None, os.path.dirname(exe), C.byref(si), C.byref(pi)): raise C.WinError(C.get_last_error())
k.VirtualAllocEx.restype = C.c_void_p; k.VirtualAllocEx.argtypes = [W.HANDLE, C.c_void_p, C.c_size_t, W.DWORD, W.DWORD]
print('range taken:', bool(k.VirtualAllocEx(pi.proc, 0x180000000, 0x10000, 0x2000, 1)))
k.ResumeThread(pi.thread)
ended = k.WaitForSingleObject(pi.proc, 60000) == 0
code = W.DWORD(); k.GetExitCodeProcess(pi.proc, C.byref(code))
print(f'ended by itself, code {code.value:08X}' if ended else 'still running after 60 s')
if not ended: k.TerminateProcess(pi.proc, 0)
for l in open(max(glob.glob(out + r'\*.log'), key=os.path.getmtime), encoding='utf-8', errors='replace'):
    if 'virtual base' in l or 'exception:' in l or 'fault address' in l: print(l.strip()[:170])

"""Finds the ball's position in the running game: snapshots of its memory before and during a shot.
usage: ballfind.py <pid> <base hex> <file to write the addresses to>
Run it while the golfer stands at the ball; it makes the swing itself through game.ps1."""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import ctypes as C, ctypes.wintypes as W, sys, time, subprocess, numpy as np
k = C.WinDLL('kernel32', use_last_error=True); k.OpenProcess.restype = C.c_void_p
class MBI(C.Structure): _fields_ = [('b', C.c_ulonglong), ('ab', C.c_ulonglong), ('ap', W.DWORD), ('pi', W.WORD), ('sz', C.c_ulonglong), ('st', W.DWORD), ('pr', W.DWORD), ('ty', W.DWORD)]
h = C.c_void_p(k.OpenProcess(0x410, False, int(sys.argv[1]))); base = int(sys.argv[2], 16)
def regions():
    a = base; m = MBI(); out = []
    while a < base + 0xA0000000 and k.VirtualQueryEx(h, C.c_void_p(a), C.byref(m), C.sizeof(m)):
        if m.st == 0x1000 and m.pr & 0xFF in (2, 4, 8, 0x20, 0x40) and not m.pr & 0x100: out.append((m.b, m.sz))
        a = m.b + m.sz
    return out
R = regions(); print('MB', sum(s for _, s in R) >> 20)
def snap():
    out = []
    for b, s in R:
        buf = np.zeros(s // 4, '>f4'); got = C.c_size_t()
        k.ReadProcessMemory(h, C.c_void_p(b), buf.ctypes.data_as(C.c_void_p), C.c_size_t(s), C.byref(got)); out.append(buf)
    return out
g = ['powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ROOT+r'\tools\game.ps1', 'do']
s0 = snap(); p = subprocess.Popen(g + 'stick:0/-1/0/0:0.9 stick:0/1/0/0:0.4'.split()); p.wait(); t = time.time(); S = []
for w in (1.0, 2.2, 3.4):
    time.sleep(max(0, t + w - time.time())); a = time.time() - t; S.append((a, snap())); print('snapshot %.2f to %.2f' % (a, time.time() - t))
f = open(sys.argv[3], 'w'); n = 0
with np.errstate(all='ignore'):
    for i, (b, s) in enumerate(R):
        q = [x[i].astype('f4') for x in [s0] + [y[1] for y in S]]; m = len(q[0]) - 3
        if m < 1: continue
        ok = np.ones(m, bool); D = []
        for j in range(3): ok &= np.isfinite(q[0][j:m + j]) & (abs(q[0][j:m + j]) < 1e5)
        for x in q[1:]:
            d = [x[j:m + j] - q[0][j:m + j] for j in range(3)]; r = np.hypot(d[0], d[2]); D.append((r, d)); ok &= np.isfinite(r) & (r > 20) & (r < 1500) & (abs(d[1]) < 400) & (d[1] > .3)
        ok &= (D[1][0] > 1.3 * D[0][0]) & (D[2][0] > 1.1 * D[1][0])
        c = (D[0][1][0] * D[2][1][0] + D[0][1][2] * D[2][1][2]) / (D[0][0] * D[2][0]); ok &= c > .97
        for o in np.nonzero(ok)[0][:4000]:
            f.write('%08X %s\n' % (b - base + 4 * o, ' '.join('(%.2f %.2f %.2f)' % tuple(x[o:o + 3]) for x in q))); n += 1
print('candidates', n)

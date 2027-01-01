"""Plays the same swings again and again on the practice tee and measures the ball's flight against the clock.
usage: shots.py <pid> <out.csv> <stick back s>[,<s>...] <times each> [30,60]   (golfer standing, before "address")
A swing is <seconds back>[/<sideways -1..1>[/<seconds the forward push takes>]].
Pushes the stick back that long, then forward 0.4 s. Prints per shot: time from the forward push to the ball leaving, speed over
the first half second, flight time to the highest point, its height, distance at 1, 2, 3 s and at rest, time until rest.
With rates given, each swing is played at each rate in turn: the tool writes the present interval (what sub_83189228 does)."""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import ctypes as C, sys, time, struct, os, math
k = C.WinDLL('kernel32'); k.OpenProcess.restype = C.c_void_p; C.WinDLL('winmm').timeBeginPeriod(1)
h = C.c_void_p(k.OpenProcess(0x38, False, int(sys.argv[1]))); A = C.c_void_p(0x100000000 + 0x8370A178); pad = ROOT+r'\tw14\logs\pad.txt'
buf = C.create_string_buffer(12); got = C.c_size_t()
def pos(): k.ReadProcessMemory(h, A, buf, 12, C.byref(got)); return struct.unpack('>3f', buf.raw)
def put(b=0, y=0, x=0):
    for _ in range(50):
        try:
            with open(pad, 'w') as f: f.write('%x %d %d 0 0 0 0' % (b, x, y))
            return
        except OSError: time.sleep(.001)
def press(b, t, w): put(b); time.sleep(t); put(); time.sleep(w)
def rd(a): b = C.create_string_buffer(4); k.ReadProcessMemory(h, C.c_void_p(0x100000000 + a), b, 4, C.byref(got)); return struct.unpack('>I', b.raw)[0]
def rate(f):
    g = rd(0x8364AAC0); o = rd(g + 8); d = rd(o + 16) if rd(o + 188) else rd(o + 12); v = struct.pack('>I', 2 if f == 30 else 1)
    for a in (o + 3552, d + 14000):
        assert rd(a) in (1, 2), hex(a); assert k.WriteProcessMemory(h, C.c_void_p(0x100000000 + a), v, 4, C.byref(got))
rates = [int(x) for x in sys.argv[5].split(',')] if len(sys.argv) > 5 else [0]
out = open(sys.argv[2], 'w'); out.write('shot,back,t,x,y,z\n'); n = 0
print('fps shot back  leave  speed  apex_t apex_h   d1    d2    d3    rest  rest_t  dir0    dir   back_at_tee  swing')
for i in range(int(sys.argv[4])):
    for back, fps in [(b, f) for b in sys.argv[3].split(',') for f in (rates if i % 2 == 0 else rates[::-1])]:
        if fps: rate(fps)
        q = [float(v) for v in back.split('/')] + [0, 0]; name = back; back, side, slow = q[:3]
        press(0x1000, .3, 3.5); n += 1; p0 = pos(); put(y=-32767); time.sleep(back); t0 = time.perf_counter()
        while slow and (u := (time.perf_counter() - t0) / slow) < 1: put(y=int(-32767 + 65534 * u), x=int(32767 * side * u)); time.sleep(.004)
        put(y=32767, x=int(32767 * side)); off = False; L = []; last = p0
        while (t := time.perf_counter() - t0) < 15:
            if not off and t > .4 + slow: put(); off = True
            p = pos()
            if p != last: L.append((t, p)); last = p; out.write('%d,%.2f,%.4f,%.3f,%.3f,%.3f\n' % (n, back, t, *p))
            time.sleep(.001)
        d = lambda p: math.hypot(p[0] - p0[0], p[2] - p0[2])
        # the shot ends when the view goes back to the tee
        F = []; ret = 0
        for t, p in L:
            if F and d(p) < .5 * d(F[-1][1]): ret = t; break
            if d(p) > .3: F.append((t, p))
        if len(F) < 10: print('%3d %3d  %.2f  no shot' % (fps, n, back)); continue
        s = F[0][0]; ang = lambda p: math.degrees(math.atan2(p[2] - p0[2], p[0] - p0[0])); at = lambda w: min(F, key=lambda f: abs(f[0] - s - w)); a = max(F, key=lambda f: f[1][1]); e = F[-1]
        v = d(at(.5)[1]) / (at(.5)[0] - s)
        print('%3d %3d  %.2f  %.3f  %5.1f  %5.2f  %5.1f  %5.1f %5.1f %5.1f  %6.1f  %5.2f  %6.2f %6.2f  %5.2f  %s' % (fps, n, back, s, v, a[0] - s, a[1][1] - p0[1], d(at(1)[1]), d(at(2)[1]), d(at(3)[1]), d(e[1]), e[0] - s, ang(at(.5)[1]), ang(e[1]), ret - s if ret else 0, name), flush=True)

"""Films shots at 30 and 60 fps and puts frames of the same moment under each other.
usage: film.py <pid> <out.png> <back s> <from s> <to s> <step s> [30,60 | 60 ...]   0 = the forward push. Golfer standing."""
import sys,time,ctypes as C,numpy as np
from ctypes import wintypes as W
from PIL import Image,ImageDraw
a=sys.argv; sys.argv=a[:2]
import dtscan as d
from clubpad import put
u=C.windll.user32; g=C.windll.gdi32; u.SetProcessDPIAware(); H=[]
for n,r in (('PrintWindow',W.BOOL),('GetWindowDC',W.HDC)): getattr(u,n).restype=r
u.GetWindowDC.argtypes=[W.HWND]; u.PrintWindow.argtypes=[W.HWND,W.HDC,C.c_uint]; g.CreateCompatibleDC.restype=W.HDC; g.CreateCompatibleDC.argtypes=[W.HDC]; g.CreateCompatibleBitmap.restype=W.HBITMAP; g.CreateCompatibleBitmap.argtypes=[W.HDC,C.c_int,C.c_int]; g.SelectObject.argtypes=[W.HDC,W.HGDIOBJ]; g.GetDIBits.argtypes=[W.HDC,W.HBITMAP,C.c_uint,C.c_uint,C.c_void_p,C.c_void_p,C.c_uint]; g.DeleteObject.argtypes=[W.HGDIOBJ]; g.DeleteDC.argtypes=[W.HDC]; u.ReleaseDC.argtypes=[W.HWND,W.HDC]
def cb(h,_):
    p=W.DWORD(); u.GetWindowThreadProcessId(h,C.byref(p))
    if p.value==int(a[1]) and u.IsWindowVisible(h): H.append(h)
    return True
u.EnumWindows(C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)(cb),0); h=H[0]; r=W.RECT(); u.GetWindowRect(h,C.byref(r)); w,hh=r.right-r.left,r.bottom-r.top
dc=u.GetWindowDC(h); m=g.CreateCompatibleDC(dc); b=g.CreateCompatibleBitmap(dc,w,hh); g.SelectObject(m,b)
def grab():
    u.PrintWindow(h,m,2); bi=(C.c_uint32*10)(40,w,(-hh)&0xffffffff,1|32<<16,0,0,0,0,0,0); q=C.create_string_buffer(w*hh*4); g.GetDIBits(m,b,0,hh,q,bi,0)
    return Image.frombuffer('RGB',(w,hh),q,'raw','BGRX',0,1).resize((320,180))
back,t0,t1,st=map(float,a[3:7]); N=int(round((t1-t0)/st))+1; fs=[int(x) for x in (a[7] if len(a)>7 else '30,60').split(',')]; S=[]
for f in fs:
    d.rate(f); time.sleep(1); put(0x1000); time.sleep(.3); put(); time.sleep(3.5); put(0,-32767); t=time.perf_counter(); push=t+back; fwd=0; row=[]; i=0
    while i<N:
        now=time.perf_counter()
        if not fwd and now>=push: put(0,32767); fwd=now
        if fwd and now>=push+.5: put()
        if now>=push+t0+i*st: row.append((now-push,grab())); i+=1
        else: time.sleep(.001)
    put(); S.append(row); time.sleep(max(4,14-t1))
d.rate(30); c=6; R=(N+c-1)//c; o=Image.new('RGB',(320*c,190*R*len(fs)))
for k,row in enumerate(S):
    for i,(t,im) in enumerate(row):
        y=190*((i//c)*len(fs)+k); ImageDraw.Draw(im).text((4,2),'%d  %.2f'%(fs[k],t),fill='yellow'); o.paste(im,(320*(i%c),y))
o.save(a[2])

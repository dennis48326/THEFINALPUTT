"""Takes n pictures of the game, some seconds apart, on one sheet. usage: still.py <pid> <out.png> <n> <seconds>"""
import sys,time,ctypes as C
from ctypes import wintypes as W
from PIL import Image,ImageDraw
a=sys.argv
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
n,st=int(a[3]),float(a[4]); t=time.perf_counter(); o=Image.new('RGB',(320*6,180*((n+5)//6)))
for i in range(n):
    time.sleep(max(0,t+i*st-time.perf_counter())); im=grab(); ImageDraw.Draw(im).text((4,2),'%.0f s'%(i*st),fill='yellow'); o.paste(im,(320*(i%6),180*(i//6)))
o.save(a[2])

# Sends keyboard messages to the running game's window. usage: keys.py <pid> <step>...
# steps: <VK in hex>:<seconds held>, wait:<seconds>; e.g. 53:0.8 57:0.3 is S then W
import ctypes,sys,time
from ctypes import wintypes as w
pid=int(sys.argv[1]); u=ctypes.windll.user32; found=[]
@ctypes.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
def each(h,_):
    p=w.DWORD(); u.GetWindowThreadProcessId(h,ctypes.byref(p))
    if p.value==pid and u.IsWindowVisible(h): found.append(h)
    return True
u.EnumWindows(each,0)
for s in sys.argv[2:]:
    k,t=s.split(':')
    if k=='wait': time.sleep(float(t)); continue
    v=int(k,16); sc=u.MapVirtualKeyW(v,0)<<16
    u.PostMessageW(w.HWND(found[0]),0x100,v,1|sc); time.sleep(float(t)); u.PostMessageW(w.HWND(found[0]),0x101,v,w.LPARAM(0xC0000001|sc))

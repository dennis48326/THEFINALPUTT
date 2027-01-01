import ctypes as C
class M(C.Structure): _fields_=[('b',C.c_uint64),('ab',C.c_uint64),('ap',C.c_uint32),('p',C.c_uint16),('s',C.c_uint64),('st',C.c_uint32),('pr',C.c_uint32),('t',C.c_uint32)]
def regions(d):
    """Written guest memory in 2 MB pieces, without the second view of the program's data."""
    k,h,B=d.k,d.h,d.B; k.VirtualQueryEx.restype=C.c_size_t; k.VirtualQueryEx.argtypes=[C.c_void_p,C.c_uint64,C.POINTER(M),C.c_size_t]; R=[];a=B; m=M()
    while a<B+0x90000000 and k.VirtualQueryEx(h,a,C.byref(m),C.sizeof(m)):
        if m.st==0x1000 and m.pr&0xE6 and not m.pr&0x100:
            s=max(m.b,a)
            while s<m.b+m.s: n=min(0x200000,m.b+m.s-s); R.append((s,n)); s+=n
        a=m.b+m.s
    return R

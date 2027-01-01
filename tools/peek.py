"""Read guest memory of the running game. usage: peek.py <pid> <guest address hex> [words]"""
import ctypes, struct, sys
k = ctypes.WinDLL('kernel32', use_last_error=True); k.OpenProcess.restype = ctypes.c_void_p
h = k.OpenProcess(0x10, False, int(sys.argv[1])); a = int(sys.argv[2], 16); n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
b = ctypes.create_string_buffer(4 * n); got = ctypes.c_size_t()
ok = k.ReadProcessMemory(ctypes.c_void_p(h), ctypes.c_void_p(0x100000000 + a), b, 4 * n, ctypes.byref(got))
print('failed %d' % ctypes.get_last_error() if not ok else ' '.join('%08X' % w for w in struct.unpack('>%dI' % n, b.raw)))

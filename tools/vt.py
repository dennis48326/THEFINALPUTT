ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import sys,struct
sys.path.insert(0,ROOT+r'\tools'); import asm
D=open(asm.L+r'\image.bin','rb').read()
w=lambda a:struct.unpack('>I',D[a-0x82000000:a-0x82000000+4])[0]
a=int(sys.argv[1],16)
if sys.argv[2:]==['obj']: a=w(a); print('vt %X'%a)
print(['%d:%08X'%(i,w(a+4*i)) for i in range(int(sys.argv[2]) if sys.argv[2:] and sys.argv[2]!='obj' else 14)])

"""Text in the game's program image that matches a pattern, with addresses and the functions that use it. usage: strs.py <regex> [most]"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import re,sys,pickle
D=open(ROOT+r'\tw14\logs\image.bin','rb').read(); R=pickle.load(open(ROOT+r'\tw14\logs\refs.pickle','rb')); p=re.compile(sys.argv[1].encode(),re.I); n=0
for m in re.finditer(rb'[\x20-\x7e]{5,}',D):
    if p.search(m[0]):
        a=m.start()+0x82000000; f=sorted({x[0] for x in R.get(a,[])}); print('%X %s %s'%(a,m[0][:70].decode(),' '.join(f[:5]))); n+=1
        if n>=int(sys.argv[2] if len(sys.argv)>2 else 120): break

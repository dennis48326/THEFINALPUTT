"""Functions whose code uses any address in a range. usage: near.py <lo hex> <hi hex>"""
ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import pickle,sys
R=pickle.load(open(ROOT+r'\tw14\logs\refs.pickle','rb')); lo,hi=(int(x,16) for x in sys.argv[1:3])
for a in sorted(R):
    if lo<=a<hi: print('%X'%a,' '.join(sorted({f for f,_ in R[a]})))

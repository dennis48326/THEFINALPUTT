"""Two runs side by side: compare.py <out.png> <picture,picture,..> <run a> <run b> [<run a> <run b> ...] (in tw14/logs)"""
import sys
from PIL import Image
o,n,*r=sys.argv[1:]; n=n.split(','); w,h=800,450; rows=[(r[i],r[i+1],x) for i in range(0,len(r),2) for x in n]
s=Image.new('RGB',(2*w,h*len(rows)))
for y,(a,b,x) in enumerate(rows):
    for c,d in enumerate((a,b)):
        try: s.paste(Image.open(f'{d}/{x}.png').convert('RGB').resize((w,h)),(w*c,h*y))
        except FileNotFoundError: pass
s.save(o)

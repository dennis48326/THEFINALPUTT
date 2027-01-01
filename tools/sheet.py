"""Put pictures of a run side by side: sheet.py <log folder> <out name> <name>..."""
import sys
from PIL import Image
d,o,*n=sys.argv[1:]; ims=[Image.open(f'{d}/{x}.png').convert('RGB') for x in n]
w,h=800,450; c=2 if len(ims)>1 else 1; s=Image.new('RGB',(w*c,h*((len(ims)+c-1)//c)))
for i,m in enumerate(ims): s.paste(m.resize((w,h)),(w*(i%c),h*(i//c)))
s.save(f'{d}/{o}.png')

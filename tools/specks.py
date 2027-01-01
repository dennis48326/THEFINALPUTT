"""Wrong-coloured single pixels in full-size pictures at double resolution, by their place in each 2x2 group.
Real detail is spread evenly over the four places; the scaling fault sits in the first one.
specks.py <picture>...   prints how many pictures have it, and the excess per picture."""
import sys
import numpy as np
from PIL import Image, ImageFilter
excess = []
for f in sys.argv[1:]:
    m = Image.open(f).convert('RGB')
    x = np.asarray(m).astype(int); y = np.asarray(m.filter(ImageFilter.MedianFilter(3))).astype(int); d = x - y
    q = (abs(d).max(2) > 70) & (np.ptp(x, 2) > 110) & (np.ptp(d, 2) > 60)
    a, b, c, e = (int(q[j::2, i::2].sum()) for j in (0, 1) for i in (0, 1))
    excess.append(a - (b + c + e) // 3)
print(f'{sum(e > 60 for e in excess)} of {len(excess)} pictures with specks; excess', excess)

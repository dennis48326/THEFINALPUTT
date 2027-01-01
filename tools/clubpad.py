ROOT = __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))  # the folder above tools
import time
def put(b=0,y=0):
    """The test pad's buttons and left stick, up and down."""
    for _ in range(50):
        try:
            with open(ROOT+r'\tw14\logs\pad.txt','w') as f: f.write('%x 0 %d 0 0 0 0'%(b,y)); return
        except OSError: time.sleep(.001)

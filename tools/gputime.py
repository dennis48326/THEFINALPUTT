"""Frame rate and GPU milliseconds per 10 s of course play (over 2500 draws a frame): gputime.py <csv>"""
import csv,sys
b=[];t=0
def show():
    if len(b)<60: return
    f=sorted(x[0] for x in b); g=sorted(x[1] for x in b); n=len(b)
    print('%5ds %5.1f fps  99%% %5.1f ms | gpu median %5.2f  95%% %5.2f ms | draws %d passes %d'%(t/1e6,n/sum(f)*1e6,f[int(n*.99)]/1e3,g[n//2]/1e3,g[int(n*.95)]/1e3,sum(x[2] for x in b)/n,sum(x[3] for x in b)/n))
for r in csv.DictReader(open(sys.argv[1])):
    try: f=int(r['frame_time_us'])
    except (TypeError,ValueError): continue
    t+=f
    if int(r['draw_calls'] or 0)<2500: continue
    b.append((f,int(r['gpu_busy_us'] or 0),int(r['draw_calls']),int(r['render_passes_begun'] or 0)))
    if sum(x[0] for x in b)>=10e6: show(); b=[]
show()

"""Frame rate per 20 s of a perf.counters_csv file: frames.py <csv>"""
import csv,sys
t=0; b=[]; out=[]
rows=list(csv.DictReader(open(sys.argv[1])))
for r in rows:
    try: f=int(r['frame_time_us'])
    except (TypeError,ValueError): continue
    t+=f; b.append((f,int(r['draw_calls'] or 0),int(r['gpu_wait_us'] or 0),int(r['pipelines_created_on_gpu_thread'] or 0)))
    if sum(x[0] for x in b)>=20e6: out.append((t,b)); b=[]
for t,b in out:
    f=sorted(x[0] for x in b)
    print('%5ds  %5.1f fps  median %5.1f ms  99%% %5.1f ms  worst %6.1f ms  over 40 ms: %3d  draws %5d'%(t/1e6,len(f)/(sum(f)/1e6),f[len(f)//2]/1e3,f[int(len(f)*.99)]/1e3,f[-1]/1e3,sum(x>40000 for x in f),sum(x[1] for x in b)/len(b)))

import csv, numpy as np, pathlib,sys
vs=['base','grad','reuse','simd','warm','gradreusewarm']
def report():
 a={}
 for r in csv.DictReader(open('timings.csv')):
  v=r['variant'];key=tuple(int(r[k]) for k in ['round','model','power','mode'])
  a.setdefault(v,{})[key]=np.array([float(r[k]) for k in ['full_ns','power_ns']])
 for v in vs[1:]:
  if v not in a: continue
  keys=sorted(set(a[v])&set(a['base']))
  ratio=np.array([a[v][k]/a['base'][k] for k in keys]);keys=np.array(keys);print(v,len(keys))
  for m in [-1,0,1,2,3,4]:
   z=keys[:,1]==m if m>=0 else keys[:,1]<4
   if not z.any():continue
   d=100*(1-ratio[z]);print(m,'saving',np.round(np.median(d,0),2),'win %',np.round((d>0).mean(0)*100,1))
  if len(keys)==300:
   z=keys[:,1]<4;r=ratio[z].reshape(10,24,2);rng=np.random.default_rng(817)
   print('round bootstrap interval',np.round(np.percentile([np.median(100*(1-r[rng.integers(0,10,10)]),axis=(0,1)) for j in range(2000)],[2.5,97.5],axis=0),2))
   for q in range(3):print('quality',q,np.round(np.median(100*(1-ratio[z&(keys[:,3]==q)]),axis=0),2))
if __name__=='__main__':report()

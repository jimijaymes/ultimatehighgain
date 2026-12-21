import numpy as np,csv
readers=[open(p+'/noise.bin','rb') for p in ['old','prod']]
limits=[np.loadtxt(p+'/limits',dtype=int) for p in ['old','prod']]
rows=[]
for i in range(60):
 id,rate,full,old=limits[0][i]
 assert list(limits[1][i,:3])==[id,rate,full]
 a,b=[np.fromfile(f,count=rate//2) for f in readers]
 assert len(a)==len(b)==rate//2
 d=b-a
 def power(x):return np.sum(x*x)
 def db(r):return 10*np.log10(r) if r else -np.inf
 rows.append([id,rate,full,db(power(d)/power(a)),max(abs(d)),old,limits[1][i,3],power(d),power(a)])
with open('results.csv','w') as f:
 w=csv.writer(f);w.writerow('case,rate,full,null_dB,peak_delta,old_limits,new_limits,error_energy,signal_energy'.split(','));w.writerows(rows)
for full in [0,1]:
 for rate in [44100,48000,96000,0]:
  x=np.array([r for r in rows if r[2]==full and (not rate or r[1]==rate)])
  print(full,rate,'worst',x[x[:,3].argmax(),:5],'pooled',db(sum(x[:,7])/sum(x[:,8])),'limits',x[:,5:7].sum(0))

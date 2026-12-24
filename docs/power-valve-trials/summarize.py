import numpy as np, csv,pathlib
vs=['base','grad','reuse','simd','warm','gradreusewarm','tight','warmtight','gradreuse']
def data(v):return np.fromfile(v).reshape(-1,2048)
x=data('base/out.bin');ref=data('strict.bin')
with open('accuracy.csv','w') as out:
 print('variant,model,power,mode,sr,factor,stress,calls_per_internal_sample,exhausted,max_miss_V,last_subsample_max_primary_V,last_subsample_max_screen_V,peak,worst_calls_per_host_sample,rel_rms_vs_base,rel_rms_vs_tight_power,peak_delta_vs_base',file=out)
 for v in vs+['strict']:
  y=data(v+'/out.bin' if v!='strict' else 'strict.bin')
  a=np.loadtxt(v+'/test.csv' if v!='strict' else 'strict.csv',delimiter=',')
  assert len(a)==len(y)==90 and np.isfinite(y).all()
  for i,row in enumerate(a):
   err=lambda t:np.linalg.norm(y[i]-t[i])/np.linalg.norm(t[i])
   print(v,*map(int,row[:6]),*row[8:],err(x),err(ref),max(abs(y[i]-x[i])),sep=',',file=out)
  print(v,'exhaust',a[:,9].sum(),'peak miss',a[:,10].max(),'max error dB',20*np.log10(max(1e-30,max(np.linalg.norm(y-x,axis=1)/np.linalg.norm(x,axis=1)))))
with open('evaluations.csv','w') as out:
 print('variant,model,power,mode,sr,factor,stress,primary_evaluations,tube_evaluations',file=out)
 for v in ['base','grad']:
  a=np.loadtxt(v+'-count/count.csv',delimiter=',');assert len(a)==90
  for row in a:print(v,*map(int,row[:6]),*map(int,row[-2:]),sep=',',file=out)
  for j in [0,1]:
   z=(a[:,0]<4)&(a[:,5]==j);print(v,j,a[z,-2:].sum(0))

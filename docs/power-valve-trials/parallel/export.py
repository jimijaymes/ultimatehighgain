import numpy as np
def data(v):return np.loadtxt(v+'/w.csv',delimiter=','),np.fromfile(v+'/w.bin').reshape(-1,1024)
a,x=data('base')
with open('wider.csv','w') as f:
 print('variant,model,power,quality,sr,factor,stress,calls_per_internal_sample,exhaustions,max_miss_volts,last_substep_primary_max,last_substep_screen_max,peak,max_calls_per_frame,relative_rms,peak_error',file=f)
 for v in ['base','grad','outer']:
  b,y=data(v)
  for row,r,s in zip(b,x,y):print(v,*map(int,row[:6]),*row[8:],np.linalg.norm(r-s)/max(1e-15,np.linalg.norm(r)),max(abs(r-s)),sep=',',file=f)

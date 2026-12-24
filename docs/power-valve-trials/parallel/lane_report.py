import numpy as np
x=np.loadtxt('push.csv',delimiter=',');print('pair median ns',np.median(x[:,1:],axis=0),'ratio',np.median(x[:,2]/x[:,1]))
for v in ['grad/stereo','tri/lanes','trigrad/lanes']:
 a=np.loadtxt(v+'.csv',delimiter=',');print(v)
 for n in [64,128,256]:
  z=a[a[:,0]==n,2:]
  if len(z)!=80:continue
  print(n,'med us',np.median(z[:,:2],0).round(1),'p95',np.percentile(z[:,:2],95,axis=0).round(1),'speedup %',round(100*(1-np.median(z[:,1])/np.median(z[:,0])),1),'cpu %',round(100*(np.median(z[:,3])/np.median(z[:,2])-1),1),'miss',np.sum(z[:,:2]>n/48000*1e6,axis=0))

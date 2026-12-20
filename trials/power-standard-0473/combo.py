import numpy as np
a=np.loadtxt('combined/combo.log')
x=np.fromfile('combined/combo.bin').reshape(-1,128)
assert len(a)==len(x)==8064
for r in [48000,96000]:
 for i in [-1,*range(7)]:
  mask=(a[:,2]==r)&((a[:,0]<6) if i==-1 else (a[:,0]==i))
  y=a[mask].reshape(-1,4,12);v=x[mask].reshape(-1,4,128)
  t=y[:,:,5]
  print(r,i,'CPU%',np.round(100*np.median(t/t[:,0:1]-1,axis=0),2),'p95%',np.round((np.percentile(t,95,axis=0)/np.percentile(t[:,0],95)-1)*100,1),'peak delta seed %.3g'%abs(v[:,0]-v[:,1]).max(),'failures by variant',y[:,:,8:].sum(axis=(0,2)).astype(int))
print('grid, feedback, screen, primary',a[:,8:].sum(axis=0))

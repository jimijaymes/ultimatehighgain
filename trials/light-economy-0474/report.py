import numpy as np
a=np.loadtxt('log').reshape(2,7,2,96,4,9)
y=np.fromfile('raw').reshape(2,7,2,96,4,128).transpose(0,1,2,4,3,5).reshape(2,7,2,4,-1)
for q in range(2):
 for path in range(2):
  t=a[q,:,path,:,:,5];w=y[q,:,path]
  print(q,path,'median paired %',np.round(100*np.median(t/t[:,:,:1]-1,axis=(0,1)),2),'p95 %',np.round(100*(np.percentile(t,95,axis=(0,1))/np.percentile(t[:,:,0],95)-1),2))
  d=w-w[:,:1]
  def norm(x):return np.linalg.norm(x,axis=-1)
  print('relative error dB worst case',np.round(20*np.log10(np.maximum(1e-14,norm(d)/norm(w[:,:1]))).max(0),2),'peak',abs(d).max(axis=(0,2)))
  z=norm(w[:,:,6272:8192]);print('worst driven RMS change dB',abs(20*np.log10(z/z[:,:1])).max(0))

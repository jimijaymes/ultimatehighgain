import numpy as np
a=np.loadtxt("detail.log").reshape(10,2,80,6,5)
y=np.fromfile("detail.bin").reshape(10,2,80,6,128).transpose(0,1,3,2,4).reshape(10,2,6,-1)
def db(x):return 20*np.log10(np.maximum(1e-14,x))
def rms(x):return np.mean(x*x,axis=-1)**.5
for i in range(10):
 for full in [0,1]:
  x=y[i,full];ref=x[[0,0,0,0,0,4]]
  c=a[i,full,:,:,4]
  cpu=np.median((c/c[:,[0,0,0,0,0,4]]-1)*100,axis=0)
  low=x[:,2176:4096];driven=x[:,6272:8192]
  h=abs(np.fft.rfft(driven))
  thd=100*rms(h[:,80:441:40])*np.sqrt(10)/np.maximum(h[:,40],1e-12)
  def delta(v):return db(rms(v))-db(rms(v[[0,0,0,0,0,4]]))
  print(i,full,'CPU%',cpu.round(1),'low',delta(low).round(2),'driven',delta(driven).round(2),'THD',thd.round(2),'null',np.round(db(rms(x-ref))-db(rms(ref)),1))
print('peak',np.max(abs(y)),'max standard/max diff',np.max(abs(y[:,:,0]-y[:,:,4])), 'max detailed diff',np.max(abs(y[:,:,3]-y[:,:,5])))

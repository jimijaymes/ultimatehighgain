import numpy as np
a=np.loadtxt("std.log");w=np.fromfile("std.bin").reshape(-1,128)
assert len(a)==len(w)
def db(z): return 20*np.log10(np.maximum(1e-14,z))
def rms(w):return np.mean(w*w,axis=-1)**.5
for full in [0,1]:
 for rate in [48000,96000]:
  if full and rate==96000:continue
  print(full,rate)
  for id in range(7):
   mask=(a[:,0]==id)&(a[:,1]==full)&(a[:,2]==rate)
   x=a[mask].reshape(-1,4,9);y=w[mask].reshape(-1,4,128).transpose(1,0,2).reshape(4,-1)
   r=rate//48000
   def win(i,j):return y[:,r*i:r*j]
   tone=win(6272,8192)
   h=abs(np.fft.rfft(tone)/tone.shape[1])*2
   thd=100*np.sqrt(np.sum(h[:,80:441:40]**2,axis=1))/np.maximum(1e-12,h[:,40])
   level=db(rms(tone))
   print(id,'CPU',np.round(100*np.median(x[:,:,5]/x[:,0:1,5]-1,axis=0)[1:],1),'level',np.round((level-level[0])[1:],2),'THD',np.round(thd,2),'tail',np.round(db(rms(win(9216,10240))),1),'grid',x[:,2,6].sum(),'max',round(abs(y).max(),2))
  z=a[(a[:,0]<6)&(a[:,1]==full)&(a[:,2]==rate)].reshape(-1,4,9)
  print('CPU %',100*np.median(z[:,:,5]/z[:,0:1,5]-1,axis=0),'fails',z[:,:,8].sum())

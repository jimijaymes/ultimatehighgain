import numpy as np
y=np.fromfile('out.bin').reshape(-1,4,24576)
assert np.isfinite(y).all()
z=y[:,:,12288:]
rms=lambda x:np.mean(x*x,axis=-1)**.5
db=lambda x:20*np.log10(np.maximum(1e-12,x))
err=db(rms(z[:,:3]-z[:,3:])/rms(z[:,3:]))
level=abs(db(rms(z[:,:3])/rms(z[:,3:])))
f=abs(np.fft.rfft(z,axis=-1)[:,:,96:961:96])
thd=100*np.linalg.norm(f[:,:,1:],axis=-1)/np.maximum(1e-12,f[:,:,0])
a=np.loadtxt('cpu.csv',delimiter=',').reshape(-1,4,9)
print('median ns, p95 block medians',np.median(a[:,:,3:5],axis=0),'exhaust',a[:,:,6].sum(axis=0),'peaks',abs(y).max(axis=(0,2)))
print('win',np.sum(err<err[:,0:1],axis=0), 'median err',np.median(err,axis=0),'level',np.median(level,axis=0))
print('THD error pp',np.median(abs(thd[:24,:3]-thd[:24,3:]),axis=0))
for i in range(0,len(y),6):
 print(i//6,'residual',np.median(err[i:i+6],axis=0).round(2),'ns',np.median(a[i:i+6,:,3],axis=0).astype(int))
 print(err[i:i+6].round(1).T)
 if i<24:print(thd[i:i+6].round(2).T)
np.savetxt('results.csv',np.c_[a[:,0,:2],err,level,np.where(a[:,0,:1]<4,thd,np.nan)],delimiter=',',fmt='%.6g',header='signal,power,nullEco,nullKnee,nullPair,levelEco,levelKnee,levelPair,thdEco,thdKnee,thdPair,thdStandard')

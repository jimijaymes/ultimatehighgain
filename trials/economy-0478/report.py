import numpy as np
names='old lin pair light0 light1 std max'.split()
a=np.array([np.loadtxt(p+'.csv',delimiter=',') for p in names])
y=np.stack([np.fromfile(p+'.bin').reshape(42,-1)[:,12288:] for p in names])
assert y.shape==(7,42,12288) and np.isfinite(y).all()
rms=lambda x:np.mean(x*x,axis=-1)**.5
def err(ref):return 20*np.log10(np.maximum(1.e-15,rms(y-ref)/rms(ref)))
e=err(y[5])
for m in [np.arange(42)%6>=0,np.arange(42)%6<3,np.arange(42)%6>=3]:
 print('ns',a[:,m,2].mean(1).round(),'calls',(a[:,m,4].mean(1)/24576).round(2))
print('exhaust',a[:,:,5].sum(1),'median',np.median(e,1),'worst',np.max(e,1),'vs Max',np.median(err(y[6]),1))
print('noise',np.median(e[:,30:36],1),'light win',sum(e[4]<e[3]),'pair win',sum(e[2]<e[0]))
print('vs old',np.median(err(y[0]),1))
print('light worst',a[3,e[3].argmax()],a[4,e[4].argmax()])
np.savetxt('null.csv',np.c_[a[0,:,:2],e.T],delimiter=',',header='signal,power,'+','.join(names),fmt='%.6g')

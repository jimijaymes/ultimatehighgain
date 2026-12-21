import numpy as np
a=np.loadtxt('cpu.csv',delimiter=',').reshape(7,6,4,9)
for b in [a,a[:,:3],a[:,3:],a[5:6],a[3:4]]:
 c=b[:,:,:,3].sum(axis=(0,1))
 print('costs',c.round(),(c/c[0]).round(3),'pair/std',round(c[2]/c[3],3))

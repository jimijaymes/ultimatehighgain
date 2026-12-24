import numpy as np
a=np.loadtxt('pairfull.csv',delimiter=',')
x=a[a[:,0]==0];y=a[a[:,0]==1];print('max checksum diff',abs(x[:,-1]-y[:,-1]).max())
for m in [0,1,3]:
 z=x[:,2]==m
 print(m,np.median(x[z,5:7],axis=0),np.median(y[z,5:7],axis=0),np.median(y[z,6]/x[z,6]))

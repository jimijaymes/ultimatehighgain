import numpy as np,sys
def read(d):
 a=np.loadtxt(d+'/log');y=np.fromfile(d+'/raw').reshape(-1,128)
 assert len(a)==len(y)
 i=np.lexsort((a[:,4],a[:,1],a[:,2],a[:,3],a[:,0]))
 return a[i],y[i]
def stats(a,y,b,z):
 assert np.array_equal(a[:,1:5],b[:,1:5])
 def norm(x):return np.linalg.norm(x.reshape(-1,6144),axis=1)
 err=20*np.log10(np.maximum(1e-15,norm(z-y)/np.maximum(norm(y),1e-15)))
 print('cpu%,p95%',round(100*np.median(b[:,5]/a[:,5]-1),2),round(100*(np.percentile(b[:,5],95)/np.percentile(a[:,5],95)-1),2),'err dB pooled/worst',round(20*np.log10(max(1e-15,np.linalg.norm(z-y)/np.linalg.norm(y))),2),round(max(err),2),'peak %.4g'%abs(z-y).max(),'limits',a[47::48,6].sum(),b[47::48,6].sum())
if len(sys.argv)==1:
 a,y=read('old');b,z=read('fine')
 for q in range(4):
  for f in range(2):
   m=(a[:,0]==q)&(a[:,3]==f);print(q,f,end=' ');stats(a[m],y[m],b[m],z[m])
 assert np.array_equal(y[a[:,0]==3],z[b[:,0]==3])
else:
 a,y=read('lite')
 for f in range(2):
  for v in [1,3,5,7]:
   m=(a[:,0]==0)&(a[:,3]==f);n=(a[:,0]==v)&(a[:,3]==f);print(v,f,end=' ');stats(a[m],y[m],a[n],y[n])

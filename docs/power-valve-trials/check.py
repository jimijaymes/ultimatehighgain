import numpy as np,sys,pathlib
def load(n):
 a=np.loadtxt(n+'.csv',delimiter=',');y=np.fromfile(n+'.bin' if n=='strict' else n.replace('/test','/out')+'.bin').reshape(-1,2048);return a,y
a,x=load('base/test');_,ref=load('strict')
for v in sys.argv[1:]:
 b,y=load(v+'/test');assert np.array_equal(b[:,:6],a[:,:6])
 print(v, 'equal',np.array_equal(y,x),'exhaustions',b[:,9].sum(),'max outer/primary/screen',b[:,10:13].max(0), 'worst calls',b[:,14].max())
 for m in [-1,0,1,2,3,4]:
  z=a[:,0]==m if m>=0 else a[:,0]<4
  db=lambda w:round(20*np.log10(max(np.max(np.linalg.norm((y-w)[z],axis=1)/np.linalg.norm(w[z],axis=1)),1e-20)),2)
  print(m,'speedup% full/pa',np.round(np.median(100*(1-b[z,6:8]/a[z,6:8]),0),1),'calls',round(b[z,8].mean(),3),'err vs base/strict',db(x),db(ref))

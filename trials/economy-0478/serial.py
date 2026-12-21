import subprocess,numpy as np
x=np.fromfile('in.bin').reshape(7,-1)
runs=[('base/b',0,'old'),('linear/b',0,'lin'),('./b',0,'pair'),('./b',1,'light0'),('light/b',1,'light1'),('./b',2,'std'),('./b',3,'max')]
for j in range(7):
 for b,m,n in runs[j:]+runs[:j]:
  r=subprocess.run([b,str(m)],input=x[j].tobytes(),capture_output=True,check=True)
  assert r.stdout==np.fromfile(n+'.bin').reshape(7,-1)[j].tobytes()
  with open(n+'.csv','w' if j==0 else 'a') as f:
   for row in r.stderr.decode().splitlines(): print(str(j)+row[1:],file=f)

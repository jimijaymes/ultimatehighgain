import numpy as np
from scipy.optimize import least_squares,brentq
# Explicit nominal currents, and approximate graph reads (lower weights).
# p,g,s,Ip mA,Is mA,relative weight,source. Is=None -> plate only, Is=-1 -> total.
P={
'EL84':[(250,-7.3,250,48,5.5,3,'Mullard nominal'),(250,-6.4,210,36,3.9,1,'Mullard nominal'),(250,-8.4,250,36,4.1,1,'Mullard nominal'),(250,-8.97,250,31,3.5,1,'Mullard nominal'),(300,-10.4,300,36,4,1,'Mullard nominal'),(250,0,250,140,18,.45,'Philips transfer graph'),(250,0,210,120,15,.3,'Philips transfer graph'),*[(300,g,250,i,None,.35,'Philips plate graph') for g,i in zip([0,-2,-4,-6,-8,-10],[155,125,95,70,45,25])]],
'KT88':[(250,-15,250,140,3,3,'GEC nominal'),(521,-30,300,64,1.7,1,'GEC nominal'),(552,-34,300,60,1.7,1,'GEC nominal'),(436,-52,436,87,-1,1,'GEC nominal'),(328,-35,328,87,-1,1,'GEC nominal'),(553,-75,553,50,-1,1,'GEC nominal'),(453,-59,453,50,-1,1,'GEC nominal'),*[(200,0,s,i,None,.5,'KT88 historical plate graph') for s,i in zip([100,150,200,250,300],[115,190,280,370,450])]],
'KT77':[(390,-31,390,66,-1,1,'GEC nominal'),(594,-56,594,47,-1,1,'GEC nominal'),(493,-43,493,57,-1,1,'GEC nominal'),(391,-31,391,70,-1,1,'GEC nominal'),*[(400,g,300,i,None,.65,'GEC Fig 3 approx') for g,i in zip([0,-5,-10,-15,-20,-25],[320,235,170,105,65,30])]]
}
prior={'EL84':([.0037016627364518,.00087841041133323,.051623626870223,.0054696628621158,.98337373959901,7.4775043409693,0.],1.5),
'KT88':([.0018433208576126,.0071275372159687,.12288878260838,.028826049463065,.98214503698933,.07,0.],1.5),
'KT77':([.0027515795109815,.0017466460251166,.1037399754373,.0038545319724905,.93175804946452,.16996467484291,0.],1.5)}
anchor={'EL84':(250,-7.3,250,48,5.5,11.3,38000),'KT88':(250,-15,250,140,3,11.5,12000),'KT77':(250,None,250,110,10,10.5,23000)}
def calc(q,exp,p,g,s,beam):
 k,da,ds,soft,a,n,offset,curv=q
 w=soft*s;u=w*np.logaddexp(0,(g+da*p+ds*s+offset+curv*(s-250)**2/250)/w)
 ik=k*u**exp*1000
 a=a*p*p/(p*p+(n*s)**2) if beam else min(1,a*(2/np.pi*np.arctan2(p,s))**(1/n))
 return np.array([ik*a,ik*(1-a)])
def residual(q,exp,name,regularize=True):
 beam=name!='EL84';e=[]
 for p,g,s,ip,isc,w,src in P[name]:
  y=calc(q,exp,p,g,s,beam)
  if isc==-1:e.append(w*(sum(y)/ip-1))
  elif isc is None:e.append(w*(y[0]/ip-1))
  else:e.extend(w*(y/np.array([ip,isc])-1)*np.array([1,.65]))
 p,g,s,ip,isc,gm,rp=anchor[name]
 if g is None:
  g=brentq(lambda g:calc(q,exp,p,g,s,beam)[0]-ip,-250,250)
  y=calc(q,exp,p,g,s,beam);e.append(1.5*(y[1]/isc-1))
 gd=(calc(q,exp,p,g+.001,s,beam)[0]-calc(q,exp,p,g-.001,s,beam)[0])/.002
 pd=(calc(q,exp,p+.01,g,s,beam)[0]-calc(q,exp,p-.01,g,s,beam)[0])/.02
 e.extend([gd/gm-1,pd/(1000/rp)-1])
 if regularize:
  e.extend([.08*(q[3]/.012-1),.15*(q[5]/(.17 if beam else 5)-1),.03*q[6],.15*q[7]/.01])
 return np.array(e)
def fit(name):
 beam=name!='EL84';old,olde=prior[name];old=old+[0.]
 lo=[.000005,0,.015,.001,.8,.055 if beam else 2,-12 if beam else -4,-1e-12]
 hi=[.5,.02,.2,.06,1,.6 if beam else 15,12 if beam else 4,1e-12]
 sol=[]
 for exp in [1.25,1.5,1.75,2.0]:
  q=np.array(old);q[0]*=12**(1.5-exp)
  s=least_squares(residual,q,args=(exp,name),bounds=(lo,hi),max_nfev=3000)
  score=np.sqrt(np.mean(residual(s.x,exp,name,False)**2))
  sol.append((score,exp,s.x))
  print(name,exp,score,s.x)
 score,exp,q=min(sol,key=lambda x:x[0])
 # prefer original cheap exponent if within 5% of best objective
 cheap=next(x for x in sol if x[1]==1.5)
 if cheap[0]<score*1.10:score,exp,q=cheap
 print('SELECT',name,exp,','.join('%.13g'%v for v in q),'weighted rms before/after',np.sqrt(np.mean(residual(old,olde,name,False)**2)),score)
 for p,g,s,ip,isc,w,src in P[name]:
  y0=calc(old,olde,p,g,s,beam);y=calc(q,exp,p,g,s,beam)
  print(p,g,s,ip,isc, np.round(y0,2),np.round(y,2),src)
 return exp,q
if __name__=='__main__':
 import json
 out={n:[e,q.tolist()] for n in P for e,q in [fit(n)]}
 with open('power_refine/profiles.json','w') as f:json.dump(out,f)

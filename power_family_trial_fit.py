import numpy as np
from scipy.optimize import least_squares
# p,g,s,Ip(mA),Is(mA), weight. Screen unknown => total current in Ip field, Is=None.
points={
'EL84':[(250,-7.3,250,48,5.5,2),(250,-6.4,210,36,3.9,1),(250,-8.4,250,36,4.1,1),(250,-8.97,250,31,3.5,1),(300,-10.4,300,36,4,1)],
'L6':[(250,-14,250,72,5,2),(200,-11.5,200,52,3.5,1),(300,-12.5,200,48,2.5,1),(350,-18,250,54,2.5,1),(360,-22.5,270,44,2.5,1),(450,-30,350,47.5,1.7,1),(450,-37,400,58,2.8,1)],
'KT88':[(250,-15,250,140,3,2),(521,-30,300,64,1.7,1),(552,-34,300,60,1.7,1),(436,-52,436,87,None,1),(328,-35,328,87,None,1),(553,-75,553,50,None,1),(453,-59,453,50,None,1)],
'KT77':[(250,-15,250,100,10,3),(390,-31,390,66,None,.35),(594,-56,594,47,None,.35),(493,-43,493,57,None,.35),(391,-31,391,70,None,.35)],
}
# source anchor gm mS, rp ohms. Nominal KT88 3mA inherited from existing profile;
# GEC scan ambiguous, JJ lists max 7mA. GEC high-voltage points are cross-checks.
anchor={'EL84':(11.3,38000),'L6':(6,22500),'KT88':(11.5,12000),'KT77':(10.5,23000)}
def calc(q,p,g,s,beam):
 k,da,ds,soft,alpha,shape=q
 w=soft*s;u=w*np.logaddexp(0,(g+da*p+ds*s)/w)
 ik=k*u**1.5*1000
 if beam:a=alpha*p*p/(p*p+(shape*s)**2)
 else:a=min(1,alpha*(2/np.pi*np.arctan2(p,s))**(1/shape))
 return np.array([ik*a,ik*(1-a)])
def fit(name):
 ps=points[name];beam=name!='EL84';gm,rp=anchor[name];p,g,s,_,_,_=ps[0]
 def residual(z):
  e=[]
  for p0,g0,s0,ip,isc,w in ps:
   y=calc(z,p0,g0,s0,beam)
   if isc is None:e.append(w*(sum(y)/ip-1))
   else:e.extend(w*(y/np.array([ip,isc])-1)*np.array([1,.65]))
  gd=(calc(z,p,g+.001,s,beam)[0]-calc(z,p,g-.001,s,beam)[0])/.002
  pd=(calc(z,p+.01,g,s,beam)[0]-calc(z,p-.01,g,s,beam)[0])/.02
  e.extend([gd/gm-1,pd/(1000/rp)-1])
  # Weak regularization of underdetermined screen knee and cutoff width.
  e.extend([.08*(z[3]/.012-1),.10*(z[5]/(.17 if beam else 5)-1)])
  return e
 x0=[.003,.002,.065,.012,.95,.17 if beam else 5]
 lo=[.00005,0,.015,.001,.8,.07 if beam else 2]
 hi=[.1,.015,.2,.05,1 if beam else 1.09,.6 if beam else 15]
 sol=least_squares(residual,x0,bounds=(lo,hi),max_nfev=20000)
 print(name,', '.join(f'{x:.12g}' for x in sol.x), 'beam',beam)
 for pp,gg,ss,ip,isc,w in ps:print(' ',pp,gg,ss,ip,isc,'->',calc(sol.x,pp,gg,ss,beam).round(3))
 return sol.x
if __name__=='__main__':
 for t in points:fit(t)

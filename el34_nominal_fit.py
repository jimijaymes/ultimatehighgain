import numpy as np
from scipy.optimize import least_squares
# Mullard 1964 fixed bias, shared Rg2 drops 2*Ig2*R; single class A 300V cathode R190.
points=[(250,-12.2,250,.1,.015),(300,-18.24,300,.083,.013),(375,-33,375-2*.0047*600,.030,.0047),(400,-36,400-2*.0045*800,.030,.0045)]
def calc(x,p,g,s):
 k,da,ds,w,n,alpha0,exp=x
 u=g+da*p+ds*s;w=w*s
 v=w*np.logaddexp(0,u/w);ik=k*v**1.5
 a=min(1,alpha0*(2/np.pi*np.arctan2(p,s))**(1/n))
 return np.array([ik*a,ik*(1-a)])
def err(x):
 e=[]
 for p,g,s,ip,ig in points:e.extend((calc(x,p,g,s)/np.array([ip,ig])-1))
 g=(calc(x,250,-12.199,250)[0]-calc(x,250,-12.201,250)[0])/.002
 rp=(calc(x,250.001,-12.2,250)[0]-calc(x,249.999,-12.2,250)[0])/.002
 e.extend([g/.011-1,rp/(1/15000)-1])
 # coarse graph values, lower weight, 400mA at 325/0, 280mA at 250/0 and 400mA 400/-8
 for p,g,s,ip in [(250,0,250,.280),(325,0,325,.400),(400,-8,400,.4)]:
  e.append(.3*(calc(x,p,g,s)[0]/ip-1))
 return e
x=least_squares(err,[.002766,.000482,.09577,.01,5,1.006,1.5],bounds=([1e-5,0,.04,.0001,1,.5,1.2],[.05,.01,.2,.15,20,1.2,2.5]),max_nfev=20000)
print(x.x,err(x.x))
for p,g,s,ip,ig in points: print(p,g,s,calc(x.x,p,g,s)*1000)
for p,g,s in [(250,0,250),(325,0,325),(400,-8,400),(0,-12,300),(25,-12,300),(300,-12,300),(900,-80,600),(450,-60,450)]:print(p,g,s,calc(x.x,p,g,s)*1000)

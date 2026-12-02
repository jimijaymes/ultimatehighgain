#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <complex>
using C=std::complex<double>;
double reference(double f,double b,double m,double t,double slope,double ct,double cb,double cm,double src,double load,double midR,double trebleR,bool vox){
 C a[6][7]{};auto stamp=[&](int i,int j,C g,C rhs=0.){if(i>=0){a[i][i]+=g;a[i][6]+=rhs;}if(j>=0){a[j][j]+=g;a[j][6]-=rhs;}if(i>=0&&j>=0){a[i][j]-=g;a[j][i]-=g;}};
 C w(0,6.283185307179586*f);
 stamp(5,-1,1./src,1./src);stamp(0,5,1./slope);stamp(1,5,w*ct);stamp(0,2,w*cb);stamp(0,3,w*cm);
 stamp(2,3,1./(100+1e6*b));stamp(3,-1,1./(100+midR*m));if(vox)stamp(3,-1,1./(100+1e6*(1-b)));
 stamp(1,4,1./(100+trebleR*(1-t)));stamp(4,2,1./(100+trebleR*t));stamp(4,-1,1./load);
 for(int k=0;k<6;++k){int p=k;for(int j=k+1;j<6;++j)if(abs(a[j][k])>abs(a[p][k]))p=j;for(int j=k;j<7;++j)std::swap(a[k][j],a[p][j]);C d=a[k][k];for(int j=k;j<7;++j)a[k][j]/=d;for(int i=0;i<6;++i)if(i!=k){C g=a[i][k];for(int j=k;j<7;++j)a[i][j]-=g*a[k][j];}}
 return abs(a[4][6]);}
int main(){constexpr double fs=96000,pi=3.141592653589793;std::cout<<"model,bass,mid,treble,hz,source,load,measured,reference\n";
for(int model=0;model<13;++model)for(double b:{0.,.25,.5,.75,1.})for(double m:{0.,.5,1.})for(double t:{0.,.25,.5,.75,1.})for(int f:{40,80,150,250,400,500,700,1000,1500,2000,3000,4000,6000,8000,10000,16000}){
 bool ac=model==11,vox=model==12;auto p=uhg::preampSpec(static_cast<uhg::PreampModel>(model<11?model:0));double bass=(model==0||model==1||model==2)?uhg::audioPot(b):b,src=model==2?470000.:600.,midR=model==2?50000.:25000.;
 uhg::ToneStack eq;uhg::AC50EQ acEq;double re=0,im=0;
 if(!vox)for(int i=0;i<9600;++i){double ph=2*pi*f*i/fs,x=sin(ph);double y=ac?acEq.process(x,1/fs,b,t,1,2,0):eq.process(x,1/fs,bass,m,t,p.slope,p.ct,p.cb,p.cm,src,model==2?47000.:0.,midR,model==2?33000.:0.,model==2?10e-9:3e-9);if(i>=4800){re+=y*cos(ph);im+=y*sin(ph);}}
 double ref=vox?reference(f,uhg::audioPot(b),1,t,100000,50e-12,22e-9,22e-9,600,1e6,10000,1e6,true):ac?reference(f,uhg::audioPot(b),1,t,100000,47e-12,22e-9,22e-9,600,1.47e6,10000,1e6,true):reference(f,bass,m,t,p.slope,p.ct,p.cb,p.cm,src,1e6,midR,250000,false);
 std::cout<<model<<','<<b<<','<<m<<','<<t<<','<<f<<','<<src<<",1000000,"<<(vox?-1:2*hypot(re,im)/4800)<<','<<ref<<'\n';
 }
 // Marshall master loading sensitivity, independent AC network.
 for(double load:{100000.,220000.,470000.,1e6})for(double src:{600.,1500.,3000.})for(int f:{80,250,500,1000,2000,4000,8000})std::cout<<13<<",0.5,0.5,0.5,"<<f<<','<<src<<','<<load<<",-1,"<<reference(f,uhg::audioPot(.5),.5,.5,33000,470e-12,22e-9,22e-9,src,load,25000,250000,false)<<'\n';
}

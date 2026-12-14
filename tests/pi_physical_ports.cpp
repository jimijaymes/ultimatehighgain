#include "Amp.h"
#include <array>
#include <complex>
#include <chrono>
#include <iomanip>
#include <iostream>
using namespace uhg;
constexpr double dt=1./48000.,tau=6.283185307179586;
struct Meter{double sum=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,8>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");sum+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int h=1;h<=8;++h)b[h-1]+=x*std::polar(1.,-h*p);}double rms(int n)const{return std::sqrt(std::max(0.,q/n-sum*sum/n/n));}double thd()const{double x=0;for(int i=1;i<8;++i)x+=std::norm(b[i]);return 100*std::sqrt(x)/std::max(1e-18,std::abs(b[0]));}};
struct Port{double grid=0,ig=0,returnI=0,capI=0;};
struct Plate{double p=0,ip=0,g=0,ic=0;};
struct Physical{
 PhaseInverterSpec spec;double supply,bias,threshold,pairs,sourceR;bool nonlinear;
 double inputC=22e-9,referenceC=100e-9,rg=1e6; // provisional common LTP values, not a schematic transcription
 double inCharge[2]{},outCharge[2]{},dc[2]{},cath=0,ref=0;bool ready=false;
 double current(double p,double g,double k){constexpr double K=.0012/(1.125*1.0606601717798212);double u=std::max(0.,1.125+g-k+2.+(p-k-250.)/100.);return K*u*std::sqrt(u)*std::clamp((p-k)/10.,0.,1.);}
 Port input(double signal,double k,double j,int side){
  double gc=1./((side?0.:sourceR)+dt/(side?referenceC:inputC)),gl=1./rg,rhs=gc*(signal-inCharge[side])+gl*j,g=rhs/(gc+gl);
  if(g>k){double lo=k,hi=g;for(int z=0;z<16;++z){double v=(lo+hi)*.5,u=v-k;if((gc+gl)*v+1e-4*u*std::sqrt(u)>rhs)hi=v;else lo=v;}g=(lo+hi)*.5;}
  double u=std::max(0.,g-k);return {g,1e-4*u*std::sqrt(u),gl*(g-j),gc*(signal-inCharge[side]-g)};
 }
 Plate output(double p,double g,double k,double rp,int side,bool coupled){
  double gc=spec.coupling/dt,gl=1./spec.gridLeak,gs=1./(spec.gridStop*pairs);
  double rhs=gc*(p-outCharge[side])+gl*bias,den=gc+gl,v=rhs/den,w=v;
  if(v>threshold){if(nonlinear){double lo=threshold,hi=v;for(int z=0;z<14;++z){double x=(lo+hi)*.5,u=x-threshold,ig=pairs*1e-4*u*std::sqrt(u);if(den*(x+ig/gs)+ig>rhs)hi=x;else lo=x;}v=(lo+hi)*.5;double u=v-threshold;w=v+pairs*1e-4*u*std::sqrt(u)/gs;}else{w=(rhs+gs*threshold)/(den+gs);v=threshold;}}
  return {p,current(p,g,k),v,gc*(p-outCharge[side]-w)};
 }
 Plate solvePlate(double g,double k,double rp,int side,bool loaded){
  if(!loaded){double p=supply-rp*PhaseInverter::current(g,k,supply,rp);return output(p,g,k,rp,side,false);}
  // Physical polarity: a rising plate sources charging current into the power grid network.
  // Plate KCL includes that current, without a second artificial plate source resistor.
  double lo=std::min(0.,outCharge[side]+bias)-supply,hi=std::max(supply,outCharge[side]+threshold)+supply;
  for(int z=0;z<25;++z){double p=(lo+hi)*.5;auto a=output(p,g,k,rp,side,true);if((supply-p)/rp-a.ip-a.ic>0)lo=p;else hi=p;}
  return output((lo+hi)*.5,g,k,rp,side,true);
 }
 struct Sample{double in,g1,g2,p1,p2,k,j,ig1,ig2,ic1,ic2,residual;};
 Sample step(double drive,int mode){
  bool physicalInput=mode==1||mode==4,loaded=mode>=3;
  if(!ready){PhaseInverter pi;double a,b;pi.process(0.,0.,supply,dt,a,b,spec);cath=pi.tailEstimate;ref=pi.gridReference;dc[0]=pi.dc1;dc[1]=pi.dc2;for(int z=0;z<2;++z){inCharge[z]=-ref;outCharge[z]=dc[z]-bias;}ready=true;}
  Port a{},b{};Plate p{},q{};double j=0.,f=0.;
  auto eval=[&](double k){
   if(physicalInput){
    // Junction below bias resistor: current balance includes grid-return current.
    double rt=spec.tail-spec.biasR;j=k*rt/spec.tail;
    for(int z=0;z<4;++z){a=input(drive,k,j,0);b=input(0.,k,j,1);j=(k/spec.biasR+a.returnI+b.returnI)/(1./spec.biasR+1./rt);}
    a=input(drive,k,j,0);b=input(0.,k,j,1);
   }else{j=k*(1.-spec.biasR/spec.tail);a={drive+ref,0.,0.,0.};b={ref,0.,0.,0.};}
   p=solvePlate(a.grid,k,spec.plate1,0,loaded);q=solvePlate(b.grid,k,spec.plate2,1,loaded);
   f=physicalInput?(p.ip+q.ip+a.ig+b.ig)*spec.biasR+j-k:(p.ip+q.ip)*spec.tail-k;
   return f;
  };
  double lo=0.,hi=supply;for(int z=0;z<23;++z){double k=(lo+hi)*.5;if(eval(k)>0)lo=k;else hi=k;}
  cath=(lo+hi)*.5;eval(cath);
  ref+=dt/(.022+dt)*(j-ref);
  if(physicalInput){inCharge[0]+=dt/inputC*a.capI;inCharge[1]+=dt/referenceC*b.capI;}
  if(loaded){outCharge[0]+=dt/spec.coupling*p.ic;outCharge[1]+=dt/spec.coupling*q.ic;}
  double err=std::abs(f)/spec.tail;if(loaded)err=std::max({err,std::abs((supply-p.p)/spec.plate1-p.ip-p.ic),std::abs((supply-q.p)/spec.plate2-q.ip-q.ic)});
  return {physicalInput?a.grid-j:drive,p.g,q.g,p.p,q.p,cath,j,a.ig,b.ig,p.ic,q.ic,err};
 }
};
void run(int m,int mode,double drive,int hz,double rs){
 auto model=PowerModel(m);auto spec=inverterSpec(model);auto q=powerCircuit(model);auto t=data(nativeTube(model)); // fixed rail and bias isolate interaction
 Engine engine;engine.prepare(48000.);engine.controls.linkPower=false;engine.controls.power=model;engine.controls.powerOnly=true;engine.controls.disableFeedback=true;for(int k=0;k<2000;++k)engine.step(0.,true);double supply=engine.piSupplyNode>0.?engine.piSupplyNode:q.B*.84,bias=m==7?0.:engine.bias,threshold=m==7?engine.cathodeV:0.;
 if(m==2||m==3){spec.coupling=47e-9;spec.gridStop=1500.;}
 Physical a{spec,supply,bias,threshold,q.pairs,rs,m==2||m==3};if(m==7)a.inputC=47e-9;
 PhaseInverter old;GridCoupling g1,g2;auto gridSpec=spec;gridSpec.coupling/=q.pairs;gridSpec.gridLeak*=q.pairs;
 double r1=q.pairs/(1./spec.plate1+1./62000.),r2=q.pairs/(1./spec.plate2+1./62000.);
 constexpr int warm=12000,n=4800;std::array<Meter,6> meter{};double peakIg=0.,maxErr=0.,pmin=1e9,pmax=-1e9,gridDC=0;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double phase=tau*hz*k*dt,x=drive*std::sqrt(2.)*sin(phase),pa=0,pb=0,ga=0,gb=0,v=x,ig=0,err=0;
  if(mode==0||mode==2){old.process(x,0.,supply,dt,pa,pb,spec,false);double d1=pa,d2=pb;if(mode==2||m==7){d1=-d1;d2=-d2;}ga=g1.process(d1,bias,dt,gridSpec,threshold,r1,a.nonlinear)-threshold;gb=g2.process(d2,bias,dt,gridSpec,threshold,r2,a.nonlinear)-threshold;pa=old.dc1-pa;pb=old.dc2-pb;}
  else{auto p=a.step(x,mode);v=p.in;pa=p.p1;pb=p.p2;ig=p.ig1;err=p.residual;if(mode==1){double d1=a.dc[0]-pa,d2=a.dc[1]-pb;if(m==7){d1=-d1;d2=-d2;}ga=g1.process(d1,bias,dt,gridSpec,threshold,r1,a.nonlinear)-threshold;gb=g2.process(d2,bias,dt,gridSpec,threshold,r2,a.nonlinear)-threshold;}else{ga=p.g1-threshold;gb=p.g2-threshold;}}
  if(k<warm)continue;double values[]={v,pa,pb,ga,gb,ga-gb};for(int z=0;z<6;++z)meter[z].add(values[z],phase);peakIg=std::max(peakIg,ig);maxErr=std::max(maxErr,err);pmin=std::min({pmin,pa,pb});pmax=std::max({pmax,pa,pb});gridDC+=(ga+gb)*.5;
 }
 std::cout<<"piports,"<<m<<','<<mode<<','<<hz<<','<<drive<<','<<rs<<','<<supply<<','<<bias-threshold;for(auto &v:meter)std::cout<<','<<v.rms(n)<<','<<v.hi-v.lo<<','<<v.thd();std::cout<<','<<gridDC/n<<','<<peakIg<<','<<maxErr<<','<<pmin<<','<<pmax<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char**argv){int m=std::stoi(argv[1]);std::cout<<std::setprecision(12);for(int mode:{0,1,2,3,4})for(double v:{.1,.5,1.,2.,4.,8.,16.,24.})run(m,mode,v,1000,50000.);for(int mode:{1,4})for(double rs:{25000.,100000.})for(double v:{2.,16.})run(m,mode,v,1000,rs);}

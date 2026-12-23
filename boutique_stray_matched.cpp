#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <complex>
#include <iostream>
#include <iomanip>
#include <memory>
using namespace uhg;
constexpr int rate=96000;
constexpr double tau=6.283185307179586;
struct Result{double fund,thd,plate,screen,pi,cath,ip,is,pp,maxFlux;bool finite;};
Result run(Controls c,double drive,double f){
 auto e=std::make_unique<Engine>();c.powerOnly=true;c.benchDirect=true;e->controls=c;e->prepare(rate);
 const int wait=rate*2,n=rate/5;
 for(int k=0;k<wait;++k)e->step(0.,true);
 for(int k=0;k<rate/2;++k)e->step(drive*sin(tau*f*k/rate),true);
 std::complex<double> h[8]{};double p=0,s=0,pi=0,ca=0,ip=0,is=0,pmin=1e9,pmax=-1e9,flux=0;bool finite=true;
 for(int k=0;k<n;++k){const double a=tau*f*k/rate;double y=e->step(drive*sin(a),true);for(int j=1;j<8;++j)h[j]+=std::polar(1.,-j*a)*y;
  p+=e->supply;s+=e->screen;pi+=e->piSupplyNode;ca+=e->cathodeV;ip+=e->measuredPlate1+e->measuredPlate2;is+=e->measuredScreen;pmin=std::min(pmin,e->supply);pmax=std::max(pmax,e->supply);flux=std::max(flux,std::abs(e->flux));finite&=std::isfinite(y)&&std::isfinite(e->supply)&&e->supply>0&&e->screen>0;
 }
 double harm=0;for(int j=2;j<8;++j)harm+=std::norm(h[j]);
 return {2.*std::abs(h[1])/n,100.*sqrt(harm)/std::max(std::abs(h[1]),1e-30),p/n,s/n,pi/n,ca/n,1000*ip/n,1000*is/n,pmax-pmin,flux,finite};
}
int main(){
 std::cout<<std::setprecision(12)<<"rectifier,variant,hz,condition,drive_volts,fundamental_peak,thd_pct,plate_v,screen_v,pi_v,cathode_v,total_plate_mA,total_screen_mA,plate_pp,flux_peak,finite\n";
 for(bool valve:{false,true}){
  Controls c;c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=4;c.reactiveLoad=ReactiveLoad::I;c.tubeRect=valve;c.supplyPeak=325.*sqrt(2.);c.supplyTrial=2;c.transformerTrial=true;
  auto config=[&](int id){auto t=c;t.boutiqueReferenceTrial=id==2;if(id==1){t.ironProfileOverride=4;t.ironLeakageH=.012;t.ironParasitics=true;}return t;};
  auto emit=[&](int id,double f,const char* cond,double drive,Result r){std::cout<<(valve?"GZ34":"SS")<<','<<id<<','<<f<<','<<cond<<','<<drive<<','<<r.fund<<','<<r.thd<<','<<r.plate<<','<<r.screen<<','<<r.pi<<','<<r.cath<<','<<r.ip<<','<<r.is<<','<<r.pp<<','<<r.maxFlux<<','<<r.finite<<std::endl;};
  for(int id:{0,1,2})emit(id,80,"idle",0.,run(config(id),0.,80.));
  for(double f:{80.,1000.}){
   double drive=2.;auto ref=run(config(0),drive,f);emit(0,f,"matched",drive,ref);
   for(int id:{1,2}){
    double lo=0.,hi=drive*2.;Result r{};
    for(int i=0;i<9;++i){double mid=(lo+hi)*.5;r=run(config(id),mid,f);if(r.fund<ref.fund)lo=mid;else hi=mid;}
    double dv=(lo+hi)*.5;r=run(config(id),dv,f);emit(id,f,"matched",dv,r);
   }
  }
 }
}

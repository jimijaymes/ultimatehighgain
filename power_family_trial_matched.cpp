#include "Amp.h"
#include <iostream>
#include <iomanip>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
struct Result{double fundamental,thd,h2,h3,h5,screen;};
Result measure(PowerModel m,Tube tube,double drive){
 Engine e;auto& c=e.controls;c.linkPower=false;c.power=m;c.autoTube=false;c.tube=tube;c.powerOnly=true;c.reactiveLoad=ReactiveLoad::I;c.gain=.65;c.master=.4;c.preamp=PreampModel::BritishGold;e.prepare(fs);
 constexpr int warm=7200,n=2400;for(int i=0;i<warm;++i)e.step(drive*sin(tau*1000*i/fs),true);
 double re[11]{},im[11]{},screen=0.;
 for(int i=0;i<n;++i){double p=tau*1000*i/fs,y=e.step(drive*sin(p),true);screen=std::max(screen,e.measuredScreen);for(int h=1;h<=10;++h){re[h]+=y*cos(h*p);im[h]+=y*sin(h*p);}}
 double h[11]{},hs=0;for(int j=1;j<=10;++j){h[j]=2*hypot(re[j],im[j])/n;if(j>1)hs+=h[j]*h[j];}double f=std::max(h[1],1e-15);
 return {h[1],100*sqrt(hs)/f,100*h[2]/f,100*h[3]/f,100*h[5]/f,screen*1000};
}
int main(){
 std::cout<<std::setprecision(12)<<"model,tube,target,drive,output,THD,H2,H3,H5,screen_peak_mA\n";
 for(auto m:{PowerModel::BritishGold,PowerModel::BritishDiamond30,PowerModel::AmericanWhite,PowerModel::AmericanTight,PowerModel::BritishGold}){
  static int j=0;Tube t=j++==4?Tube::KT77:nativeTube(m);
  for(double target:{.05,.15,.20}){
   double lo=0.,hi=12.;Result r{};double d=0.;for(int k=0;k<18;++k){d=(lo+hi)*.5;r=measure(m,t,d);if(r.fundamental<target)lo=d;else hi=d;}
   std::cout<<int(m)<<','<<int(t)<<','<<target<<','<<d<<','<<r.fundamental<<','<<r.thd<<','<<r.h2<<','<<r.h3<<','<<r.h5<<','<<r.screen<<std::endl;
  }
 }
}

#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <stdexcept>
#include <string>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Spectrum{
 std::array<double,11> re{},im{};double peak=0.,sum=0.;int n=0;
 void add(double y,double a,int hz){
  if(!std::isfinite(y))throw std::runtime_error("Nonfinite signal");
  ++n;peak=std::max(peak,std::abs(y));sum+=y;
  for(int k=1;k<=10&&k*hz<fs/2;++k){re[k]+=y*cos(k*a);im[k]+=y*sin(k*a);}
 }
 double fund()const{return sqrt(2.)*hypot(re[1],im[1])/n;}
 double thd()const{double d=0.;for(int k=2;k<=10;++k)d+=re[k]*re[k]+im[k]*im[k];return 100*sqrt(d)/std::max(1e-30,hypot(re[1],im[1]));}
 double phase()const{return atan2(re[1],im[1])*180./3.141592653589793;}
 double harmonic(int k)const{return 100*hypot(re[k],im[k])/std::max(1e-30,hypot(re[1],im[1]));}
};
void topology(){
#ifndef UHG_GANGED_BASELINE
 using Pot=VelociraptorCircuit::Pot;
 for(bool boost:{false,true})for(bool smooth:{false,true})for(bool bright:{false,true})
 for(auto route:{Velociraptor90sRear::Original,Velociraptor90sRear::FullPot,Velociraptor90sRear::LimitedShunt}){
  VelociraptorControls c{boost,smooth,VelociraptorVoicing::Nineties,false,bright,route};VelociraptorCircuit x(c);
  int cold=boost?2:1,last=x.spec.count-1;
  auto need=[](bool t){if(!t)throw std::runtime_error("Ganged topology constraint failed");};
  need(x.coldInput==cold&&x.brightCap(cold)==(bright?180e-12:0.)&&x.nodes[cold].pot==(boost||route==Velociraptor90sRear::Original?Pot::GainB:Pot::GainA));
  need(x.spec.stages[cold].rk==10000.&&x.spec.stages[cold].potBottomFixed==10e3&&x.spec.stages[cold].stopR==68e3);
  need(x.spec.stages[0].rp==100e3&&x.spec.cb==220e-9&&x.spec.stages[last].ck==0.);
  if(boost||route==Velociraptor90sRear::Original){need(x.nodes[last].pot==Pot::None&&x.spec.stages[last].rg==470e3&&x.spec.stages[last].seriesR==470e3&&x.spec.stages[last].peakC==470e-12);}
  else if(route==Velociraptor90sRear::LimitedShunt){need(x.nodes[last].pot==Pot::GainBShunt&&x.spec.stages[last].seriesR==470e3&&x.spec.stages[last].peakC==470e-12&&x.brightCap(last)==0.);}
  else {need(x.nodes[last].pot==Pot::GainB&&x.spec.stages[last].rg==1e12&&x.spec.stages[last].seriesR==1.&&x.spec.stages[last].peakC==0.&&x.brightCap(last)==470e-12);}
 }
#endif
}
void measure(int route,bool smooth,bool bright,int gain,int master,double input,int hz,bool boost=false){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;
 c.velociraptor={boost,smooth,VelociraptorVoicing::Nineties,false};
#ifndef UHG_GANGED_BASELINE
 c.velociraptor.bright=bright;c.velociraptor.rear=static_cast<Velociraptor90sRear>(route);
#else
 if(route!=0||bright)throw std::runtime_error("Baseline only supports original native response");
#endif
 c.gain=gain/10.;c.master=master/10.;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;
 e.prepare(fs);
 const int warm=input<=.001?96000:48000,n=9600;
 Spectrum pre,sp,grid;uint64_t hash=1469598103934665603ULL;
 for(int i=0;i<warm+n;++i){
  double a=tau*hz*i/fs,y=e.step(input*sin(a)/cal);
  if(!std::isfinite(y))throw std::runtime_error("Nonfinite audio");
  if(i>=warm){
   pre.add(e.auditPreampVolts,a,hz);sp.add(e.fb,a,hz);grid.add(e.preamp.stages[boost?3:2].gridHistory,a,hz);
   for(double v:{y,e.auditPreampVolts,e.fb}){uint64_t bits;std::memcpy(&bits,&v,sizeof v);hash=(hash^bits)*1099511628211ULL;}
  }
 }
 std::cout<<route<<','<<boost<<','<<smooth<<','<<bright<<','<<gain<<','<<master<<','<<input<<','<<hz<<','<<pre.fund()<<','<<pre.thd()<<','<<pre.phase()<<','<<sp.fund()<<','<<sp.thd()<<','<<sp.phase()<<','<<grid.fund()<<','<<grid.sum/grid.n<<','<<sp.peak;
 for(int k=2;k<=10;++k)std::cout<<','<<pre.harmonic(k);
 for(int k=2;k<=10;++k)std::cout<<','<<sp.harmonic(k);
 std::cout<<','<<hash<<'\n';
}
int main(int argc,char** argv){
 try{
  topology();int route=std::stoi(argv[1]);bool smooth=std::stoi(argv[2]);bool bright=std::stoi(argv[3]);std::string mode=argc>4?argv[4]:"matrix";
  std::cout<<std::setprecision(17)<<"route,boost,smooth,bright,gain,master,input_peak_V,hz,pre_fund_Vrms,pre_thd_pct,pre_phase_deg,speaker_fund_Vrms,speaker_thd_pct,speaker_phase_deg,recovery_grid_fund_Vrms,recovery_grid_DC_V,speaker_peak_V";
  for(int k=2;k<=10;++k)std::cout<<",pre_H"<<k<<"_pct";
  for(int k=2;k<=10;++k)std::cout<<",speaker_H"<<k<<"_pct";
  std::cout<<",wavehash\n";
  if(mode=="quick"){
   for(int gain:{1,3,5,7,9,10}){
    for(double a:{.02,.1,.25})measure(route,smooth,bright,gain,4,a,1000);
    for(int hz:{100,1000,4000})measure(route,smooth,bright,gain,4,.001,hz);
   }
  }else if(mode=="matrix"){
   for(int gain:{1,2,3,4,5,7,9,10}){
    for(int hz:{80,100,500,1000,2000,4000,8000})measure(route,smooth,bright,gain,4,.001,hz);
    for(double a:{.02,.1,.25})for(int hz:{100,1000})measure(route,smooth,bright,gain,4,a,hz);
    if(gain>=7)measure(route,smooth,bright,gain,2,.1,1000);
   }
  }else if(mode=="maximum"){
   for(int hz:{80,100,500,1000,2000,4000,8000})measure(route,smooth,bright,10,4,.001,hz);
   for(double a:{.02,.1,.25})for(int hz:{100,1000})measure(route,smooth,bright,10,4,a,hz);
   measure(route,smooth,bright,10,2,.1,1000);
  }else if(mode=="boost"){
   for(int gain:{1,3,5,7,10})for(double a:{.001,.1})measure(route,smooth,bright,gain,4,a,1000,true);
  }else return 2;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

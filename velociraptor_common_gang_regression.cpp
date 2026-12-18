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
// Production counterpart of approved common-gang trial variant 4, with v0.4.70 fixed 80s trims.
void topology(){
 using Pot=VelociraptorCircuit::Pot;
 if(VelociraptorCircuit::boostLevel!=.9||std::abs(2e6*audioPot(VelociraptorCircuit::saturationTrim)-409965.96010964666)>1e-6)throw std::runtime_error("Modded 80s fixed trims mismatch");
 for(int voice=0;voice<2;++voice)for(bool boost:{false,true})for(bool smooth:{false,true})
 for(bool bright:{false,true}){
  VelociraptorControls c{boost,smooth,voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false,bright};
  VelociraptorCircuit x(c);int a=0,b=0;auto need=[](bool ok){if(!ok)throw std::runtime_error("production common gang topology mismatch");};
  for(int i=0;i<x.spec.count;++i){
   if(x.nodes[i].pot==Pot::GainA){++a;need(x.brightCap(i,c)==(bright?120e-12:0.));}
   if(x.nodes[i].pot==Pot::GainB){++b;need(x.spec.stages[i].potBottomFixed==100e3+(voice&&boost?10e3:0.));need(x.brightCap(i,c)==(voice?0.:100e-12));}
  }
  need(a==1&&b==1&&x.nodes[1].pot==Pot::GainA&&x.nodes[2].pot==Pot::GainB);
  need(VelociraptorCircuit::gainTrack==1e6&&std::abs(audioPot(.5)-.1)<1e-12&&std::abs(ac50AudioPot(.5)-.2)<1e-12);
  if(voice){auto& rear=x.spec.stages[x.spec.count-1];need(rear.rg==470e3&&rear.seriesR==470e3&&rear.peakC==470e-12);if(!boost)need(x.nodes[2].peakerAfterPot);}
 }
}
void measure(int voice,int variant,bool boost,bool smooth,bool bright,int gain,int master,double input,int hz){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;
 c.gain=gain/10.;c.master=master/10.;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;
 if(voice<0||voice>1||variant!=4)throw std::runtime_error("production regression supports approved variant 4 only");
 c.velociraptor={boost,smooth,voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false,bright};
 e.prepare(fs);
 const int warm=input<=.001?96000:48000,n=9600;
 Spectrum pre,sp,grid;uint64_t hash=1469598103934665603ULL;
 for(int i=0;i<warm+n;++i){
  double a=tau*hz*i/fs,y=e.step(input*sin(a)/cal);
  if(!std::isfinite(y))throw std::runtime_error("Nonfinite audio");
  if(i>=warm){
   pre.add(e.auditPreampVolts,a,hz);sp.add(e.fb,a,hz);
   if(voice<2)grid.add(e.preamp.stages[boost?3:2].gridHistory,a,hz);
   for(double v:{y,e.auditPreampVolts,e.fb}){uint64_t bits;std::memcpy(&bits,&v,sizeof v);hash=(hash^bits)*1099511628211ULL;}
  }
 }
 std::cout<<voice<<','<<variant<<','<<boost<<','<<smooth<<','<<bright<<','<<gain<<','<<master<<','<<input<<','<<hz<<','<<pre.fund()<<','<<pre.thd()<<','<<pre.phase()<<','<<sp.fund()<<','<<sp.thd()<<','<<sp.phase()<<','<<(voice<2?grid.fund():0.)<<','<<(voice<2?grid.sum/grid.n:0.)<<','<<sp.peak;
 for(int k=2;k<=10;++k)std::cout<<','<<pre.harmonic(k);
 for(int k=2;k<=10;++k)std::cout<<','<<sp.harmonic(k);
 std::cout<<','<<hash<<'\n';
}
int main(int argc,char** argv){
 try{
  topology();if(argc<8)throw std::runtime_error("voice variant boost smooth bright firstGain lastGain [quick]");
  int voice=std::stoi(argv[1]),variant=std::stoi(argv[2]);bool boost=std::stoi(argv[3]),smooth=std::stoi(argv[4]),bright=std::stoi(argv[5]);
  int first=std::stoi(argv[6]),last=std::stoi(argv[7]);bool quick=argc>8;
  std::cout<<std::setprecision(17)<<"voice,variant,boost,smooth,bright,gain,master,input_peak_V,hz,pre_fund_Vrms,pre_thd_pct,pre_phase_deg,speaker_fund_Vrms,speaker_thd_pct,speaker_phase_deg,recovery_grid_fund_Vrms,recovery_grid_DC_V,speaker_peak_V";
  for(int k=2;k<=10;++k)std::cout<<",pre_H"<<k<<"_pct";
  for(int k=2;k<=10;++k)std::cout<<",speaker_H"<<k<<"_pct";
  std::cout<<",wavehash\n";
  for(int gain:{1,2,3,4,5,7,8,9,10})if(gain>=first&&gain<=last){
   if(quick){for(int hz:{100,1000,4000})measure(voice,variant,boost,smooth,bright,gain,4,.001,hz);measure(voice,variant,boost,smooth,bright,gain,4,.02,1000);}
   else{
    for(int hz:{20,30,40,60,80,100,150,200,300,500,700,1000,1500,2000,2500,3000,4000,5000,6000,8000,10000,12000,16000,20000})measure(voice,variant,boost,smooth,bright,gain,4,.001,hz);
    for(double a:{.02,.1,.25})measure(voice,variant,boost,smooth,bright,gain,4,a,1000);
    if(gain>=7)measure(voice,variant,boost,smooth,bright,gain,2,.1,1000);
   }
  }
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

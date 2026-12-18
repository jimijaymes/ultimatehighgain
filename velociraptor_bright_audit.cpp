#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
void verifyTopology(){
#ifndef UHG_BRIGHT_REFERENCE
 for(bool voice:{false,true})for(bool boost:{false,true})for(bool smooth:{false,true})for(bool bright:{false,true}){
  VelociraptorControls c{boost,smooth,voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false,bright};
  c.rear=Velociraptor90sRear::Original;
  VelociraptorCircuit x(c);
  const double cap=bright?180e-12:0.;
  if(x.brightCap(0)!=0.||x.brightCap(1)!=(boost?(voice?0.:220e-12):cap)||
     x.brightCap(2)!=(boost?cap:(voice?0.:100e-12))||x.brightCap(3)!=0.)
   throw std::runtime_error("Incorrect switched or fixed capacitor");
  if(x.nodes[1].pot!=(voice&&!boost?VelociraptorCircuit::Pot::GainB:VelociraptorCircuit::Pot::GainA))
   throw std::runtime_error("Incorrect first active gain pot");
 }
#endif
}
void measure(int voice,bool boost,bool smooth,bool bright,int gain,int master,double input,int hz){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;
 c.velociraptor={boost,smooth,voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false};
#ifdef UHG_BRIGHT_REFERENCE
 velociraptorReferenceBright=bright;
#else
 c.velociraptor.bright=bright;
 c.velociraptor.rear=Velociraptor90sRear::Original;
#endif
 c.gain=gain/10.;c.master=master/10.;c.bass=c.mid=c.treble=c.presence=.5;
 c.linkPower=true;c.marshallModern=true;c.reactiveLoad=ReactiveLoad::I;c.autoTube=true;
 e.prepare(fs);
 constexpr int warm=96000,n=9600;
 std::array<double,11> re{},im{};double preRe=0.,preIm=0.,peak=0.;
 uint64_t hash=1469598103934665603ULL;
 for(int i=0;i<warm+n;++i){
  double a=tau*hz*i/fs,y=e.step(input*sin(a)/cal),sp=e.fb,pre=e.auditPreampVolts;
  if(!std::isfinite(y)||!std::isfinite(sp)||!std::isfinite(pre))throw std::runtime_error("Nonfinite model");
  if(i>=warm){
   for(double v:{y,sp,pre}){uint64_t bits;std::memcpy(&bits,&v,sizeof v);hash=(hash^bits)*1099511628211ULL;}
   for(int k=1;k<=10&&k*hz<fs/2;++k){re[k]+=sp*cos(k*a);im[k]+=sp*sin(k*a);}
   preRe+=pre*cos(a);preIm+=pre*sin(a);peak=std::max(peak,std::abs(sp));
  }
 }
 const double f=sqrt(2.)*hypot(re[1],im[1])/n;double d=0.;for(int k=2;k<=10;++k)d+=re[k]*re[k]+im[k]*im[k];
 std::cout<<voice<<','<<boost<<','<<smooth<<','<<bright<<','<<gain<<','<<master<<','<<input<<','<<hz<<','<<f<<','<<sqrt(2.)*hypot(preRe,preIm)/n<<','<<100*sqrt(d)/std::max(1e-30,hypot(re[1],im[1]))<<','<<(f>=1e-5)<<','<<peak<<','<<hash<<'\n';
}
int main(int argc,char** argv){
 try{
  verifyTopology();
  int group=argc>1?std::stoi(argv[1]):0;if(group<0||group>7)return 2;
  int v=group/4;bool b=(group/2)%2,s=group%2;
  std::cout<<std::setprecision(17)<<"voice,boost,smooth,bright,gain,master,input_peak_V,hz,speaker_fund_Vrms,preamp_fund_Vrms,thd_pct,thd_valid,speaker_peak_V,wavehash\n";
  for(bool bright:{false,true}){
   for(int gain:{1,2,3,5,10}){
    for(int hz:{100,1000,4000})measure(v,b,s,bright,gain,4,.001,hz);
    measure(v,b,s,bright,gain,4,.02,1000);
   }
   measure(v,b,s,bright,3,8,.1,1000);
  }
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

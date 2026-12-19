#define UHG_ISOLATION
#include "MixedRate.h"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace uhg;
namespace {
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
bool near(double a,double b,double tol){return std::abs(a-b)<=tol*std::max(1.,std::abs(b));}
void topology(){
 using A=BritishGoldArchitecture;using P=MicroraptorCircuit::Pot;
 static_assert(int(A::Velociraptor)==7&&int(A::Microraptor)==8,"Preserve existing architecture indices");
 for(bool b:{false,true})for(bool s:{false,true})for(bool bright:{false,true}){
  MicroraptorCircuit c({b,s,bright});
  require(c.spec.count==(b?4:3),"Stage count");
  require(c.front.cc==4.7e-9&&c.frontNode.pot==P::GainA,"Shared front gang");
  int n=c.spec.count-1;auto& r=c.spec.stages[n];auto& cold=c.spec.stages[n-1];
  require(c.nodes[n].pot==P::GainB&&r.potBottomFixed==100e3,"Rear gang fixed before recovery");
  require(cold.rk==10e3&&cold.seriesR==470e3&&cold.peakC==600e-12,"Shared cold stage");
  require(c.nodes[n-1].pot==P::None&&c.nodes[n-1].series==(b?220e3:0.)&&c.nodes[n-1].inputShunt==(b?1./470e3:0.),"Optional boost divider");
  require(r.plateC==(s?470e-12:0.)&&c.brightCap(n,{b,s,bright})==100e-12,"Only recovery snubber changed by Smooth");
  if(b)require(c.brightCap(1,{b,s,bright})==(bright?120e-12:0.),"Gain A bright cap");
 }
}
template<class E> void setup(E& e,bool b,bool s,bool bright,double g){
 auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Microraptor;c.microraptor={b,s,bright};
 c.gain=g;c.master=1.;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;e.prepare(fs);
}
struct Point {bool boost,smooth;double gain,vrms,thd;};
void parity(){
 // Pinned variant 70, 48kHz, linked modern power, 100mV peak 1kHz.
 const Point points[]={
  {false,false,0.3,0.9304353158075832,1.201464897322476},
  {false,false,0.5,3.57236200732692,1.709814505348506},
  {false,false,0.7,11.82009933685655,3.904353726760181},
  {false,false,1.0,29.08419658590448,47.97756530846072},
  {false,true,0.3,0.9179209074493232,1.155824489865576},
  {false,true,0.5,3.524232182172548,1.644584296096003},
  {false,true,0.7,11.66103332911635,3.752584212430615},
  {false,true,1.0,29.12029988766733,44.01467655621776},
  {true,false,0.3,17.65504685773884,3.862703699630605},
  {true,false,0.5,29.87326931208561,35.74438304829275},
  {true,false,0.7,30.54577838140912,51.72987236579127},
  {true,false,1.0,29.57006161847576,53.31017356388922},
  {true,true,0.3,17.41797959296045,3.691553377798357},
  {true,true,0.5,29.7347769313511,33.99455354808272},
  {true,true,0.7,30.48229729765598,47.52444065390375},
  {true,true,1.0,29.89497986964862,48.36870050678333},
 };
 for(auto p:points){
  Engine e;setup(e,p.boost,p.smooth,false,p.gain);std::array<double,11> re{},im{};
  for(int i=0;i<57600;++i){double a=tau*1000*i/fs,y=e.step(.1*sin(a)/cal);require(std::isfinite(y),"Nonfinite full amp");
   if(i>=48000)for(int h=1;h<=10;++h){re[h]+=e.auditPreampVolts*std::cos(h*a);im[h]+=e.auditPreampVolts*std::sin(h*a);}
  }
  double f=std::hypot(re[1],im[1]),sum=0.;for(int h=2;h<=10;++h)sum+=re[h]*re[h]+im[h]*im[h];
  require(near(std::sqrt(2.)*f/9600,p.vrms,2e-7),"Approved trial voltage mismatch");
  require(near(100*std::sqrt(sum)/f,p.thd,2e-7),"Approved trial THD mismatch");
 }
}
template<class E> void paths(){
 for(bool b:{false,true})for(int mode=0;mode<4;++mode)for(int path=0;path<3;++path){
  E e;setup(e,b,true,true,.7);auto& c=e.controls;c.eco=mode==1;c.light=mode==2;c.maxAccuracy=mode==3;
  // Dirty unrelated architecture controls must not affect Microraptor.
  c.velociraptor={true,false,VelociraptorVoicing::Nineties,true,false};c.joseGain2=0.;c.kongTrim=.1;c.kongBoostLevel=.1;c.kongHybrid=true;c.kongTitan=true;
  processing::Split<E> split;
  if(path==2){split.pre.controls=split.power.controls=e.controls;split.prepare(fs,2,1,false);}
  double energy=0.;
  for(int i=0;i<12000;++i){double x=.1*std::sin(tau*440*i/fs)/cal,y=0.;
   if(path==0)y=e.processPreampOnly(x);else if(path==1)y=e.process(x);else{double volts[16]{};split.first(x,volts);y=split.second(volts);}
   require(std::isfinite(y),"Nonfinite mode/path");if(i>10000)energy+=y*y;
  }
  require(energy>1e-12,"Silent mode/path");
 }
}
}
int main(){try{topology();parity();paths<Engine>();paths<LightEngine>();std::cout<<"Microraptor independent topology, 16 reference points and 48 mode/path smoke cases passed\n";}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

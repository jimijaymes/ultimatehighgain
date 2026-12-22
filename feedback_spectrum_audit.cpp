#include "MixedRate.h"
#include <complex>
#include <iomanip>
#include <iostream>
#include <vector>
#include <array>
#include <memory>
using namespace uhg;
struct Case{const char* name;Controls c;};
std::vector<Case> cases(){
 std::vector<Case> r;
 auto add=[&](const char* name,Controls c){c.gain=.65;c.master=.5;c.joseGain2=.65;c.reactiveLoad=ReactiveLoad::I;r.push_back({name,c});};
 Controls c;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;add("Velociraptor",c);
 c.joseArchitecture=BritishGoldArchitecture::Godzilla;add("Godzilla",c);
 c.marshallModern=false;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;add("British Gold 80s",c);
 c=Controls{};c.preamp=PreampModel::AmericanWhite;add("American White",c);
 c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRedVintage;add("Diamond Red Vintage",c);
 c.rectoVoice=AmericanDiamondVoice::EarlyRed;add("Diamond Red Modern",c);
 c=Controls{};c.preamp=PreampModel::AmericanTight;add("American Tight",c);
 c=Controls{};c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=4;c.ac50.masterBypass=false;add("Boutique High Gain",c);
 return r;
}
struct Measurement{double fundamental=0,thd=0,phase=0,imd=0;std::vector<double> sample;};
template<class E> Measurement run(Controls c,int mode,bool predictor,int rate,int frequency,double amp){
 c.light=E::lightSolver;c.maxAccuracy=mode==2;c.feedbackPredictor=predictor;
 auto e=std::make_unique<processing::Split<E>>();e->pre.controls=e->power.controls=c;e->prepare(rate,2,1,false);aaTrial=1;
 constexpr double tau=6.28318530717958647692;
 const int n=rate/10;
 auto tick=[&](int i){double t=double(i)/rate;double x=amp*(frequency?sin(tau*frequency*t):.7*sin(tau*1000*t)+.3*sin(tau*1200*t));double v[16]{};e->first(x,v);return e->second(v);};
 for(int i=0;i<n;++i)tick(i);
 Measurement r;r.sample.resize(n);for(int i=0;i<n;++i){r.sample[i]=tick(i+n);if(!std::isfinite(r.sample[i]))std::abort();}
 auto bin=[&](int f){std::complex<double> z=0;for(int i=0;i<n;++i){auto p=-tau*f*i/rate;z+=r.sample[i]*std::complex<double>(cos(p),sin(p));}return z*(2./n);};
 if(frequency){
  auto f=bin(frequency);r.fundamental=std::abs(f);r.phase=std::arg(f)*180/3.141592653589793;double h=0.;
  for(int k=2;k<=10&&k*frequency<rate/2;++k)h+=std::norm(bin(k*frequency));
  r.thd=100*std::sqrt(h)/std::max(r.fundamental,1e-20);
 }else{
  r.fundamental=std::sqrt(std::norm(bin(1000))+std::norm(bin(1200)));
  r.imd=100*std::sqrt(std::norm(bin(800))+std::norm(bin(1400))+std::norm(bin(200))+std::norm(bin(2200)))/std::max(r.fundamental,1e-20);
 }return r;
}
int main(int argc,char**argv){
 const int rate=argc>1?atoi(argv[1]):48000;
 std::cout<<"model,mode,rate,frequency_Hz,input_peak,baseline_fundamental,trial_fundamental,gain_delta_dB,phase_delta_degrees,baseline_THD_pct,trial_THD_pct,baseline_IMD_pct,trial_IMD_pct,relative_wave_error\n"<<std::setprecision(10);
 for(auto m:cases())for(int mode:{0,1,2})for(int hz:{80,1000,4000,0})for(double amp:{.005,.15}){
  auto go=[&](bool pred){return mode==1?run<LightEngine>(m.c,mode,pred,rate,hz,amp):run<Engine>(m.c,mode,pred,rate,hz,amp);};
  auto a=go(false),b=go(true);double err=0,ref=0;for(size_t i=0;i<a.sample.size();++i){err+=(a.sample[i]-b.sample[i])*(a.sample[i]-b.sample[i]);ref+=a.sample[i]*a.sample[i];}
  const double relative=sqrt(err/std::max(ref,1e-30));
  std::cout<<m.name<<','<<mode<<','<<rate<<','<<hz<<','<<amp<<','<<a.fundamental<<','<<b.fundamental<<','<<20*log10(std::max(b.fundamental,1e-20)/std::max(a.fundamental,1e-20))<<','<<std::remainder(b.phase-a.phase,360.)<<','<<a.thd<<','<<b.thd<<','<<a.imd<<','<<b.imd<<','<<relative<<std::endl;
  if(relative>1e-4)return 3;
 }
}

#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <chrono>
#include <memory>
#include <vector>
#include <iomanip>
struct Model{const char* name;uhg::Controls c;};
std::vector<Model> models(){
 using namespace uhg;std::vector<Model> result;
 auto add=[&](const char* name,Controls c){c.gain=.65;c.master=.35;c.joseGain2=.65;c.reactiveLoad=ReactiveLoad::I;result.push_back({name,c});};
 Controls b;b.preamp=PreampModel::BritishGold;b.joseEra=JoseEra::Open;
 b.joseArchitecture=BritishGoldArchitecture::BritishGold80s;add("British Gold 80s",b);
 b.joseArchitecture=BritishGoldArchitecture::Jose;add("British Gold Jose",b);
 b.joseArchitecture=BritishGoldArchitecture::Godzilla;b.marshallModern=true;add("British Gold Godzilla",b);
 b.kongTitan=true;add("British Gold Titan",b);b.kongTitan=false;
 b.joseArchitecture=BritishGoldArchitecture::CustomHighGain;add("British Gold Custom High Gain",b);
 b.joseArchitecture=BritishGoldArchitecture::Chemistry;add("British Gold Chemistry",b);
 b.joseArchitecture=BritishGoldArchitecture::BritishGold80s;b.vintage.enabled=true;b.marshallModern=false;add("British Gold Vintage",b);b.vintage.enabled=false;
 b.joseArchitecture=BritishGoldArchitecture::Velociraptor;b.marshallModern=true;add("Velociraptor 80s",b);b.velociraptor.voicing=VelociraptorVoicing::Nineties;add("Velociraptor 90s",b);
 Controls c;c.preamp=PreampModel::AmericanWhite;add("American White",c);
 c.preamp=PreampModel::AmericanDiamond;
 const AmericanDiamondVoice voices[]={AmericanDiamondVoice::EarlyOrange,AmericanDiamondVoice::EarlyOrangeModern,AmericanDiamondVoice::EarlyRedVintage,AmericanDiamondVoice::EarlyRed,AmericanDiamondVoice::VariableWattageModern,AmericanDiamondVoice::VariableWattageChannel3Vintage,AmericanDiamondVoice::MultiChannel3Modern,AmericanDiamondVoice::MultiChannel4Modern,AmericanDiamondVoice::MultiChannel4Vintage};
 const char* names[]={"Diamond Early Orange Vintage","Diamond Early Orange Modern","Diamond Early Red Vintage","Diamond Early Red Modern","Diamond Variable Wattage Modern","Diamond Variable Wattage Vintage","Diamond Multi Ch3 Modern","Diamond Multi Ch4 Modern","Diamond Multi Ch4 Vintage"};
 for(int i=0;i<9;++i){c.rectoVoice=voices[i];add(names[i],c);}
 c=Controls{};c.preamp=PreampModel::AmericanTight;add("American Tight",c);
 c.preamp=PreampModel::AmericanWhiteModern;const char* evh[]={"White Modern Blue","White Modern Red","White Modern EL34","White Modern Covert Blue","White Modern Covert Red"};
 for(int i=0;i<5;++i){c.evhVoice=static_cast<AmericanWhiteModernVoice>(i);add(evh[i],c);}
 c=Controls{};c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=false;const char* diamond[]={"British Diamond Classic","British Diamond Cascade","British Diamond High Gain","British Diamond Boutique","British Diamond Boutique High Gain"};
 for(int i=0;i<5;++i){c.ac50.architecture=i;add(diamond[i],c);}
 return result;
}
template<class E>double run(uhg::Controls c,int rate,int pf,int wf,bool trial,bool max,const std::vector<double>& x,std::vector<double>& y){
 auto e=std::make_unique<uhg::processing::Split<E>>();c.light=E::lightSolver;c.feedbackPredictor=trial;c.maxAccuracy=max;
 e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);uhg::aaTrial=pf<=2?1:0;
 auto tick=[&](double z){double v[16]{};e->first(z,v);return e->second(v);};
 for(double z:x)tick(z);
 auto t=std::chrono::steady_clock::now();
 for(size_t i=0;i<x.size();++i)y[i]=tick(x[i]);
 return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/x.size();
}
int main(int argc,char**argv){
 const int rate=argc>1?atoi(argv[1]):48000,n=rate/10,pf=argc>2?atoi(argv[2]):1,wf=argc>3?atoi(argv[3]):1;
 if((pf!=1&&pf!=2&&pf!=4&&pf!=8)||(wf!=1&&wf!=2&&wf!=4)||wf>pf)return 2;
 std::vector<double>x(n),a(n),b(n);for(int i=0;i<n;++i)x[i]=.06*(.8*std::sin(6.283185307179586*110*i/rate)+.2*std::sin(6.283185307179586*191*i/rate));
 std::cout<<"model,mode,rate,pre_factor,power_factor,baseline_ns,trial_ns,baseline_realtime_pct,trial_realtime_pct,relative_rms_error\n"<<std::setprecision(10);
 for(const auto& m:models())for(int mode:{0,1,2}){
  auto f=[&](bool trial,std::vector<double>& y){return mode==1?run<uhg::LightEngine>(m.c,rate,pf,wf,trial,false,x,y):run<uhg::Engine>(m.c,rate,pf,wf,trial,mode==2,x,y);};
  std::array<double,3> t0,t1;for(int i=0;i<3;++i)if(i%2){t1[i]=f(true,b);t0[i]=f(false,a);}else{t0[i]=f(false,a);t1[i]=f(true,b);}
  std::sort(t0.begin(),t0.end());std::sort(t1.begin(),t1.end());double er=0,norm=0;for(int i=0;i<n;++i){if(!std::isfinite(a[i])||!std::isfinite(b[i]))return 1;er+=(a[i]-b[i])*(a[i]-b[i]);norm+=a[i]*a[i];}
  const double relative=std::sqrt(er/std::max(norm,1e-30));
  std::cout<<m.name<<','<<mode<<','<<rate<<','<<pf<<','<<wf<<','<<t0[1]<<','<<t1[1]<<','<<t0[1]*rate/1e7<<','<<t1[1]*rate/1e7<<','<<relative<<std::endl;
  if(relative>1e-4)return 3;
 }
}

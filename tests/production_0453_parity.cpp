#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cmath>
using namespace uhg;
struct Case {std::string name;Controls c;};
std::vector<Case> cases(){
 std::vector<Case> v;Controls c;c.gain=.5;c.joseGain2=.7;c.master=.25;c.joseEra=JoseEra::Open;
 auto add=[&](std::string name,Controls x){v.push_back({name,x});};
 for(int voice=0;voice<3;++voice)for(int boost:{-1,0,1,3})for(int stage:{0,1,2})for(int smooth=0;smooth<4;++smooth){
  auto x=c;x.preamp=PreampModel::BritishGold;x.joseArchitecture=BritishGoldArchitecture::Godzilla;
  x.kongLowHT=voice==1;x.kongCrunch=voice==2;x.joseStageMode=boost;x.joseExtraStage=boost==1;
  x.joseAdd=stage!=0;x.joseBias=stage==2?ColdBias::Soldano:ColdBias::Marshall;x.kongSmooth=smooth;
  x.brightMode=x.kongBright2=10;add("godzilla_"+std::to_string(voice)+"_"+std::to_string(boost)+"_"+std::to_string(stage)+"_"+std::to_string(smooth),x);
 }
 for(auto arch:{BritishGoldArchitecture::BritishGold80s,BritishGoldArchitecture::Jose,BritishGoldArchitecture::JoseClassic,BritishGoldArchitecture::CustomHighGain,BritishGoldArchitecture::Chemistry}){auto x=c;x.preamp=PreampModel::BritishGold;x.joseArchitecture=arch;add("gold_"+std::to_string(int(arch)),x);}
 for(auto m:{PreampModel::AmericanWhite,PreampModel::AmericanTight,PreampModel::AmericanWhiteModern,PreampModel::AmericanDiamond,PreampModel::BritishDiamond}){auto x=c;x.preamp=m;add("model_"+std::to_string(int(m)),x);}
 for(int stack=0;stack<3;++stack){auto x=c;x.vintage.enabled=true;x.vintage.stack=stack;add("vintage_"+std::to_string(stack),x);}
 for(int r=0;r<14;++r){auto x=c;x.preamp=PreampModel::AmericanDiamond;x.rectoVoice=AmericanDiamondVoice(r);add("recto_"+std::to_string(r),x);}
 for(int r=0;r<5;++r){auto x=c;x.preamp=PreampModel::AmericanWhiteModern;x.evhVoice=AmericanWhiteModernVoice(r);add("evh_"+std::to_string(r),x);}
 for(int r=0;r<3;++r){auto x=c;x.preamp=PreampModel::BritishDiamond;x.ac50.architecture=r;add("diamond_"+std::to_string(r),x);}
 return v;
}
template<class E> void render(const char* engine,const Case& c,bool full){
 E e;e.controls=c.c;e.prepare(48000.);
 constexpr double tau=6.283185307179586;
 for(int i=0;i<3600;++i){
  double t=i/48000.,x=(i<1200?.015:.12)*(.65*std::sin(tau*300*t)+.35*std::sin(tau*1100*t));
  double y=full?e.process(x):e.processPreampOnly(x);
  if(!std::isfinite(y)){std::cerr<<"nonfinite "<<c.name<<'\n';std::exit(2);}
  std::cout<<engine<<','<<c.name<<','<<(full?"full":"preamp")<<','<<i<<','<<y<<'\n';
 }
}
template<class E> void run(const char* engine){for(const auto& c:cases()){render<E>(engine,c,false);if(c.name.rfind("godzilla_",0)!=0||c.name=="godzilla_0_0_0_0"||c.name=="godzilla_0_3_2_3"||c.name=="godzilla_1_1_1_2"||c.name=="godzilla_2_0_0_1")render<E>(engine,c,true);}}
int main(){std::cout<<std::setprecision(17);run<Engine>("standard");run<LightEngine>("light");}

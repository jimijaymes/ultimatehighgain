#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
using namespace uhg;
struct Scenario {std::string name;Controls controls;bool bypass=false;};
std::vector<Scenario> scenarios(){
 std::vector<Scenario> a;
 auto add=[&](std::string n,Controls c,bool bypass=false){a.push_back({n,c,bypass});};
 Controls c;c.gain=.5;c.joseGain2=.7;c.master=.25;c.joseEra=JoseEra::Open;
 for(auto m:{PreampModel::Marshall,PreampModel::Peavey5150,PreampModel::VHT}){auto x=c;x.preamp=m;add("model_"+std::to_string(int(m)),x);}
 for(auto j:{JoseArchitecture::Classic,JoseArchitecture::HBE,JoseArchitecture::Snorkler,JoseArchitecture::Stock,JoseArchitecture::JosePostEQ,JoseArchitecture::Molecular}){
  auto x=c;x.preamp=PreampModel::Jose;x.joseArchitecture=j;x.joseStageMode=0;x.joseExtraStage=false;
  add("jose_"+std::to_string(int(j)),x);
 }
 for(int voice=0;voice<4;++voice)for(int boost:{0,1,3}){
  auto x=c;x.preamp=PreampModel::Jose;x.joseArchitecture=JoseArchitecture::HBE;
  x.kongLowHT=voice==1;x.kongCrunch=voice==2;x.kongTitan=voice==3;x.joseStageMode=boost;x.joseExtraStage=boost==1;
  add("godzilla_"+std::to_string(voice)+"_"+std::to_string(boost),x);
 }
 for(int r=0;r<14;++r){auto x=c;x.preamp=PreampModel::DualRectifier;x.rectoVoice=RectoVoice(r);add("recto_"+std::to_string(r),x);}
 for(int r=0;r<5;++r){auto x=c;x.preamp=PreampModel::EVH5150III;x.evhVoice=EVHVoice(r);add("evh_"+std::to_string(r),x);}
 for(int r=0;r<3;++r){auto x=c;x.vintage.enabled=true;x.vintage.stack=r;add("vintage_"+std::to_string(r),x);}
 for(int r=0;r<3;++r)for(int eq=0;eq<4;++eq){auto x=c;x.preamp=PreampModel::AC50;x.ac50.architecture=r;x.ac50.eq={eq,eq};add("ac50_"+std::to_string(r)+"_"+std::to_string(eq),x,eq==3);}
 return a;
}
struct Measurement {std::uint64_t hash=1469598103934665603ULL;double rms=0.,mag[3]{};};
template<class E> Measurement measure(const Scenario& s,int boost,bool full){
 E e;e.controls=s.controls;
#ifndef MIDBOOST_BASELINE
 e.controls.midBoost=boost;
#else
 (void)boost;
#endif
 constexpr double fs=48000.,tau=6.283185307179586;constexpr int settle=9600,n=4800;
 const double hz[]={300.,1000.,4000.};double re[3]{},im[3]{};Measurement m;e.prepare(fs);if(s.controls.kongTitan)e.preamp.titanTrial=51u; // Hold Titan circuit revision constant for mid-boost regression.
 for(int i=0;i<settle+n;++i){
  double x=0.;for(double f:hz)x+=.002*std::sin(tau*f*i/fs);
  const double y=full?e.process(x):e.processPreampOnly(x);
  if(!std::isfinite(y)){std::cerr<<"nonfinite "<<s.name<<'\n';std::exit(2);}
  std::uint64_t bits;std::memcpy(&bits,&y,sizeof(bits));m.hash=(m.hash^bits)*1099511628211ULL;
  if(i<settle)continue;m.rms+=y*y;
  for(int k=0;k<3;++k){re[k]+=y*std::cos(tau*hz[k]*i/fs);im[k]+=y*std::sin(tau*hz[k]*i/fs);}
 }
 m.rms=std::sqrt(m.rms/n);for(int k=0;k<3;++k)m.mag[k]=2.*std::hypot(re[k],im[k])/n;return m;
}
template<class E> int run(const char* engine){
 for(auto s:scenarios()){
  auto stock=measure<E>(s,0,false);
  if(stock.rms<1e-15)return 3;
  std::cout<<"STOCK,"<<engine<<','<<s.name<<','<<stock.hash<<','<<stock.rms<<'\n';
#ifndef MIDBOOST_BASELINE
  for(int b:{1,2}){
   auto m=measure<E>(s,b,false);
   if(s.bypass?m.hash!=stock.hash:m.hash==stock.hash){std::cerr<<"unexpected switch response "<<s.name<<'\n';return 4;}
   std::cout<<"BOOST,"<<engine<<','<<s.name<<','<<b;
   for(int k=0;k<3;++k)std::cout<<','<<20.*std::log10(std::max(1e-30,m.mag[k])/std::max(1e-30,stock.mag[k]));
   std::cout<<','<<m.rms<<'\n';
  }
#endif
 }
 return 0;
}
int main(){std::cout<<std::setprecision(17);if(int x=run<Engine>("standard"))return x;return run<LightEngine>("light");}

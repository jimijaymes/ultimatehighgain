#include "EmeraldPreamp.h"
#include <iostream>
#include <iomanip>
#include <memory>
#include <chrono>
using namespace uhg;
constexpr double pi=3.141592653589793;
int main(){
 std::cout<<"model,voice,gain,level_vpeak,frequency,rate,fundamental_v,thd_pct,rms_v,ns_sample,rail1,rail2,rail3\n"<<std::setprecision(9);
 const double rate=48000,dt=1./rate;
 for(int voice=0;voice<2;++voice)for(double gain:{.25,.5,.75,1.})for(double level:{.025,.2})for(double hz:{110.,660.,1980.})for(int model=0;model<2;++model){
  AC50Preamp base;EmeraldPreamp trial;AC50Controls c;
  c.architecture=voice?2:4;c.turbo=true;c.saturate=true;c.tight=1;c.masterBypass=false;c.masterPosition=.5;c.depth[0]=3;c.strayLevel=audioPot(gain);
  const double rail=450.;
  KorenScope k(true,true);realtimeOptTrial=15;stageOptTrial=7;topologyOptTrial=15;
  auto tick=[&](double x){return model==0?base.process(x,rail,dt,gain,voice?gain:0.,.5,.5,c,false,voice?20:31,0):trial.process(x,rail,dt,gain,.5,.5,.5,.5,voice?EmeraldVoice::HighGain:EmeraldVoice::Boutique);};
  for(int i=0;i<4800;++i)tick(0.);
  constexpr int n=4800;
  for(int i=0;i<n;++i)tick(level*std::sin(2*pi*hz*i*dt));
  double si[10]{},co[10]{},ss=0;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<n;++i){double a=2*pi*hz*i*dt,y=tick(level*std::sin(a));if(!std::isfinite(y)||std::abs(y)>300.)return 1;ss+=y*y;for(int j=1;j<10;++j){si[j]+=y*std::sin(j*a);co[j]+=y*std::cos(j*a);}}
  const double elapsed=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/n;
  double fund=std::hypot(si[1],co[1]),d=0.;for(int i=2;i<10;++i)d+=si[i]*si[i]+co[i]*co[i];
  auto r=model?trial.ht.voltage:voice?std::array<double,3>{base.normalHT.voltage[0],base.normalHT.voltage[1],base.normalHT.voltage[1]}:base.boutiqueHT.voltage;
  std::cout<<(model?"emerald":"native")<<','<<(voice?"HG":"Boutique")<<','<<gain<<','<<level<<','<<hz<<','<<rate<<','<<2*fund/n<<','<<100*std::sqrt(d)/std::max(fund,1e-15)<<','<<std::sqrt(ss/n)<<','<<elapsed<<','<<r[0]<<','<<r[1]<<','<<r[2]<<'\n';
 }
}

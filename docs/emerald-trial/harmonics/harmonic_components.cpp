#include "EmeraldMeasure.h"
#include <iostream>
#include <vector>
#include <iomanip>
#include <string>
using namespace uhg;
struct Variant {std::string name;EmeraldCircuit c;};
int main(){
 std::cout<<"base,variant,gain,input_v,frequency,fund_v,THD_pct,H2_dBc,H3_dBc,H4_dBc,H5_dBc,H7_dBc\n"<<std::setprecision(8);
 for(int voice=0;voice<2;++voice){
  auto v=voice?EmeraldVoice::HighGain:EmeraldVoice::Boutique;
  EmeraldCircuit orig(v),other(voice?EmeraldVoice::Boutique:EmeraldVoice::HighGain);
  std::vector<Variant> variants;
  auto add=[&](const char* name,auto fn){auto c=orig;fn(c);variants.push_back({name,c});};
  add("baseline",[](auto&){});
  add("V1_Rk",[&](auto&c){c.rk1=other.rk1;});
  add("V1_coupling",[&](auto&c){c.c1=other.c1;});
  add("GainA_bright",[&](auto&c){c.gainABright=other.gainABright;});
  add("GainA_track_shunt",[&](auto&c){c.gainAShunt=other.gainAShunt;});
  add("V2_plate",[&](auto&c){c.rp2=other.rp2;});
  add("V2_Rk",[&](auto&c){c.rk2=other.rk2;});
  add("V2_bypass",[&](auto&c){c.ck2=other.ck2;});
  add("V2_coupling",[&](auto&c){c.c2=other.c2;});
  add("GainB_grid_leak",[&](auto&c){c.inter2Leak=other.inter2Leak;});
  add("Edge_RC",[&](auto&c){c.edgeR=other.edgeR;c.edgeC=other.edgeC;});
  add("V3_Rk",[&](auto&c){c.rk3=other.rk3;});
  add("V3_snubber",[&](auto&c){c.snubber=other.snubber;});
  add("V4_Rk_1k",[](auto&c){c.rk4=1000.;});
  add("V4_Rk_1k5",[](auto&c){c.rk4=1500.;});
  add("V2_Rk_small",[&](auto&c){c.rk2=voice?2200.:1800.;});
  add("V2_Bypass_small",[&](auto&c){c.ck2=voice?1e-6:220e-9;});
  add("V3_Rk_small",[&](auto&c){c.rk3=voice?2200.:1800.;});
  for(double gain:{.4,.7})for(double freq:{330.,660.})for(auto& variant:variants){
   EmeraldPreamp amp;KorenScope k(true,true);realtimeOptTrial=15;stageOptTrial=7;topologyOptTrial=15;
   constexpr double sr=48000.,input=.1,dt=1./sr;constexpr int n=4800;double si[10]{},co[10]{};
   for(int i=0;i<3*n;++i){double th=6.283185307179586*freq*i*dt,y=amp.process(input*sin(th),450.,dt,gain,.5,.5,.5,.5,v,&variant.c);
    if(!std::isfinite(y))return 1;
    if(i>=2*n)for(int h=1;h<10;++h){si[h]+=y*sin(h*th);co[h]+=y*cos(h*th);}}
   double f=hypot(si[1],co[1]),ss=0;
   for(int h=2;h<10;++h)ss+=si[h]*si[h]+co[h]*co[h];
   std::cout<<(voice?"HG":"Boutique")<<','<<variant.name<<','<<gain<<','<<input<<','<<freq<<','<<f*2/n<<','<<100*sqrt(ss)/f;
   for(int h:{2,3,4,5,7})std::cout<<','<<20*log10(std::max(1e-15,hypot(si[h],co[h])/f));std::cout<<'\n';
  }
 }
}

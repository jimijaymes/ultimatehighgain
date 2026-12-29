// git show ae47b3b618f26ffef42adb32a2c8fbb4151b1f6a:AtrociraptorTrial.h > AtrociraptorTrialRev4.h
#define AtrociraptorVoice OldVoice
#define AtrociraptorRecovery OldRecovery
#define AtrociraptorTrialControls OldControls
#define AtrociraptorCircuit OldCircuit
#define AtrociraptorTrial OldTrial
#include "AtrociraptorTrialRev4.h"
#undef AtrociraptorVoice
#undef AtrociraptorRecovery
#undef AtrociraptorTrialControls
#undef AtrociraptorCircuit
#undef AtrociraptorTrial
#include "AtrociraptorTrial.h"
#include <iostream>
#include <stdexcept>
#include <cstdint>
using namespace uhg;
int main(){
 constexpr double dt=1./48000, pi=3.141592653589793;size_t cases=0,samples=0;
 for(int voice=0;voice<3;++voice)for(int mode=0;mode<3;++mode)for(bool smooth:{false,true})for(bool bright:{false,true})for(double gain:{.2,.5,.8,1.})for(bool noise:{false,true}){
  auto recovery=mode==1?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;
  AtrociraptorTrial a({static_cast<AtrociraptorVoice>(voice),smooth,bright,recovery});
  OldTrial b({static_cast<OldVoice>(voice),smooth,bright,static_cast<OldRecovery>(recovery)});
  if(voice==2){auto& s=b.circuit.p.stages;s[0].ck=2.2e-6;s[2].rk=1500.;s[3].ck=0.;}
  uint32_t rng=0x127af09;double filtered=0;
  for(int i=0;i<4800;++i){
   if(mode==2&&(i==1600||i==3200)){a.controls.recovery=i==1600?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;b.controls.recovery=static_cast<OldRecovery>(a.controls.recovery);}
   rng=1664525u*rng+1013904223u;filtered+=.2*(2.*rng/4294967295.-1.-filtered);
   double x=.3*(noise?filtered:sin(2*pi*1000*i*dt));
   double y=a.process(x,400.,dt,gain),z=b.process(x,400.,dt,gain);
   if(!std::isfinite(y)||!std::isfinite(z)||y!=z)throw std::runtime_error("parity failure");
   ++samples;
  }
  ++cases;
 }
 std::cout<<cases<<" cases, "<<samples<<" samples, exactly equal and finite\n";
}

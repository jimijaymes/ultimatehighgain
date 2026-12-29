// Save the revision-2 AtrociraptorTrial.h as AtrociraptorTrialReference.h
// alongside this harness before compilation (see ATROCIRAPTOR_TRIAL.md).
#define AtrociraptorVoice ReferenceVoice
#define AtrociraptorTrialControls ReferenceControls
#define AtrociraptorCircuit ReferenceCircuit
#define AtrociraptorTrial ReferenceTrial
#include "AtrociraptorTrialReference.h"
#undef AtrociraptorVoice
#undef AtrociraptorTrialControls
#undef AtrociraptorCircuit
#undef AtrociraptorTrial
#include "AtrociraptorTrial.h"
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <stdexcept>
using namespace uhg;
// Express the same standard-value fixed arms in the old variable-pot solver,
// as an independent reference. Both arms sum to 1.28M in either position.
void referenceResistors(ReferenceTrial& a,bool high){
 a.controls.recoveryLevel=high?.7:.3;
 auto& stage=a.circuit.p.stages[3];
 stage.potTopFixed=high?260e3:250e3;
 stage.potBottomFixed=high?20e3:30e3;
}
int main(){
 constexpr double dt=1./48000.;
 const double pi=acos(-1.);
 std::cout<<"voice,mode,smooth,bright,gain,input,stimulus,samples,max_abs,rms_error,relative_rms_error,exact_samples\n"<<std::setprecision(12);
 for(int voice=0;voice<3;++voice)for(int mode=0;mode<3;++mode)for(bool smooth:{false,true})for(bool bright:{false,true})
 for(double gain:{.2,.5,1.})for(double amp:{.1,.3})for(int stimulus=0;stimulus<2;++stimulus){
  AtrociraptorTrialControls c;c.voice=static_cast<AtrociraptorVoice>(voice);c.smooth=smooth;c.bright=bright;c.recovery=mode==1?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;
  ReferenceControls r;r.voice=static_cast<ReferenceVoice>(voice);r.smooth=smooth;r.bright=bright;r.recoveryLevel=mode==1?.7:.3;
  AtrociraptorTrial newA(c);ReferenceTrial refA(r);referenceResistors(refA,mode==1);
  const int count=9600;
  double maxAbs=0.,errorEnergy=0.,signalEnergy=0.,noiseLP=0.;int exact=0;uint32_t rng=0x185f1473;
  for(int i=0;i<count;++i){
   if(mode==2&&(i==3200||i==6400)){
    bool high=i==3200;
    newA.controls.recovery=high?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;
    referenceResistors(refA,high);
   }
   rng=1664525u*rng+1013904223u;
   double white=(double(rng)/4294967295.)*2.-1.;noiseLP+=.2*(white-noiseLP);
   double input=amp*(stimulus?noiseLP:sin(2*pi*1000*i*dt));
   double a=newA.process(input,400.,dt,gain),b=refA.process(input,400.,dt,gain);
   if(!std::isfinite(a)||!std::isfinite(b))throw std::runtime_error("nonfinite");
   double d=a-b;maxAbs=std::max(maxAbs,std::abs(d));errorEnergy+=d*d;signalEnergy+=b*b;if(a==b)++exact;
  }
  double e=sqrt(errorEnergy/count),rel=sqrt(errorEnergy/std::max(1e-30,signalEnergy));
  if(rel>1e-9||maxAbs>1e-6)throw std::runtime_error("parity failure");
  std::cout<<voice<<","<<mode<<","<<smooth<<","<<bright<<","<<gain<<","<<amp<<","<<(stimulus?"filtered_noise":"sine")<<","<<count<<","<<maxAbs<<","<<e<<","<<rel<<","<<exact<<"\n";
 }
}

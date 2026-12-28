#pragma once
#include "Preamp.h"
namespace uhg {
enum class AtrociraptorVoice { Normal, Crunch };
struct AtrociraptorTrialControls {
 AtrociraptorVoice voice=AtrociraptorVoice::Normal;
 bool smooth=false, bright=false;
 double recoveryLevel=.5; // internal trial trim, not user control
};
struct AtrociraptorCircuit {
 struct Node {double series=0.,shunt=0.,wiperShunt=0.; bool after=true;};
 PreampSpec p;
 std::array<Node,4> n{};
 explicit AtrociraptorCircuit(const AtrociraptorTrialControls& c) {
  const bool crunch=c.voice==AtrociraptorVoice::Crunch;
  // Take the Godzilla WARM component set, not the Velociraptor cold stage.
  // Permanently insert Godzilla's early Boost I stage, as in the original.
  p=joseSpec(BritishGoldArchitecture::Godzilla,ColdBias::Native,CathodeBypass::Native,false,false,0,false,crunch,false);
  p.stages[3]=p.stages[2]; p.stages[2]=p.stages[1];
  p.stages[1]=StageSpec{100e3,2700.,680e-9,2.2e-9,1e6,1.,0.};
  auto& first=p.stages[0];auto& boost=p.stages[1];auto& warm=p.stages[2];auto& recovery=p.stages[3];
  p.count=4; boost.stopR=470e3;boost.seriesR=470e3;boost.peakC=470e-12;
  warm.seriesR=recovery.seriesR;warm.peakC=recovery.peakC;
  recovery.seriesR=1.;recovery.peakC=0.;
  // Native Boost I normal's pre-Gain A peaker/shunt; Crunch has its own.
  n[1].after=false;n[1].wiperShunt=1./10e6;
  if(!crunch){boost.seriesR=220e3;boost.peakC=220e-12;n[1].shunt=1./220e3;}
  if(c.smooth){
   boost.seriesR=1.;boost.peakC=0.;
   if(!crunch)n[1].series=100e3;
   first.plateC=std::max(first.plateC,220e-12);
   boost.plateC=std::max(boost.plateC,680e-12);
   warm.plateC=std::max(warm.plateC,500e-12);
   recovery.plateC=std::max(recovery.plateC,470e-12);
  }
  // Velociraptor's mechanical gain-ganging, keeping stage roles unchanged.
  warm.potTrackOverride=1e6;warm.potBottomFixed=100e3;
  // Godzilla warm 180k feed into fixed recovery pot (not a digital pad).
  n[3].series=180e3;recovery.potTrackOverride=1e6;
  recovery.potBottomFixed=22e3;recovery.potTopFixed=255.5e3;
  recovery.rg=std::max(1.,2e6*audioPot(.65));
 }
};
struct AtrociraptorTrial {
 Preamp state{};
 AtrociraptorTrialControls controls;
 AtrociraptorCircuit circuit;
 explicit AtrociraptorTrial(AtrociraptorTrialControls c={}):controls(c),circuit(c){}
 double process(double input,double supply,double dt,double gain,double master=.5,bool eco=false){
  const auto& p=circuit.p;
  double early=0.,late=state.godzillaFollowerCurrent+state.stages[3].lastCurrent;
  for(int i=0;i<3;++i)early+=state.stages[i].lastCurrent;
  state.advanceCoupledRails(supply,dt,early,late,false,10e3,10e3,50e-6);
  double v=input;
  for(int i=0;i<4;++i){
   const auto& node=circuit.n[i];
   double pos=i==1?audioPot(gain):i==2?ac50AudioPot(gain):i==3?controls.recoveryLevel:1.;
   double bright=(i==1&&controls.bright)?120e-12:0.;
   double source=(i?state.stages[i-1].plateSource(p.stages[i-1]):0.)+node.series;
   v=state.stages[i].process(v,i<3?state.godzillaRail:state.godzillaDriverRail,dt,p.stages[i],pos,bright,i!=0,eco,1.,false,false,1e6,-1,-1,false,false,true,source,0.,true,node.after,node.wiperShunt,node.shunt,0.);
  }
  return state.processCoupledFollower(v,dt,.5,.5,.5,p,JoseEra::Open,master,eco,true,controls.voice==AtrociraptorVoice::Crunch?100e3:0.,true,false,1.);
 }
};
}

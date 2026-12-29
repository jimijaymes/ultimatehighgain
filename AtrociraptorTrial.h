#pragma once
#include "Preamp.h"
namespace uhg {
enum class AtrociraptorVoice { Normal, Crunch, German };
enum class AtrociraptorRecovery { Low, High };
struct AtrociraptorTrialControls {
 AtrociraptorVoice voice=AtrociraptorVoice::Normal;
 bool smooth=false, bright=false;
 AtrociraptorRecovery recovery=AtrociraptorRecovery::Low; // fixed divider switch, no variable pot
};
struct AtrociraptorCircuit {
 struct Node {double series=0.,shunt=0.,wiperShunt=0.; bool after=true;};
 PreampSpec p;
 std::array<Node,4> n{};
 AtrociraptorRecovery recoveryActive=AtrociraptorRecovery::Low;
 struct ResistorDivider { double upper,lower; };
 static constexpr ResistorDivider recoveryDivider(AtrociraptorRecovery mode){
  // E12 parts: common 560k upper and 330k lower, with a 390k
  // switched resistor in either arm (opposite DPDT bypasses).
  constexpr double upper=560e3,lower=330e3,switched=390e3;
  return mode==AtrociraptorRecovery::High?ResistorDivider{upper,lower+switched}:ResistorDivider{upper+switched,lower};
 }
 void setRecovery(AtrociraptorRecovery mode){
  auto r=recoveryDivider(mode);
  auto& stage=p.stages[3];
  // The shared two-arm junction solve is identical to a resistor divider.
  // A constant 2-ohm numerical track at position 0.5 contributes 1 ohm per
  // arm; subtract it so the effective fixed values are EXACTLY r.upper/lower.
  // Neither the gain control nor a variable recovery-pot position acts here.
  stage.potTrackOverride=2.;
  stage.potTopFixed=r.upper-1.;
  stage.potBottomFixed=r.lower-1.;
  recoveryActive=mode;
 }
 explicit AtrociraptorCircuit(const AtrociraptorTrialControls& c) {
  const bool crunch=c.voice==AtrociraptorVoice::Crunch;
  const bool german=c.voice==AtrociraptorVoice::German;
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
  if(german){
   // VH4-inspired component set based on the 2012 community trace, not a
   // factory schematic. Preserve the Atrociraptor four-stage topology,
   // ganged pots, recovery divider, rail network, and tone-stack architecture.
   // Channel-4-style extra stage followed by the two warm stages.
   // Revision 5: finite input bypass, less extreme warm bias and
   // local cathode degeneration at recovery preserve pick contrast.
   first.rp=120e3;first.rk=2200.;first.ck=2.2e-6;
   boost.rp=120e3;boost.rk=3300.;boost.ck=1e-6;boost.cc=1e-9;
   boost.seriesR=220e3;boost.peakC=0.;boost.stopR=47e3;
   warm.rp=120e3;warm.rk=1500.;warm.ck=1e-6;warm.cc=2.2e-9;
   warm.seriesR=470e3;warm.peakC=0.;warm.stopR=47e3;warm.gridC=0.;warm.rg=3.3e6;
   n[2].after=false;n[2].shunt=1./220e3;
   recovery.rp=120e3;recovery.rk=680.;recovery.ck=0.;recovery.cc=4.7e-9;
   recovery.stopR=470e3;
  }
  if(c.smooth){
   boost.seriesR=1.;boost.peakC=0.;
   if(!crunch&&!german)n[1].series=100e3;
   if(german)n[1].series=220e3; // preserve German resistive attenuation when smoothing
   first.plateC=std::max(first.plateC,220e-12);
   boost.plateC=std::max(boost.plateC,680e-12);
   warm.plateC=std::max(warm.plateC,500e-12);
   recovery.plateC=std::max(recovery.plateC,470e-12);
  }
  // Velociraptor's mechanical gain-ganging, keeping stage roles unchanged.
  warm.potTrackOverride=1e6;warm.potBottomFixed=100e3;
  // Keep the Godzilla warm 180k feed into the selected fixed divider.
  n[3].series=180e3;setRecovery(c.recovery);
  recovery.rg=std::max(1.,2e6*audioPot(.65));
 }
};
struct AtrociraptorTrial {
 Preamp state{};
 AtrociraptorTrialControls controls;
 AtrociraptorCircuit circuit;
 explicit AtrociraptorTrial(AtrociraptorTrialControls c={}):controls(c),circuit(c){}
 double process(double input,double supply,double dt,double gain,double master=.5,bool eco=false){
  if(circuit.recoveryActive!=controls.recovery)circuit.setRecovery(controls.recovery);
  const auto& p=circuit.p;
  double early=0.,late=state.godzillaFollowerCurrent+state.stages[3].lastCurrent;
  for(int i=0;i<3;++i)early+=state.stages[i].lastCurrent;
  state.advanceCoupledRails(supply,dt,early,late,false,10e3,10e3,50e-6);
  double v=input;
  for(int i=0;i<4;++i){
   const auto& node=circuit.n[i];
   double pos=i==1?audioPot(gain):i==2?ac50AudioPot(gain):i==3?.5:1.;
   double bright=(i==1&&controls.bright)?120e-12:0.;
   double source=(i?state.stages[i-1].plateSource(p.stages[i-1]):0.)+node.series;
   v=state.stages[i].process(v,i<3?state.godzillaRail:state.godzillaDriverRail,dt,p.stages[i],pos,bright,i!=0,eco,1.,false,false,1e6,-1,-1,false,false,true,source,0.,true,node.after,node.wiperShunt,node.shunt,0.);
  }
  return state.processCoupledFollower(v,dt,.5,.5,.5,p,JoseEra::Open,master,eco,true,controls.voice==AtrociraptorVoice::German?120e3:controls.voice==AtrociraptorVoice::Crunch?100e3:0.,true,false,1.);
 }
};
}

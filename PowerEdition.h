#pragma once
#include "Amp.h"
#ifndef UHG_POWER_EDITION
#define UHG_POWER_EDITION 0
#endif
namespace uhg {
inline constexpr bool powerEditionBuild=UHG_POWER_EDITION!=0;
// Applied once per render control snapshot, before serial/buffered dispatch.
// Only this policy differs between editions; the actual circuit solvers are shared.
template<class E> void configurePowerEdition(E& e,bool enabled,int ac30Smoothing=0){
 auto& c=e.controls;
 c.transformerTrial=false;c.supplyTrial=0;c.supplyPeak=0.;c.highGainReferenceTrial=false;c.boutiqueReferenceTrial=false;
 c.ironProfileOverride=0;c.ironLeakageH=-1.;c.ironParasitics=false;c.ironResistiveLoad=false;c.miniPrimary=0.;
 c.ac50SupplyFilterOverride=c.ac50ChokeOverride=c.ac50ChokeDCROverride=c.ac50ScreenROverride=c.ac50PiROverride=c.ac50BiasOverride=0.;
 c.ac30FilterUF=32.;
 // Economy intentionally retains the previously approved inexpensive model.
 if(!enabled||c.eco||c.inverterOnly)return;
 c.transformerTrial=true;c.supplyTrial=2;c.highGainReferenceTrial=true;c.boutiqueReferenceTrial=e.selectedPower()==PowerModel::Boutique;
 auto iron=[&](int profile,double leakage){c.ironProfileOverride=profile;c.ironLeakageH=leakage;c.ironParasitics=true;};
 const auto m=e.selectedPower();double peak=0.;
 switch(m){
 case PowerModel::BritishGold:{
  const bool fifty=c.linkPower&&c.vintage.enabled&&c.vintage.fifty;
  peak=fifty?463.206:465.682;
  if(c.linkPower&&e.stockVoice()&&c.stockHT)peak*=e.stockB()/450.;
  if(e.chupaPower())peak*=325./350.;
  if(e.chemistryPower())peak*=360./350.;
  if(c.tubeRect)peak-=17.;
  break;
 }
 case PowerModel::AmericanDiamondVintage:case PowerModel::AmericanDiamondModern:
  iron(5,.00797);peak=c.tubeRect?453.781:470.749;break;
 case PowerModel::AmericanWhite:peak=498.901;break;
 case PowerModel::AmericanWhiteModern:peak=(c.autoTube&&c.evhVoice==AmericanWhiteModernVoice::EL34Blue)||(!c.autoTube&&c.tube==Tube::EL34)?489.528:490.505;break;
 case PowerModel::AmericanTight:iron(3,.0065);peak=508.617;break;
 case PowerModel::AmericanGrey:iron(7,.006);peak=512.350;break;
 case PowerModel::AmericanDiamondMini:c.miniPrimary=7000.;iron(8,.012);peak=439.9;break;
 case PowerModel::BritishDiamond30:
  iron(10,.015);c.ac30FilterUF=ac30Smoothing==1?22.:ac30Smoothing==2?44.:32.;
  // One source for both smoothing and bias positions. Valve CC reference uses
  // the service-voltage matched follow-up. Solid-state uses SS benchmark peak.
  peak=c.tubeRect?390.226560016:335.834953498;break;
 case PowerModel::BritishDiamond50:
  if(e.diamondHundred()){peak=453.046;}
  else if(e.diamondModern()){iron(3,.0065);peak=452.073;c.ac50ChokeOverride=8.;c.ac50ChokeDCROverride=116.;}
  else {
   iron(1,.018);c.ac50SupplyFilterOverride=32.;c.ac50ChokeDCROverride=116.;
   if(c.ac50ValveRect){peak=467.924;c.ac50ChokeOverride=8.;}
   else if(c.ac50Paraphase){peak=482.94650807;c.ac50ChokeOverride=3.;c.ac50ScreenROverride=470.;c.ac50PiROverride=15000.;c.ac50BiasOverride=-41.2594864;}
   else{peak=486.830;c.ac50ChokeOverride=8.;}
  }
  break;
 case PowerModel::Boutique:iron(4,.012);peak=325.*1.4142135623730951;break;
 }
 // Keep existing switch semantics: use lower source for spongy and alternative
 // valve rectifiers. New values are sensitivity/calibration seeds, not measured.
 if(c.spongy)peak*=.85;
 if(c.tubeRect&&c.rect5V4&&(m==PowerModel::BritishGold||m==PowerModel::Boutique||m==PowerModel::BritishDiamond30))peak*=.98;
 if(c.ac50ValveRect&&c.rect5V4&&m==PowerModel::BritishDiamond50&&!c.ac50Hundred&&!c.ac50Modern)peak*=.98;
 c.supplyPeak=peak;
}
}

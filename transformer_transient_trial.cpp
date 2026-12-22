#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <array>
int main(){
 using namespace uhg;
 constexpr int rate=48000;
 std::cout<<"model,revision,variant,idle_B_mean,idle_B_ripple_pp,drive_B_mean,drive_B_ripple_pp,early_speaker_rms,late_speaker_rms,release_speaker_rms,max_flux_Vs,max_mag_current_A,max_primary_residual_V,feedback_exhausted\n"<<std::setprecision(9);
 for(int m:{0,7,10,8})for(int mark=0;mark<(m==8?3:1);++mark)for(int v=0;v<4;++v){
  LightEngine e;auto& c=e.controls;c.linkPower=false;c.power=static_cast<PowerModel>(m);c.powerOnly=true;c.benchDirect=true;c.reactiveLoad=ReactiveLoad::I;c.light=true;c.marshallModern=m==0;c.ac50ValveRect=m==8&&mark==0;c.ac50Paraphase=m==8&&mark==1;c.transformerTrial=v==1||v==3;c.rectifiedSupplyTrial=v==2||v==3;c.feedbackPredictorTrial=true;e.prepare(rate);
  double idle=0,ilo=1e9,ihi=0,drive=0,dlo=1e9,dhi=0,early=0,late=0,tail=0,flux=0,mag=0,err=0;int ni=0,nd=0,ne=0,nl=0,nt=0;
  for(int i=0;i<rate;i++){
   const double t=double(i)/rate,signal=t>=.4&&t<.7?2.*std::sin(6.283185307179586*82.*t):0.;
   const double y=e.process(signal);
   if(!std::isfinite(y)||!std::isfinite(e.flux)||!std::isfinite(e.magI))return 1;
   const double voltage=e.fb;
   if(t>=.3&&t<.4){idle+=e.supply;ilo=std::min(ilo,e.supply);ihi=std::max(ihi,e.supply);++ni;}
   if(t>=.6&&t<.7){drive+=e.supply;dlo=std::min(dlo,e.supply);dhi=std::max(dhi,e.supply);late+=voltage*voltage;++nd;++nl;}
   if(t>=.4&&t<.45){early+=voltage*voltage;++ne;}
   if(t>=.7&&t<.75){tail+=voltage*voltage;++nt;}
   flux=std::max(flux,std::abs(e.flux));mag=std::max(mag,std::abs(e.magI));err=std::max(err,e.testPrimaryResidual);
  }
  std::cout<<m<<','<<(m==8?mark+2:0)<<','<<v<<','<<idle/ni<<','<<ihi-ilo<<','<<drive/nd<<','<<dhi-dlo<<','<<std::sqrt(early/ne)<<','<<std::sqrt(late/nl)<<','<<std::sqrt(tail/nt)<<','<<flux<<','<<mag<<','<<err<<','<<e.auditFeedbackExhausted<<std::endl;
 }
}

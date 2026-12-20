#define UHG_ISOLATION
#include "Amp.h"
#include <cstdio>
#include <cmath>
using namespace uhg;
template<class E>void test(int id,int q,int rate){
 E e;auto& c=e.controls;c.light=q==1;c.eco=q==2;c.maxAccuracy=q==3;c.linkPower=false;
 const int pm[]={0,1,2,3,7,0,4,0,8,6,9,10},pre[]={0,2,9,9,11,0,6,1,11,9,1,11};
 c.power=PowerModel(pm[id]);c.preamp=PreampModel(pre[id]);if(id==5){c.autoTube=false;c.tube=Tube::KT77;}
 if(id==7){c.marshallModern=true;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseAdd=true;}
 if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
 c.master=.62;c.gain=.72;e.prepare(rate);
 double err=0.,pr=0.;
 for(int i=0;i<6144;i++){
 double t=i*6.283185307/rate;int b=i/128;
 double x=(b<4||b>=40?0.:b<16?.04:b<28?.36:b<34?1.:.08)*(sin(220*t)+.3*sin(2033*t));
 double y=e.process(x);if(!std::isfinite(y))std::abort();
 fwrite(&y,sizeof y,1,stdout);err=std::max(err,e.testScreenResidual);pr=std::max(pr,e.testPrimaryResidual);}
 fprintf(stderr,"%d %d %d %llu %.12g %.12g\n",id,q,rate,e.auditFeedbackExhausted,err,pr);
}
int main(){for(int id=0;id<12;id++){test<Engine>(id,0,48000);test<LightEngine>(id,1,44100);test<Engine>(id,2,48000);test<Engine>(id,3,96000);}}

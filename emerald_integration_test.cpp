#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <memory>
#include <chrono>
using namespace uhg;
template<class E> bool run(bool eco,bool max,bool edition,int rate,EmeraldVoice voice){
 auto e=std::make_unique<E>();e->controls.preamp=PreampModel::Emerald;e->controls.emeraldVoice=voice;e->controls.gain=.7;e->controls.master=.35;e->controls.eco=eco;e->controls.maxAccuracy=max;e->controls.reactiveLoad=ReactiveLoad::I;configurePowerEdition(*e,edition);e->prepare(rate);
 if(e->selectedPower()!=PowerModel::BritishDiamond50||!e->diamondModern()||e->diamondHundred())return false;
 auto s=std::make_unique<processing::Split<E>>();s->pre.controls=s->power.controls=e->controls;s->prepare(rate,1,1,false);
 aaTrial=1;double peak=0,error=0,norm=0,pkPre=0;auto pre=std::make_unique<E>();pre->controls=e->controls;pre->prepare(rate);
 for(int i=0;i<rate/10;++i){double x=i<rate/50?0.:.025*sin(6.283185307179586*330*i/rate);double y=e->process(x);double v[16]{};s->first(x,v);double z=s->second(v);double q=pre->processPreampOnly(x);if(!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(q))return false;peak=std::max(peak,std::abs(y));pkPre=std::max(pkPre,std::abs(q));error+=(y-z)*(y-z);norm+=y*y;}
 double rel=sqrt(error/std::max(norm,1e-30));std::cout<<rate<<','<<eco<<','<<max<<','<<edition<<','<<int(voice)<<','<<peak<<','<<pkPre<<','<<rel<<'\n';
 if(!(peak>1e-7&&peak<10&&pkPre>1e-7&&rel<1e-8))return false;
 e->controls.emeraldVoice=voice==EmeraldVoice::HighGain?EmeraldVoice::Boutique:EmeraldVoice::HighGain;
 for(int i=0;i<rate/50;++i){double y=e->process(.025*sin(6.283185307179586*330*i/rate));if(!std::isfinite(y)||std::abs(y)>10.)return false;}
 return true;
}
int main(){for(int rate:{48000,96000})for(bool edition:{false,true})for(auto voice:{EmeraldVoice::HighGain,EmeraldVoice::Boutique}){if(!run<LightEngine>(false,false,edition,rate,voice)||!run<Engine>(false,false,edition,rate,voice)||!run<Engine>(true,false,edition,rate,voice)||!run<Engine>(false,true,edition,rate,voice))return 1;}return 0;}

#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::processing;
template<class E> bool run(double damping,bool improved,int sr,int factor,bool maxAccuracy,PreampModel model){
 auto e=std::make_unique<Split<E>>();Controls c;c.preamp=model;c.ac50Modern=true;c.ac50Damping=damping;c.gain=.65;c.master=.55;c.resonance=.5;c.presence=.5;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=maxAccuracy;
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);
 e->prepare(sr,factor,factor,false,33);aaTrial=factor<=2?1:0;
 double peak=0.;for(int n=0;n<1024;++n){double v[16]{};const double x=.075*std::sin(n*.123)+.03*std::sin(n*.317);e->first(x,v);const double y=e->second(v);if(!std::isfinite(y)||std::abs(y)>10.)return false;peak=std::max(peak,std::abs(y));}return peak>1e-8;
}
int main(){
 if(std::abs(ac50ModernFeedbackR(0.)-470000.)>1e-6||std::abs(ac50ModernFeedbackR(1.)-47000.)>1e-6)return 1;
 double prev=ac50ModernFeedbackR(0.);for(int n=1;n<=1000;++n){double d=n/1000.,r=ac50ModernFeedbackR(d);if(r>=prev)return 2;if(d>=.5&&std::abs(r-(274700.*std::pow(51700./274700.,d)-4700.))>1e-6)return 3;prev=r;}
 int count=0;for(auto m:{PreampModel::BritishDiamond,PreampModel::Emerald})for(bool p:{false,true})for(int sr:{44100,48000,96000})for(int factor:{1,2,4})for(double d:{0.,.5,1.}){
 if(!run<LightEngine>(d,p,sr,factor,false,m)||!run<Engine>(d,p,sr,factor,false,m)||!run<Engine>(d,p,sr,factor,true,m))return 4;
 count+=3;
 }std::cout<<count<<" damping configurations passed\n";
}

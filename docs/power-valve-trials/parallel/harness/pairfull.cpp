#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <memory>
#include <ctime>
#include <iomanip>
using namespace uhg;using namespace uhg::processing;
double now(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e9+t.tv_nsec;}
template<class E> void run(int m,bool improved,int mode,int trial){
 auto e=std::make_unique<Split<E>>();Controls c;c.gain=.6;c.master=.45;c.resonance=.5;c.presence=.5;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=mode==2;c.light=mode==0;
 if(m==0){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(m==1||m==2){c.preamp=PreampModel::Emerald;c.diamondFeedbackR=m==1?80000:330000;}
 if(m==3)c.preamp=PreampModel::AmericanWhite;
 if(m==4){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);e->prepare(48000,2,2,false,33);aaTrial=1;
 constexpr int N=768;double v[N][16]{},sum=0.;
 auto input=[](int k){double t=k/48000.;return (.06*std::sin(2*pi*173*t)+.025*std::sin(2*pi*1321*t))*(.6+.4*std::sin(2*pi*7*t));};
 for(int i=0;i<256;i++){double w[16]{};e->first(input(i),w);sum+=e->second(w);}
 double t0=now();for(int k=0;k<N;k++)e->first(input(256+k),v[k]);double t1=now();
 for(int k=0;k<N;k++)sum+=e->second(v[k]);
 double t2=now();std::cout<<std::setprecision(14)<<trial<<','<<m<<','<<improved<<','<<mode<<','<<(t2-t0)/N<<','<<(t2-t1)/N<<','<<sum<<std::endl;
}
int main(){
 for(int k=0;k<12;k++)for(int m:{0,1,3})for(int i=0;i<2;i++){
  int j=(i+k)%2;std::unique_ptr<ValveJob> job;if(j)job=std::make_unique<ValveJob>();valveJob=job.get();
  std::cout<<j<<',';run<LightEngine>(m,true,0,k);valveJob=nullptr;
 }
}

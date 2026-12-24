#include "MixedRate.h"
#include "PowerEdition.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::processing;
double now(){
#ifdef CLOCK_THREAD_CPUTIME_ID
 timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;
#else
 return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}
template<class E> void run(int model,int pf,int wf,int taps,int sr,bool improved){
 auto e=std::make_unique<Split<E>>();Controls c;c.gain=.75;c.master=.5;c.presence=.5;
 if(model==0)c.preamp=PreampModel::AmericanDiamond;
 if(model==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(model==2)c.preamp=PreampModel::Emerald;
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);e->prepare(sr,pf,wf,false,taps);aaTrial=1;
 constexpr int N=4096;double peak=0,rms=0;double times[3];
 auto tick=[&](int i){double x=.1*std::sin(i*.23)+.06*std::sin(i*.077),v[16]{};e->first(x,v);return e->second(v);};
 for(int i=0;i<1024;i++)tick(i);
 for(int j=0;j<3;j++){auto start=now();for(int i=0;i<N;i++){double y=tick(i+j*N);if(!std::isfinite(y)||std::abs(y)>10)std::abort();peak=std::max(peak,std::abs(y));rms+=y*y;}times[j]=(now()-start)/N;}std::sort(times,times+3);
 std::cout<<sr<<','<<(std::is_same_v<E,LightEngine>?"light":"standard")<<','<<model<<','<<pf<<','<<wf<<','<<taps<<','<<times[1]<<','<<peak<<','<<std::sqrt(rms/(3*N))<<std::endl;
}
int main(int argc,char**){const bool improved=argc>1;for(int sr:{44100,48000,96000})if(!improved||sr==48000)for(int m=0;m<3;m++)for(int p:{2,4,8})for(int w:{p/2,p}){run<LightEngine>(m,p,w,33,sr,improved);if(sr==48000)run<Engine>(m,p,w,33,sr,improved);}}

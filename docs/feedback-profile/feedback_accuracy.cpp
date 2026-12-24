#define UHG_ISOLATION 1
#include "MixedRate.h"
#include "PowerEdition.h"
#include <chrono>
#include <memory>
#include <iostream>
#include <fstream>
#include <ctime>
using namespace uhg;using namespace uhg::processing;double tolerance=0.;
double now(){
#ifdef CLOCK_THREAD_CPUTIME_ID
 timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;
#else
 return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}
template<class E> void run(int m,bool improved,bool maxAccuracy,int r,int sr,std::ofstream& out){
 auto e=std::make_unique<Split<E>>();Controls c;c.gain=.6;c.master=.45;c.resonance=.5;c.presence=.5;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=maxAccuracy;
 if(m==0){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(m==1){c.preamp=PreampModel::Emerald;c.diamondFeedbackR=r;}
 if(m==2){c.preamp=PreampModel::AmericanWhite;}
 if(m==3){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);e->prepare(sr,2,2,false,33);aaTrial=1;e->power.auditToleranceOverride=tolerance;
 constexpr int N=4096;double y[N],times[3];
 auto tick=[&](int k){double t=k/(double)sr;double x=(.06*std::sin(2*pi*173*t)+.025*std::sin(2*pi*1321*t))*(.6+.4*std::sin(2*pi*7*t)),v[16]{};e->first(x,v);return e->second(v);};
 for(int i=0;i<2048;i++)tick(i);
 e->power.auditFeedbackCalls=e->power.auditFeedbackExhausted=0;
 for(int i=0;i<3;i++){auto t=now();for(int k=0;k<N;k++){y[k]=tick(2048+i*N+k);if(!std::isfinite(y[k]))std::abort();}times[i]=(now()-t)/N;}
 std::sort(times,times+3);out.write((char*)y,sizeof(y));
 std::cout<<m<<','<<improved<<','<<E::lightSolver<<','<<maxAccuracy<<','<<r<<','<<times[1]<<','<<double(e->power.auditFeedbackCalls)/(3*N*2)<<','<<e->power.auditFeedbackExhausted<<','<<e->power.maxMiss<<std::endl;
}
int main(int argc,char**argv){if(argc<3)return 1;tolerance=std::atof(argv[2]);std::ofstream out(argv[1],std::ios::binary);for(bool p:{false,true})for(int m=0;m<3;m++)for(int r:m==1?std::vector<int>{80000,330000}:std::vector<int>{0}){run<LightEngine>(m,p,false,r,48000,out);run<Engine>(m,p,false,r,48000,out);run<Engine>(m,p,true,r,48000,out);}}

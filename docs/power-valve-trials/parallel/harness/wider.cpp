#define UHG_ISOLATION 1
#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <fstream>
#include <memory>
#include <ctime>
#include <iomanip>
using namespace uhg;using namespace uhg::processing;
double now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
template<class E> void run(int m,bool improved,int mode,int sr,int factor,bool hard,std::ofstream& out,double tol){
 auto e=std::make_unique<Split<E>>();Controls c;c.gain=hard?.88:.6;c.master=hard?.88:.45;c.resonance=hard?.92:.5;c.presence=hard?.85:.5;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=mode==2;c.light=mode==0;
 if(m==0){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(m==1||m==2){c.preamp=PreampModel::Emerald;c.diamondFeedbackR=m==1?80000:330000;}
 if(m==3)c.preamp=PreampModel::AmericanWhite;
 if(m>=5){c.linkPower=false;c.power=static_cast<PowerModel>(m-5);c.ac50Modern=true;}
 if(m==4){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);e->prepare(sr,factor,factor,false,33);aaTrial=factor<=2?1:0;
 auto& p=e->power;p.auditToleranceOverride=tol;
 constexpr int N=1024;double y[N],v[N][16]{};double peak=0.,pr=0.,sc=0.;unsigned long long worst=0;
 auto input=[&](int k){double t=k/double(sr);return (.06*std::sin(2*pi*173*t)+.025*std::sin(2*pi*1321*t))*(hard?(k<1800?3.5:k<2100?0.:1.5):.6+.4*std::sin(2*pi*7*t));};
 for(int i=0;i<768;i++){double w[16]{};e->first(input(i),w);e->second(w);}
 p.auditFeedbackCalls=p.auditFeedbackExhausted=0;p.maxMiss=0;
 double t0=now();for(int k=0;k<N;k++)e->first(input(768+k),v[k]);double t1=now();
 for(int k=0;k<N;k++){auto calls=p.auditFeedbackCalls;y[k]=e->second(v[k]);worst=std::max(worst,p.auditFeedbackCalls-calls);peak=std::max(peak,std::abs(y[k]));pr=std::max(pr,p.testPrimaryResidual);sc=std::max(sc,p.testScreenResidual);if(!std::isfinite(y[k]))std::abort();}
 double t2=now();out.write((char*)y,sizeof(y));
 std::cout<<std::setprecision(10)<<m<<','<<improved<<','<<mode<<','<<sr<<','<<factor<<','<<hard<<','<<(t2-t0)/N<<','<<(t2-t1)/N<<','<<double(p.auditFeedbackCalls)/(N*factor)<<','<<p.auditFeedbackExhausted<<','<<p.maxMiss<<','<<pr<<','<<sc<<','<<peak<<','<<worst<<'\n';
}
int main(int argc,char**argv){if(argc<3)return 1;std::ofstream out(argv[1],std::ios::binary);int extra=std::atoi(argv[2]);double tol=argc>3?std::atof(argv[3]):0.;
 for(int m=0;m<16;m++)for(bool p:{false,true})for(int mode=0;mode<3;mode++)for(int j=0;j<(extra?3:1);j++){
 int sr=j==1?44100:j==2?96000:48000,f=j==1?4:j==2?1:2;
 if(!mode)run<LightEngine>(m,p,mode,sr,f,j!=0,out,tol);else run<Engine>(m,p,mode,sr,f,j!=0,out,tol);}}

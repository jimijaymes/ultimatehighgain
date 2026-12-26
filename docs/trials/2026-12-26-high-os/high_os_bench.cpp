#include "MixedRate.h"
#include "PowerEdition.h"
#include <chrono>
#include <ctime>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
using namespace uhg;using namespace uhg::processing;
double ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
template<class E> void go(int model,int f,bool power,int stimulus,std::ofstream& raw){
 auto e=std::make_unique<ChannelPath<E>>();Controls c;c.gain=.75;c.master=.5;c.presence=.5;c.reactiveLoad=ReactiveLoad::I;
 if(model==0){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 if(model==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(model==2)c.preamp=PreampModel::Emerald;
 if(model==3)c.preamp=PreampModel::AmericanWhite;
 c.light=std::is_same_v<E,LightEngine>;
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,power);configurePowerEdition(e->power,power);e->prepare(48000,f,f,false,33);aaTrial=f<=2?1:0;
 constexpr int N=2048,W=2048,B=128;
 std::vector<double> x(W+N),y(N);unsigned rng=13579;double low=0.;
 for(int i=0;i<W+N;i++){rng=1664525u*rng+1013904223u;double white=(double(rng)/4294967296.-.5)*2.;low+=.19*(white-low);x[i]=stimulus==0?.11*std::sin(2*pi*997*i/48000.):stimulus==1?.1*std::sin(2*pi*997*i/48000.)+.06*std::sin(2*pi*2701*i/48000.):.2*low;}
 auto tick=[&](double x){double v[16]{};e->first(x,v);return e->second(v);};
 for(int i=0;i<W;i++)tick(x[i]);
 std::vector<double> times;double ss=0,peak=0,maxP=0,maxS=0;
 auto oldCalls=e->power.auditFeedbackCalls, oldLimits=e->power.auditFeedbackExhausted;
 for(int i=0;i<N;i+=B){auto start=ns();for(int j=i;j<i+B;j++){y[j]=tick(x[W+j]);if(!std::isfinite(y[j]))std::abort();}times.push_back((ns()-start)/B);}
 for(auto v:y){ss+=v*v;peak=std::max(peak,std::abs(v));}
 std::sort(times.begin(),times.end());
 raw.write(reinterpret_cast<const char*>(y.data()),N*sizeof(double));
 std::cout<<model<<','<<f<<','<<power<<','<<c.light<<','<<stimulus<<','<<times[times.size()/2]<<','<<times.back()<<','<<e->power.auditFeedbackCalls-oldCalls<<','<<e->power.auditFeedbackExhausted-oldLimits<<','<<peak<<','<<std::sqrt(ss/N)<<'\n';
}
int main(int argc,char**argv){std::ofstream raw(argv[1],std::ios::binary);std::cout<<"model,factor,power,light,stimulus,median_ns,peak_block_ns,feedback_calls,limits,peak,rms\n";for(int m=0;m<4;m++)for(int f:{2,4,8})for(bool p:{false,true})for(int s:{0,1,2}){go<LightEngine>(m,f,p,s,raw);go<Engine>(m,f,p,s,raw);}}

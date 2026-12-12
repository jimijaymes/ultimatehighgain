#include "Amp.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <algorithm>
using namespace uhg;
template<class E> int run(const char* name){
 for(bool shared:{false,true})for(int os:{1,2,4,8})for(bool pre:{true,false})for(int cpu:{0,1,3})for(double gain:{.5,1.}){
  E e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.vintage.enabled=true;c.vintage.shared=shared;c.gain=gain;c.joseGain2=gain;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.stockHT=1;c.eco=cpu==1;c.maxAccuracy=cpu==3;e.oversampling=os;e.prepare(48000);
  constexpr int S=2400,N=4800;double sum=0,dc=0;auto start=std::chrono::steady_clock::now();
  for(int i=0;i<S+N;++i){double x=.15/5.493063*std::sin(6.283185307179586*1000*i/48000.);double y=pre?e.processPreampOnly(x):e.process(x);if(!std::isfinite(y))return 2;if(i==S-1)start=std::chrono::steady_clock::now();if(i>=S){sum+=y*y;dc+=y;}}
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),rms=std::sqrt(std::max(0.,sum/N-dc*dc/N/N));std::cout<<name<<','<<shared<<','<<os<<','<<pre<<','<<cpu<<','<<gain<<','<<rms<<','<<ms<<std::endl;if(rms<1e-6)return 3;
 }return 0;
}
int main(){std::cout<<"engine,shared,os,preamp_only,cpu,gain,rms,ms_per_100ms_audio\n";int a=run<Engine>("standard");if(a)return a;return run<LightEngine>("light");}
